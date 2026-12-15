package com.technocraft27.obsphone

import android.content.ContentResolver
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.net.Uri
import androidx.activity.ComponentActivity
import androidx.activity.result.ActivityResultLauncher
import androidx.activity.result.PickVisualMediaRequest
import androidx.activity.result.contract.ActivityResultContracts
import java.io.BufferedOutputStream
import java.io.File
import java.io.FileOutputStream
import kotlin.math.max
import kotlin.math.roundToInt

/**
 * Photo picking for the native still-image source
 * ([EngineBridge.nativeStartImage] with mode `"argb"`).
 *
 * No permissions are needed: [ActivityResultContracts.PickVisualMedia] hands
 * us a one-off content [Uri]. The picked image is decoded, downscaled so its
 * longest edge is at most [MediaPicker.MAX_EDGE_PX] (even dimensions), and
 * written as packed bytes in A,R,G,B order per pixel — the byte layout FFmpeg
 * calls `AV_PIX_FMT_ARGB`, which is what `capture-image.c` feeds `sws_scale`.
 * (A raw native-order `copyPixelsToBuffer` dump would be B,G,R,A on
 * little-endian ARM, so bytes are packed explicitly from pixels instead.)
 *
 * Wiring (next round, UI side): construct [MediaImagePicker] while the
 * activity is still before STARTED (a field initializer or the top of
 * `onCreate`, like the other launchers in MainActivity), call [launch] from
 * the button, and in the callback marshal `nativeStartImage` onto the engine
 * thread as with every other native call. Callbacks arrive on the UI thread.
 */
object MediaPicker {
    const val MAX_EDGE_PX = 1280
    const val COLOR_MODE_ARGB = "argb"

    /**
     * One pick's outcome. On success [path]/[width]/[height]/[colorMode] are
     * set and [error] is null; on cancel or failure they are all null and
     * [error] says why ("cancelled" for a dismissed picker).
     */
    data class Result(
        val path: String? = null,
        val width: Int? = null,
        val height: Int? = null,
        val colorMode: String? = null,
        val error: String? = null,
    ) {
        val isSuccess: Boolean get() = path != null && error == null
    }

    fun cancelled(): Result = Result(error = "cancelled")

    fun failure(message: String): Result = Result(error = message)

    /** [value] rounded down to an even number, at least 2. */
    fun evenDown(value: Int): Int = (value - value % 2).coerceAtLeast(2)

    /**
     * Size of a [srcWidth]x[srcHeight] image scaled so the longest edge is
     * at most [maxEdge] (never upscaled), both dimensions even.
     */
    fun scaledSize(srcWidth: Int, srcHeight: Int, maxEdge: Int = MAX_EDGE_PX): Pair<Int, Int> {
        require(srcWidth > 0 && srcHeight > 0 && maxEdge > 0) {
            "invalid size ${srcWidth}x$srcHeight (maxEdge=$maxEdge)"
        }
        val longest = max(srcWidth, srcHeight)
        if (longest <= maxEdge) return evenDown(srcWidth) to evenDown(srcHeight)
        val scale = maxEdge.toFloat() / longest
        return evenDown((srcWidth * scale).roundToInt()) to
            evenDown((srcHeight * scale).roundToInt())
    }

    /**
     * Decode [uri] via [resolver], downscale, and write the raw ARGB file
     * into [cacheDir] as `media-image-<timestamp>.argb`. Runs the (possibly
     * slow) decode/write on the caller thread; [MediaImagePicker] calls this
     * off the UI thread. Never throws: failures come back as [Result.error]
     * and any partial file is deleted, since the native source trusts the
     * file to be exactly `width*height*4` bytes.
     */
    fun decodeAndWriteArgb(resolver: ContentResolver, uri: Uri, cacheDir: File): Result {
        var decoded: Bitmap? = null
        var scaled: Bitmap? = null
        var argb: Bitmap? = null
        return try {
            val bounds = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            resolver.openInputStream(uri)?.use { input ->
                BitmapFactory.decodeStream(input, null, bounds)
            } ?: return failure("could not open picked image")
            if (bounds.outWidth <= 0 || bounds.outHeight <= 0) {
                return failure("could not decode picked image")
            }

            val (targetW, targetH) = scaledSize(bounds.outWidth, bounds.outHeight)
            val options = BitmapFactory.Options().apply {
                inSampleSize = calculateInSampleSize(
                    bounds.outWidth, bounds.outHeight, targetW, targetH,
                )
                inPreferredConfig = Bitmap.Config.ARGB_8888
            }
            decoded = resolver.openInputStream(uri)?.use { input ->
                BitmapFactory.decodeStream(input, null, options)
            } ?: return failure("could not decode picked image")

            scaled = if (decoded.width == targetW && decoded.height == targetH) {
                decoded
            } else {
                Bitmap.createScaledBitmap(decoded, targetW, targetH, true)
            }
            argb = if (scaled.config == Bitmap.Config.ARGB_8888) {
                scaled
            } else {
                scaled.copy(Bitmap.Config.ARGB_8888, false)
                    ?: return failure("could not convert image to ARGB")
            }
            writeArgbFile(argb, cacheDir)
        } catch (e: Exception) {
            failure(e.message ?: "image write failed")
        } finally {
            // Recycle only the instances we created copies of; a bitmap that
            // is `decoded` may also be `scaled`/`argb` (same instance).
            listOfNotNull(argb, scaled, decoded).distinct().forEach {
                try {
                    it.recycle()
                } catch (_: Exception) {
                }
            }
        }
    }

