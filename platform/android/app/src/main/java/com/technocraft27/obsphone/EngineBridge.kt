package com.technocraft27.obsphone

import android.content.Context
import android.content.pm.PackageInfo
import android.content.pm.PackageManager
import android.os.Build
import android.view.Surface
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * The only Kotlin entry point into the native engine.
 *
 * Every function except [nativeVersion] must run on the engine thread; the
 * activity owns it (a HandlerThread) and marshals calls there. The native side
 * keeps one engine and one preview display, matching the Phase 1 single-scene
 * model.
 */
object EngineBridge {
    init {
        System.loadLibrary("obsphone")
    }

    external fun nativeVersion(): String

    /** True for the preview-only build: renders the test pattern, no camera. */
    external fun nativeIsPreview(): Boolean

    /** GL ES version and GPU renderer, e.g. for the on-device status line. */
    external fun nativeGlInfo(): String

    external fun nativeStart(
        configPath: String,
        dataPath: String,
        width: Int,
        height: Int,
        fps: Int,
    ): Boolean

    external fun nativeStop()

    external fun nativeAttachSurface(surface: Surface, width: Int, height: Int): Boolean

    external fun nativeResizeSurface(width: Int, height: Int): Boolean

    /**
     * Releases the preview surface. Pass the Surface that is going away: a stale
     * destroy callback (rotation can deliver it after the new surface is up)
     * must not tear down the window currently being drawn into.
     */
    external fun nativeDetachSurface(surface: Surface?)

    /**
     * Starts the camera + mic sources. [rotationCw] is the clockwise turn
     * that makes sensor frames upright (sensor orientation minus display
     * rotation). Call before [nativeCameraSurface].
     */
    external fun nativeStartCapture(
        width: Int,
        height: Int,
        fps: Int,
        rotationCw: Int,
    ): Boolean

    /** Device rotated: re-aim the running camera without reopening it. */
    external fun nativeSetCameraRotation(rotationCw: Int)

    /** Surface for the Camera2 capture session; null until the camera source exists. */
    external fun nativeCameraSurface(): Surface?

    /** Frames the native camera source has handed to libobs so far (0 = none yet). */
    external fun nativeCameraFrames(): Long

    /** Starts the MediaProjection screen source at the given capture size. */
    external fun nativeStartScreen(width: Int, height: Int, fps: Int): Boolean

    /** Surface for the VirtualDisplay; null until the screen source exists. */
    external fun nativeScreenSurface(): Surface?

    external fun nativeStopScreen()

    /**
     * Starts the still-image source from a raw file at [path]. [mode] is the
     * file layout: "nv12" (tight NV12) or "argb" (packed ARGB8888, converted
     * to NV12 natively). The file must already be in place at [width]x[height].
     */
    external fun nativeStartImage(path: String, width: Int, height: Int, fps: Int, mode: String): Boolean

    external fun nativeStopImage()

    /** Frames the native image source has handed to libobs so far (0 = none yet / no engine). */
    external fun nativeImageFrames(): Long

    /**
     * Starts the video-file source from a real filesystem [path] (copy
     * picker picks first). [loop] restarts playback at EOF; size and
     * frame rate come from the file.
     */
    external fun nativeStartVideo(path: String, loop: Boolean): Boolean

    external fun nativeStopVideo()

    /** Raw native-engine diagnostics block (see [collectDiag] for the full repo.txt text). */
    external fun nativeDiag(): String

    @Volatile
    private var appContext: Context? = null

    /**
     * Binds the application context so [collectDiag] can read the real
     * package versionName/versionCode via PackageManager. The UI must
     * call this once (e.g. `EngineBridge.bindContext(applicationContext)`
     * in MainActivity.onCreate); only the applicationContext is kept, so
     * no Activity is ever retained. Until bound, the version fields in
     * repo.txt read "unknown" (everything else still works).
     */
    fun bindContext(ctx: Context) {
        appContext = ctx.applicationContext
    }

