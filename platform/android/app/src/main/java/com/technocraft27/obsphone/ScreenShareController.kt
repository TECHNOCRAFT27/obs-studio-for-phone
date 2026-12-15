package com.technocraft27.obsphone

import android.content.Context
import android.content.Intent
import android.hardware.display.DisplayManager
import android.hardware.display.VirtualDisplay
import android.media.projection.MediaProjection
import android.media.projection.MediaProjectionManager
import android.os.Handler
import android.util.DisplayMetrics
import android.view.Surface
import android.view.WindowManager

/**
 * MediaProjection screen share feeding the native `android_screen` source.
 *
 * The activity owns the consent prompt (and the foreground service Android
 * 14+ requires before a VirtualDisplay may be created); this controller owns
 * the projection + VirtualDisplay lifecycle on the engine thread. Capture
 * size is the display's current orientation scaled to at most 1280px on the
 * long edge, even dimensions; rotation recreates the VirtualDisplay and the
 * native reader at the swapped size.
 */
class ScreenShareController(
    private val context: Context,
    private val engine: Handler,
    private val onStatus: (String) -> Unit,
) {
    private var projection: MediaProjection? = null
    private var virtualDisplay: VirtualDisplay? = null
    private var surface: Surface? = null
    private var captureWidth = 0
    private var captureHeight = 0

    // Consent token kept when nativeStartScreen fails only because the
    // engine is not up yet; retried from MainActivity.pushSurface once
    // the engine is ready (see retryPendingStart). The token has not
    // been consumed at that point (getMediaProjection runs later), so
    // reusing it for the retry is safe.
    private var pendingResultCode = 0
    private var pendingData: Intent? = null

    val isSharing: Boolean
        get() = virtualDisplay != null

    /**
     * [resultCode]/[data] come from the consent activity result. Returns
     * true once sharing (VirtualDisplay created); false on any failure.
     * A failure at nativeStartScreen (engine not ready yet) keeps the
     * consent token pending for [retryPendingStart].
     */
    fun start(resultCode: Int, data: Intent): Boolean {
        if (isSharing) return true

        val (width, height) = captureSize()
        if (!EngineBridge.nativeStartScreen(width, height, FPS)) {
            pendingResultCode = resultCode
            pendingData = data
            onStatus("screen source start failed (see logcat)")
            return false
        }
        // Past the retryable failure: the token is being consumed now.
        pendingData = null
        val target = EngineBridge.nativeScreenSurface() ?: run {
            onStatus("screen surface unavailable")
            EngineBridge.nativeStopScreen()
            return false
        }

        val manager =
            context.getSystemService(MediaProjectionManager::class.java) ?: run {
                onStatus("no media projection manager")
                EngineBridge.nativeStopScreen()
                return false
            }
        val proj = try {
            manager.getMediaProjection(resultCode, data)
        } catch (e: Exception) {
            // E.g. Android 14 SecurityException when the foreground
            // service token is not ready — never crash the engine thread.
            onStatus("screen share failed: ${e.message}")
            EngineBridge.nativeStopScreen()
            return false
        }
        proj.registerCallback(object : MediaProjection.Callback() {
            override fun onStop() {
                engine.post { stop() }
            }
        }, engine)

        try {
            val metrics = context.resources.displayMetrics
            val vd = proj.createVirtualDisplay(
                "obs-screen",
                width,
                height,
                metrics.densityDpi,
                DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,
                target,
                null,
                engine,
            )
            projection = proj
            virtualDisplay = vd
            surface = target
            captureWidth = width
            captureHeight = height
            onStatus("screen ${width}x${height}@$FPS")
            return true
        } catch (e: Exception) {
            onStatus("screen share failed: ${e.message}")
            try {
                proj.stop()
            } catch (_: Exception) {
            }
            releaseSurface()
            EngineBridge.nativeStopScreen()
            return false
        }
    }

    /**
     * Retries a [start] that failed only at nativeStartScreen (engine not
     * ready at consent time). MainActivity.pushSurface calls this once
     * the engine/display is ready, next to [updateSizeForDisplay]. The
     * pending token is cleared up front and re-stored by [start] if the
     * retry hits the same failure; cleared for good on success/[stop].
     */
    fun retryPendingStart() {
        val data = pendingData ?: return
        val resultCode = pendingResultCode
        pendingData = null
        start(resultCode, data)
    }

    /** Device rotated: recreate at the new orientation's size if sharing. */
    fun updateSizeForDisplay() {
        if (!isSharing) return
        val (width, height) = captureSize()
        if (width == captureWidth && height == captureHeight) return

        // Same projection token, new VirtualDisplay + native reader size.
        virtualDisplay?.release()
        virtualDisplay = null
        releaseSurface()
        if (!EngineBridge.nativeStartScreen(width, height, FPS)) {
            onStatus("screen resize failed (see logcat)")
            stop()
            return
        }
        val target = EngineBridge.nativeScreenSurface() ?: run {
            onStatus("screen surface unavailable")
            stop()
            return
        }
        try {
            val metrics = context.resources.displayMetrics
            virtualDisplay = projection?.createVirtualDisplay(
                "obs-screen",
                width,
                height,
                metrics.densityDpi,
                DisplayManager.VIRTUAL_DISPLAY_FLAG_AUTO_MIRROR,
                target,
                null,
                engine,
            )
            surface = target
            captureWidth = width
            captureHeight = height
            onStatus("screen ${width}x${height}@$FPS")
        } catch (e: Exception) {
            onStatus("screen resize failed: ${e.message}")
            stop()
        }
    }

    fun stop() {
        pendingData = null
        try {
            virtualDisplay?.release()
        } catch (_: Exception) {
        }
        virtualDisplay = null
        try {
            projection?.stop()
        } catch (_: Exception) {
        }
        projection = null
        releaseSurface()
        EngineBridge.nativeStopScreen()
        captureWidth = 0
        captureHeight = 0
        context.stopService(Intent(context, ScreenShareService::class.java))
    }

    private fun releaseSurface() {
        surface?.release()
        surface = null
    }

    /** Display size in its current orientation, capped at [MAX_EDGE]. */
    private fun captureSize(): Pair<Int, Int> {
        val metrics = DisplayMetrics()
        @Suppress("DEPRECATION")
        (context.getSystemService(WindowManager::class.java)?.defaultDisplay)
            ?.getRealMetrics(metrics)
        var width = metrics.widthPixels
        var height = metrics.heightPixels
        if (width <= 0 || height <= 0) {
            width = context.resources.displayMetrics.widthPixels
            height = context.resources.displayMetrics.heightPixels
        }
        val longest = maxOf(width, height)
        if (longest > MAX_EDGE) {
            val scale = MAX_EDGE.toFloat() / longest.toFloat()
            width = (width * scale).toInt()
            height = (height * scale).toInt()
        }
        return Pair(width and 1.inv(), height and 1.inv())
    }

    private companion object {
        const val FPS = 30
        const val MAX_EDGE = 1280
    }
}