    /** Write [bitmap] (must be ARGB_8888, even dimensions) as raw A,R,G,B bytes. */
    fun writeArgbFile(bitmap: Bitmap, cacheDir: File): Result {
        if (bitmap.config != Bitmap.Config.ARGB_8888) {
            return failure("bitmap is not ARGB_8888")
        }
        val width = bitmap.width
        val height = bitmap.height
        if (width <= 0 || height <= 0 || width % 2 != 0 || height % 2 != 0) {
            return failure("invalid image size ${width}x$height")
        }
        var file: File? = null
        return try {
            cacheDir.mkdirs()
            val out = File(cacheDir, "media-image-${System.currentTimeMillis()}.$COLOR_MODE_ARGB")
            file = out
            val pixels = IntArray(width)
            val bytes = ByteArray(width * 4)
            BufferedOutputStream(FileOutputStream(out)).use { stream ->
                for (y in 0 until height) {
                    bitmap.getPixels(pixels, 0, width, 0, y, width, 1)
                    for (x in 0 until width) {
                        val pixel = pixels[x]
                        val i = x * 4
                        bytes[i] = (pixel ushr 24).toByte()
                        bytes[i + 1] = (pixel ushr 16).toByte()
                        bytes[i + 2] = (pixel ushr 8).toByte()
                        bytes[i + 3] = pixel.toByte()
                    }
                    stream.write(bytes)
                }
            }
            Result(
                path = out.absolutePath,
                width = width,
                height = height,
                colorMode = COLOR_MODE_ARGB,
            )
        } catch (e: Exception) {
            file?.delete()
            failure(e.message ?: "image write failed")
        }
    }

    /** Largest power-of-two sample size that still decodes at/above the target. */
    private fun calculateInSampleSize(srcW: Int, srcH: Int, targetW: Int, targetH: Int): Int {
        var sample = 1
        while (srcW / (sample * 2) >= targetW && srcH / (sample * 2) >= targetH) {
            sample *= 2
        }
        return sample
    }
}

/**
 * [ActivityResultContracts.PickVisualMedia] launcher for still images.
 *
 * Must be constructed before the activity reaches STARTED (registration is
 * not allowed afterwards) — a field initializer or the top of `onCreate`.
 * [onResult] is always delivered on the UI thread; the callback receives a
 * [MediaPicker.Result] with null fields on cancel/error.
 */
class MediaImagePicker(
    private val activity: ComponentActivity,
    private val onResult: (MediaPicker.Result) -> Unit,
) {
    private var launcher: ActivityResultLauncher<PickVisualMediaRequest>? =
        activity.registerForActivityResult(ActivityResultContracts.PickVisualMedia()) { uri ->
            onPicked(uri)
        }

    /** Open the system photo picker (images only, no permission needed). */
    fun launch() {
        val active = launcher
        if (active == null) {
            onResult(MediaPicker.failure("media picker already unregistered"))
            return
        }
        try {
            active.launch(
                PickVisualMediaRequest.Builder()
                    .setMediaType(ActivityResultContracts.PickVisualMedia.ImageOnly)
                    .build(),
            )
        } catch (e: Exception) {
            onResult(MediaPicker.failure(e.message ?: "photo picker launch failed"))
        }
    }

    /** Release the registration; after this [launch] only reports an error. */
    fun unregister() {
        try {
            launcher?.unregister()
        } catch (_: Exception) {
        }
        launcher = null
    }

    private fun onPicked(uri: Uri?) {
        if (uri == null) {
            onResult(MediaPicker.cancelled())
            return
        }
        // Decode/write off the UI thread, then hand the result back to it.
        Thread {
            val result = MediaPicker.decodeAndWriteArgb(
                activity.contentResolver, uri, activity.cacheDir,
            )
            if (!activity.isFinishing && !activity.isDestroyed) {
                activity.runOnUiThread { onResult(result) }
            }
        }.start()
    }
}