    /**
     * Assembles the full diagnostics text the Test button saves as
     * repo.txt: device/app header, the native engine block, and a
     * permissions section the UI fills in (permission state needs an
     * Activity; this object only ever holds the applicationContext via
     * [bindContext]).
     * No-arg by design (signature stays stable for the Test handler);
     * marshal onto the engine thread like every other native call
     * (nativeDiag touches the core context).
     */
    fun collectDiag(): String {
        val runtime = Runtime.getRuntime()
        val heapUsedMb = (runtime.totalMemory() - runtime.freeMemory()) / (1024 * 1024)
        val heapMaxMb = runtime.maxMemory() / (1024 * 1024)
        return buildString {
            appendLine("=== OBS Studio for Phone diagnostics — paste this whole block into chat ===")
            appendLine(
                "timestamp: " +
                    SimpleDateFormat("yyyy-MM-dd HH:mm:ss Z", Locale.US).format(Date()),
            )
            appendLine("app: versionName=${appVersionName()} versionCode=${appVersionCode()}")
            appendLine("device: ${Build.MANUFACTURER} ${Build.MODEL} (${Build.DEVICE})")
            appendLine("android: ${Build.VERSION.RELEASE} (SDK ${Build.VERSION.SDK_INT})")
            appendLine("abi: ${Build.SUPPORTED_ABIS.firstOrNull() ?: "unknown"}")
            appendLine("heap: used=${heapUsedMb}MB max=${heapMaxMb}MB")
            appendLine("--- native engine ---")
            appendLine(nativeDiag().trimEnd())
            appendLine("--- permissions ---")
            appendLine("Permissions: <filled by UI next round>")
            appendLine("=== end diagnostics ===")
        }
    }

    // Real version comes from PackageManager via the bound context.
    // BuildConfig is only generated when the gradle build enables it, so
    // it remains as a reflective fallback; "unknown" only when neither a
    // context was bound nor BuildConfig exists.
    private fun appPackageInfo(): PackageInfo? {
        val ctx = appContext ?: return null
        return try {
            if (Build.VERSION.SDK_INT >= 33) {
                ctx.packageManager.getPackageInfo(
                    ctx.packageName, PackageManager.PackageInfoFlags.of(0),
                )
            } else {
                @Suppress("DEPRECATION")
                ctx.packageManager.getPackageInfo(ctx.packageName, 0)
            }
        } catch (e: Exception) {
            null
        }
    }

    private fun appVersionName(): String =
        appPackageInfo()?.versionName ?: try {
            Class.forName("com.technocraft27.obsphone.BuildConfig")
                .getField("VERSION_NAME").get(null) as? String ?: "unknown"
        } catch (e: Exception) {
            "unknown"
        }

    private fun appVersionCode(): String {
        val info = appPackageInfo()
        if (info != null) {
            return if (Build.VERSION.SDK_INT >= 28) {
                info.longVersionCode.toString()
            } else {
                @Suppress("DEPRECATION")
                info.versionCode.toString()
            }
        }
        return try {
            Class.forName("com.technocraft27.obsphone.BuildConfig")
                .getField("VERSION_CODE").get(null)?.toString() ?: "unknown"
        } catch (e: Exception) {
            "unknown"
        }
    }

    /** Releases camera + mic (activity backgrounded). */
    external fun nativeStopCapture()

    /** Preferred codec for the next encoder creation: "h264" or "hevc". */
    external fun nativeSetVideoCodec(codec: String)

    /** Video/audio bitrates in bps (0 leaves that side unchanged). */
    external fun nativeSetBitrates(videoBps: Int, audioBps: Int)

    /** Starts MP4 recording to [path] (app-writable file path). */
    external fun nativeStartRecording(path: String): Boolean

    external fun nativeStopRecording()

    external fun nativeIsRecording(): Boolean

    /** Starts RTMP streaming to [serverUrl] with [streamKey]. */
    external fun nativeStartStreaming(serverUrl: String, streamKey: String): Boolean

    external fun nativeStopStreaming()

    external fun nativeIsStreaming(): Boolean

    /** Renders the deterministic NV12 pattern into the attached surface. */
    external fun nativeRenderTestPattern(frame: Int): Boolean
}
