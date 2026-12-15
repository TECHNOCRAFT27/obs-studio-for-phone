package com.technocraft27.obsphone

import android.Manifest
import android.content.ContentValues
import android.content.Intent
import android.content.ClipData
import android.content.ClipboardManager
import android.content.pm.PackageManager
import android.util.Log
import android.widget.Toast
import android.media.projection.MediaProjectionManager
import android.net.Uri
import android.os.Bundle
import android.os.Environment
import android.os.Handler
import android.os.HandlerThread
import android.os.ParcelFileDescriptor
import android.os.SystemClock
import android.provider.MediaStore
import android.provider.Settings
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.viewinterop.AndroidView
import androidx.core.content.ContextCompat
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

class MainActivity : ComponentActivity() {
    private val engineThread = HandlerThread("obs-engine").apply { start() }
    private val engine = Handler(engineThread.looper)
    private var frame = 0
    private var attachedSurface: Surface? = null
    private var engineStarted = false
    private var cameraController: CameraController? = null
    private var screenController: ScreenShareController? = null
    private var sharingScreen by mutableStateOf(false)
    private var lastSurface: Surface? = null
    private var lastWidth = 0
    private var lastHeight = 0
    private var status by mutableStateOf("")
    private var recording by mutableStateOf(false)
    private var streaming by mutableStateOf(false)
    // Stream key is held in memory only for this activity's lifetime; the
    // app never persists it. Server URL, bitrate and codec are preferences
    // and do persist.
    private var serverUrl by mutableStateOf("rtmp://192.168.1.10/live")
    private var streamKey by mutableStateOf("")
    private var videoBitrate by mutableStateOf(2_500_000)
    private var useHevc by mutableStateOf(false)
    // Capture-state indicators for the UI deck.
    private var cameraActive by mutableStateOf(false)
    // Last attach/resize result: false = nothing is actually drawn on the
    // preview surface, so the tag must warn instead of claiming a source.
    private var surfaceReady by mutableStateOf(false)
    private var cameraStatusLine by mutableStateOf("")
    private var screenStatusLine by mutableStateOf("")
    // Still-image overlay (MediaPicker): active only once nativeStartImage
    // lands on the engine thread; cleared on Remove-photo tap (no JNI query).
    private var imageActive by mutableStateOf(false)
    private var imageStatusLine by mutableStateOf("")
    // Video clip overlay (videoPicker): active only once nativeStartVideo lands.
    private var videoActive by mutableStateOf(false)
    private var videoStatusLine by mutableStateOf("")
    private var recStartedAt by mutableStateOf(0L)
    private var streamStartedAt by mutableStateOf(0L)
    private var nowTick by mutableStateOf(0L)
    // Plain-language result of the last Record / Go live tap, shown in the deck.
    private var recordStatusLine by mutableStateOf("")
    private var streamStatusLine by mutableStateOf("")
    private var recordOk by mutableStateOf(true)
    private var streamOk by mutableStateOf(true)
    // Compose-visible copy of the CAMERA grant, so the "Allow camera & mic"
    // button appears/disappears without a stale permission check.
    private var cameraGranted by mutableStateOf(false)
    // Set after a real CAMERA denial; with rationale==false the system
    // dialog will never show again, so the UI offers Settings instead.
    private var cameraDeniedOnce by mutableStateOf(false)
    // Failed surface attaches are retried a few times (see pushSurface).
    private var attachRetries = 0
    // Set on the UI thread before a toggle is posted to the engine thread,
    // cleared when its result lands back on the UI thread. A rapid second
    // tap is ignored instead of queueing a second toggle that reads the
    // still-stale recording/streaming state.
    private var recordToggleInFlight = false
    private var streamToggleInFlight = false

    private fun prefs() = getSharedPreferences("obsphone", MODE_PRIVATE)

    private fun newRecordingFile(): File {
        val base = getExternalFilesDir(Environment.DIRECTORY_MOVIES) ?: filesDir
        val dir = File(base, "recordings").apply { mkdirs() }
        val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())
        return File(dir, "obs-$stamp.mp4")
    }

    // Pending MediaStore entry for the in-flight recording (engine thread
    // only): created IS_PENDING=1 in Movies/OBS Phone so the Gallery ignores
    // it until finishPendingRecording() publishes it on stop. The native
    // recorder writes through the held fd's /proc/self/fd path. Falls back
    // to the plain external-files path if MediaStore refuses.
    private var pendingRecordingUri: Uri? = null
    private var pendingRecordingPfd: ParcelFileDescriptor? = null
    private var pendingRecordingLabel = ""

    private fun createRecordingTarget(): String {
        pendingRecordingLabel = getString(R.string.recording_dest_movies)
        try {
            val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())
            val values = ContentValues().apply {
                put(MediaStore.Video.Media.DISPLAY_NAME, "obs-$stamp.mp4")
                put(MediaStore.Video.Media.MIME_TYPE, "video/mp4")
                put(
                    MediaStore.Video.Media.RELATIVE_PATH,
                    "${Environment.DIRECTORY_MOVIES}/OBS Phone",
                )
                put(MediaStore.Video.Media.IS_PENDING, 1)
            }
            val uri = contentResolver.insert(
                MediaStore.Video.Media.EXTERNAL_CONTENT_URI,
                values,
            )
            if (uri != null) {
                val pfd = contentResolver.openFileDescriptor(uri, "w")
                if (pfd != null) {
                    pendingRecordingUri = uri
                    pendingRecordingPfd = pfd
                    pendingRecordingLabel = getString(R.string.recording_dest_gallery)
                    return "/proc/self/fd/${pfd.fd}"
                }
                contentResolver.delete(uri, null, null)
            }
        } catch (_: Exception) {
        }
        return newRecordingFile().absolutePath
    }

    private fun closePendingPfd() {
        try {
            pendingRecordingPfd?.close()
        } catch (_: Exception) {
        }
        pendingRecordingPfd = null
    }

    /** Publishes the pending entry (IS_PENDING=0) so Gallery shows the video. */
    private fun finishPendingRecording() {
        val uri = pendingRecordingUri
        if (uri != null) {
            try {
                val done = ContentValues().apply {
                    put(MediaStore.Video.Media.IS_PENDING, 0)
                }
                contentResolver.update(uri, done, null, null)
            } catch (_: Exception) {
            }
            pendingRecordingUri = null
        }
        closePendingPfd()
    }

    /** Start failed: remove the pending entry so no ghost video remains. */
    private fun discardPendingRecording() {
        val uri = pendingRecordingUri
        pendingRecordingUri = null
        closePendingPfd()
        if (uri != null) {
            try {
                contentResolver.delete(uri, null, null)
            } catch (_: Exception) {
            }
        }
    }

    private fun hasCapturePermissions(): Boolean =
        ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) ==
            PackageManager.PERMISSION_GRANTED &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO) ==
            PackageManager.PERMISSION_GRANTED

    // Camera needs only CAMERA; the mic is best-effort on top of it and
    // must never block the picture.
    private fun hasCameraPermission(): Boolean =
        ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) ==
            PackageManager.PERMISSION_GRANTED

    // True while a system permission/consent dialog is on screen: the
    // activity pauses for those, and onPause must not stop anything.
    private var dialogInFlight = false

    /** Single launch path for the camera/mic request (button + restart camera). */
    private fun launchCameraPermissionRequest() {
        try {
            dialogInFlight = true
            permissions.launch(
                arrayOf(Manifest.permission.CAMERA, Manifest.permission.RECORD_AUDIO),
            )
        } catch (_: Exception) {
            dialogInFlight = false
        }
    }

    /**
     * One path for every surface event. A resize keeps the existing EGL surface;
     * a different Surface needs a fresh attach, and a failed attach is retried
     * here instead of staying dead for the life of the activity.
     */
    private fun pushSurface(surface: Surface, width: Int, height: Int) {
        lastSurface = surface
        lastWidth = width
        lastHeight = height
        engine.post {
            val sameWindow = surface === attachedSurface
            attachedSurface = surface

            ensureEngine(width, height)

            val ready = (sameWindow &&
                EngineBridge.nativeResizeSurface(width, height)) ||
                EngineBridge.nativeAttachSurface(surface, width, height)

            // First surface can arrive with a stale/0 size: retry the same
            // attach a few times instead of staying black for good.
            if (ready) {
                attachRetries = 0
            } else if (attachRetries < 5) {
                attachRetries++
                engine.postDelayed({ pushSurface(surface, width, height) }, 300L)
            }
            runOnUiThread { surfaceReady = ready }

            if (ready && EngineBridge.nativeIsPreview())
                scheduleDraws()

            // Real capture replaces the test pattern on the same display.
            // start() is a no-op once running; refreshRotation() covers the
            // device having turned since the session opened.
            var denied = false
            if (ready && !EngineBridge.nativeIsPreview()) {
                val controller = cameraController
                if (controller != null && hasCameraPermission()) {
                    controller.start()
                    controller.refreshRotation()
                    // Not "active" yet: the green chip waits for the
                    // controller's "camera live" (session configured) line.
                    runOnUiThread { cameraGranted = true }
                } else if (controller != null) {
                    denied = true
                    runOnUiThread {
                        cameraActive = false
                        cameraGranted = false
                        cameraStatusLine = LOGIC_PERMISSION_DENIED
                    }
                }
                // A share tapped before the engine existed kept its
                // consent token pending; retry it now that we're ready.
                screenController?.retryPendingStart()
                val sharingNow = screenController?.isSharing == true
                runOnUiThread { sharingScreen = sharingNow }
                screenController?.updateSizeForDisplay()
            }

            val line = EngineBridge.nativeGlInfo()
            runOnUiThread {
                status = if (denied) getString(R.string.status_camera_mic_permission_denied_format, line) else line
            }
        }
    }

    /**
     * Starts libobs the first time a surface arrives. The engine then owns the
     * window: its graphics thread renders the registered test-pattern source at
     * the configured fps, so no Java-side frame pump is needed.
     *
     * The preview build (no libobs for this ABI) skips this and keeps the Phase
     * 1 EGL test pattern.
     */
    private fun ensureEngine(width: Int, height: Int) {
        // No size yet (first surface pending): a nativeStart(0, 0) attempt
        // is doomed and only produces a misleading failure status.
        if (width <= 0 || height <= 0 || engineStarted || EngineBridge.nativeIsPreview())
            return

        val configDir = File(filesDir, "obs-config").apply { mkdirs() }
        val dataDir = copyBundledData()
        val fps = 30

        engineStarted = EngineBridge.nativeStart(
            configDir.absolutePath,
            dataDir,
            width,
            height,
            fps,
        )

        if (engineStarted) {
            EngineBridge.nativeSetBitrates(videoBitrate, 128_000)
            EngineBridge.nativeSetVideoCodec(if (useHevc) "hevc" else "h264")
        }

        if (!engineStarted) {
            runOnUiThread { status = getString(R.string.status_engine_start_failed) }
        }
    }

    /**
     * libobs loads its effects from the filesystem during video reset. Gradle
     * packs third_party/obs-studio/libobs/data as assets; copy them once into
     * the app's private storage and hand that path to obs_add_data_path().
     */
    private fun copyBundledData(): String {
        val dir = File(filesDir, "libobs-data")
        if (!dir.exists())
            dir.mkdirs()

        copyAssetTree("", dir)
        return dir.absolutePath
    }

    private fun copyAssetTree(path: String, target: File) {
        val children = assets.list(path) ?: return

        for (name in children) {
            val rel = if (path.isEmpty()) name else "$path/$name"
            val out = File(target, rel)
            val nested = assets.list(rel) ?: emptyArray()

            if (nested.isNotEmpty()) {
                out.mkdirs()
                copyAssetTree(rel, target)
            } else {
                out.parentFile?.mkdirs()
                assets.open(rel).use { input ->
                    out.outputStream().use { output -> input.copyTo(output) }
                }
            }
        }
    }

    /**
     * A frame drawn straight after a rotation is dropped, because the window has
     * not committed its new buffers yet. Repeat it a few times so the preview
     * settles by itself instead of staying black until the button is tapped.
     */
    private fun scheduleDraws() {
        for (delay in longArrayOf(0L, 120L, 400L)) {
            engine.postDelayed({ EngineBridge.nativeRenderTestPattern(frame++) },
                delay)
        }
    }

    private val permissions =
        registerForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) { results ->
            dialogInFlight = false
            cameraGranted = hasCameraPermission()
            if (results[Manifest.permission.CAMERA] == false) cameraDeniedOnce = true
            if (cameraGranted) cameraDeniedOnce = false
            // CAMERA granted is enough to start capture (mic is best-effort
            // and must not block the picture), so re-push the current
            // surface to turn the test pattern into the real camera.
            if (results[Manifest.permission.CAMERA] == true) {
                val surface = lastSurface
                if (surface != null && lastWidth > 0 && lastHeight > 0) {
                    pushSurface(surface, lastWidth, lastHeight)
                }
            }
        }

    private val screenConsent =
        registerForActivityResult(ActivityResultContracts.StartActivityForResult()) { result ->
            dialogInFlight = false
            val data = result.data
            if (result.resultCode == RESULT_OK && data != null) {
                // Android 14+ requires the mediaProjection foreground
                // service to be running before the token is used.
                startForegroundService(Intent(this, ScreenShareService::class.java))
                engine.post {
                    if (lastWidth > 0 && lastHeight > 0) ensureEngine(lastWidth, lastHeight)
                    screenController?.start(result.resultCode, data)
                    // Truthful tag: sharing only once the controller really
                    // created its VirtualDisplay (isSharing runs on this
                    // engine thread, same as start()).
                    val ok = screenController?.isSharing == true
                    val line = EngineBridge.nativeGlInfo()
                    runOnUiThread {
                        sharingScreen = ok
                        status = line
                    }
                }
            }
        }

    // Photo picker: constructed as a property (before STARTED, like screenConsent);
    // callback arrives on the UI thread, native start marshalled to engine thread.
    private val mediaPicker = MediaImagePicker(this) { result ->
        if (result.isSuccess) {
            val path = result.path!!
            val w = result.width!!
            val h = result.height!!
            val mode = result.colorMode!!
            engine.post {
                val ok = EngineBridge.nativeStartImage(path, w, h, 30, mode)
                val line = EngineBridge.nativeGlInfo()
                runOnUiThread {
                    imageActive = ok
                    imageStatusLine = if (ok) {
                        getString(R.string.status_photo_overlay_format, path.substringAfterLast('/'), w, h)
                    } else {
                        getString(R.string.status_photo_failed_to_start)
                    }
                    status = line
                }
            }
        } else {
            // Cancel/failure: report only — any running photo is untouched.
            imageStatusLine = when (result.error) {
                "cancelled" -> getString(R.string.status_photo_picker_cancelled)
                else -> getString(R.string.status_photo_error_format, result.error ?: getString(R.string.common_unknown))
            }
        }
    }

    // Video clip picker (mirrors mediaPicker): GetContent video/*, copy the picked
    // content:// stream to a real cache file, then nativeStartVideo on the engine thread.
    private val videoPicker =
        registerForActivityResult(ActivityResultContracts.GetContent()) { uri ->
            if (uri == null) {
                videoStatusLine = getString(R.string.status_clip_picker_cancelled)
                return@registerForActivityResult
            }
            Thread {
                try {
                    val outFile = File(cacheDir, "media-clip-${System.currentTimeMillis()}.mp4")
                    val copied = contentResolver.openInputStream(uri)?.use { input ->
                        outFile.outputStream().use { output -> input.copyTo(output) }
                        true
                    } ?: false
                    if (!copied) throw IllegalStateException(getString(R.string.status_clip_open_failed))
                    if (!isFinishing && !isDestroyed) {
                        engine.post {
                            val ok = EngineBridge.nativeStartVideo(outFile.absolutePath, true)
                            val line = EngineBridge.nativeGlInfo()
                            runOnUiThread {
                                videoActive = ok
                                videoStatusLine = if (ok) getString(R.string.status_clip_playing) else getString(R.string.status_clip_failed_to_start)
                                status = line
                            }
                        }
                    }
                } catch (e: Exception) {
                    runOnUiThread {
                        videoStatusLine = getString(R.string.status_clip_error_format, e.message ?: getString(R.string.common_unknown))
                    }
                }
            }.start()
        }

    // Test button: collect native diagnostics on the engine thread, fill the
    // Permissions placeholder from existing helpers, save repo.txt + copy to clipboard.
    private fun runTestDiagnostics() {
        val w = lastWidth
        val h = lastHeight
        engine.post {
            var text: String
            var note: String
            try {
                // Tapped before the first surface ran ensureEngine: start it here
                // (same engine thread + last surface sizes as pushSurface) so the
                // diagnostics below describe a real engine, not "not created".
                if (w > 0 && h > 0) ensureEngine(w, h)
                val permText = buildString {
                    appendLine("Permissions:")
                    appendLine("camera: " + if (hasCameraPermission()) "granted" else "denied")
                    appendLine(
                        "microphone: " + if (
                            ContextCompat.checkSelfPermission(
                                this@MainActivity, Manifest.permission.RECORD_AUDIO,
                            ) == PackageManager.PERMISSION_GRANTED
                        ) "granted" else "denied",
                    )
                    appendLine("record: unknown")
                    appendLine("screen notifications: unknown")
                }.trimEnd()
                text = EngineBridge.collectDiag()
                    .replace("Permissions: <filled by UI next round>", permText)
                note = getString(R.string.status_test_copied)
            } catch (e: Exception) {
                // Exception text can carry paths/URLs — keep it out of repo.txt.
                Log.e("ObsPhoneTest", "collectDiag failed: ${e.javaClass.simpleName}")
                text = buildString {
                    appendLine("=== OBS Studio for Phone diagnostics — paste this whole block into chat ===")
                    appendLine("error: engine")
                    appendLine("=== end diagnostics ===")
                }
                note = getString(R.string.status_test_error_format, "engine")
            }
            val dir = getExternalFilesDir(null) ?: cacheDir
            var saved = false
            try {
                File(dir, "repo.txt").writeText(text)
                saved = true
            } catch (_: Exception) {
                try {
                    File(cacheDir, "repo.txt").writeText(text)
                    saved = true
                } catch (_: Exception) {
                }
            }
            if (!saved) note = getString(R.string.status_test_write_failed)
            runOnUiThread {
                if (saved) {
                    val clipboard = getSystemService(ClipboardManager::class.java)
                    clipboard?.setPrimaryClip(ClipData.newPlainText("repo.txt", text))
                }
                Toast.makeText(this@MainActivity, note, Toast.LENGTH_LONG).show()
                status = note
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        EngineBridge.bindContext(applicationContext)
        status = getString(R.string.status_starting)

        prefs().let { saved ->
            serverUrl = saved.getString("server_url", serverUrl) ?: serverUrl
            videoBitrate = saved.getInt("video_bitrate", videoBitrate)
            useHevc = saved.getString("codec", "h264") == "hevc"
        }

        cameraController = CameraController(this, engine) { line ->
            runOnUiThread {
                cameraStatusLine = line
                // Green chip honesty: active only once the session is
                // actually configured ("camera live"), off on any failure.
                when {
                    line.startsWith("camera live") -> cameraActive = true
                    line.contains("failed") || line.contains("denied") ||
                        line.contains("error") || line.contains("disconnected") ||
                        line.contains("unavailable") || line.contains("no preview") ->
                        cameraActive = false
                }
            }
        }
        screenController = ScreenShareController(this, engine) { line ->
            runOnUiThread {
                screenStatusLine = line
                // Keep the tag honest after consent too: failure lines turn
                // sharing off (chip detail shows the failure), a real
                // "screen WxH@fps" line turns it on. Failure check first:
                // "screen source start failed" also starts with "screen ".
                when {
                    line.contains("failed") || line.contains("unavailable") ||
                        line.contains("no media projection") -> sharingScreen = false
                    line.startsWith("screen ") -> sharingScreen = true
                }
            }
        }

        cameraGranted = hasCameraPermission()

        if (!EngineBridge.nativeIsPreview() && !hasCapturePermissions()) {
            launchCameraPermissionRequest()
        }

        setContent {
            // While recording/streaming, refresh timers and the status line
            // (bytes, dropped frames) once a second from the engine thread.
            LaunchedEffect(recording, streaming) {
                while (recording || streaming) {
                    nowTick = SystemClock.elapsedRealtime()
                    kotlinx.coroutines.delay(1000)
                    engine.post {
                        // Native truth wins over UI state: if the engine
                        // stopped on its own, never keep showing LIVE/REC.
                        val nativeRecording = EngineBridge.nativeIsRecording()
                        val nativeStreaming = EngineBridge.nativeIsStreaming()
                        // Native dropped a recording we thought was live:
                        // publish its Gallery entry before the UI downgrade.
                        if (recording && !nativeRecording) finishPendingRecording()
                        val line = EngineBridge.nativeGlInfo()
                        runOnUiThread {
                            status = line
                            if (recording && !nativeRecording) {
                                recording = false
                                recStartedAt = 0L
                                recordStatusLine = getString(R.string.status_recording_stopped_err)
                                recordOk = false
                            }
                            if (streaming && !nativeStreaming) {
                                streaming = false
                                streamStartedAt = 0L
                                streamStatusLine = getString(R.string.status_go_live_stopped_err)
                                streamOk = false
                            }
                        }
                    }
                }
            }

            MaterialTheme(
                colorScheme = darkColorScheme(
                    primary = Color(0xFF9AA0A6),
                    background = Color.Black,
                    surface = Color(0xFF1A1A1C),
                    onSurface = Color.White,
                ),
            ) {
                Box(
                    modifier = Modifier
                        .fillMaxSize()
                        .background(Color.Black),
                ) {
                    // Exactly what is on the preview, using the engine's own
                    // display priority (screen share > camera > test
                    // pattern — see refresh_display_source in the core):
                    // the big tag over the preview never has to guess.
                    val onAir = recording || streaming
                    val previewKind = when {
                        sharingScreen -> 2
                        cameraActive -> 1
                        else -> 0
                    }
                    val previewName = stringResource(when (previewKind) {
                        2 -> R.string.preview_source_screen_share
                        1 -> R.string.preview_source_camera
                        else -> R.string.preview_source_test_pattern
                    })
                    val previewDetail = when {
                        sharingScreen -> screenStatusLine.ifBlank { stringResource(R.string.preview_detail_sharing_screen) }
                        cameraActive -> displayStatusLine(cameraStatusLine).ifBlank { stringResource(R.string.preview_detail_capturing) }
                        else -> if (!surfaceReady) {
                            stringResource(R.string.preview_detail_not_attached_format, status)
                        } else if (EngineBridge.nativeIsPreview()) {
                            stringResource(R.string.preview_build)
                        } else {
                            stringResource(R.string.preview_detail_fallback_camera_screen_off)
                        }
                    }
                    // Big capture size while the camera is really live,
                    // parsed from its status line ("camera live 1280x720@30").
                    val camSize = if (cameraActive) {
                        Regex("""(\d+x\d+)""").find(cameraStatusLine)?.value ?: ""
                    } else {
                        ""
                    }
                    val previewTrailerMinutes = listOfNotNull(
                        if (recording) "REC ${((nowTick - recStartedAt).coerceAtLeast(0) / 60000)} min" else null,
                        if (streaming) "LIVE ${((nowTick - streamStartedAt).coerceAtLeast(0) / 60000)} min" else null,
                    ).joinToString(" · ")
                    val previewDescription = when {
                        sharingScreen -> "Screen share preview"
                        cameraActive -> if (camSize.isNotBlank()) "Camera preview, $camSize" else "Camera preview"
                        else -> "Test pattern preview"
                    }
                    val previewTrailer = listOfNotNull(
                        if (recording) stringResource(R.string.timer_rec_format, fmtElapsed(recStartedAt, nowTick)) else null,
                        if (streaming) stringResource(R.string.timer_live_format, fmtElapsed(streamStartedAt, nowTick)) else null,
                    ).joinToString(" · ")

                    PreviewSurface(
                        onCreated = { surface, width, height ->
                            pushSurface(surface, width, height)
                        },
                        onChanged = { surface, width, height ->
                            pushSurface(surface, width, height)
                        },
                        onDestroyed = { surface ->
                            engine.post {
                                EngineBridge.nativeDetachSurface(surface)
                                // Only forget the surface that was actually
                                // detached; a stale destroy belongs to the old
                                // window and must not detach the new one.
                                val wasCurrentSurface =
                                    surface === attachedSurface || surface === lastSurface
                                if (surface === attachedSurface)
                                    attachedSurface = null
                                // Same guard for the re-push cache: a destroyed
                                // surface must never be pushed again later.
                                if (surface === lastSurface)
                                    lastSurface = null
                                if (wasCurrentSurface)
                                    runOnUiThread { surfaceReady = false }
                            }
                        },
                        previewDescription = previewDescription,
                    )


                    // Preview frame: thick red edge while recording/streaming
                    // (on air), a quiet grey window edge the rest of the time.
                    Box(
                        modifier = Modifier
                            .fillMaxSize()
                            .border(
                                if (onAir) 3.dp else 1.dp,
                                if (onAir) ObsRed else Color(0xFF45454C),
                            ),
                    )

                    Column(modifier = Modifier.fillMaxSize()) {
                        // Top bar: title, engine status, live REC/LIVE badges.
                        Row(
                            modifier = Modifier
                                .fillMaxWidth()
                                .background(Color(0x99000000))
                                .padding(horizontal = 12.dp, vertical = 8.dp),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            Column(modifier = Modifier.weight(1f)) {
                                Text(
                                    stringResource(R.string.app_title_version_format, EngineBridge.nativeVersion()),
                                    color = Color.White,
                                    fontSize = 16.sp,
                                    fontWeight = FontWeight.Bold,
                                )
                                Text(
                                    status,
                                    color = Color(0xFFBDBDC4),
                                    fontSize = 12.sp,
                                    maxLines = 2,
                                )
                            }
                            if (recording) {
                                LiveBadge("REC", recStartedAt, nowTick, pulseEnabled = !isReducedMotion())
                            }
                            if (streaming) {
                                Spacer(modifier = Modifier.width(8.dp))
                                LiveBadge("LIVE", streamStartedAt, nowTick, pulseEnabled = !isReducedMotion())
                            }
                        }

                        // Preview area: the part of the screen that is not
                        // chrome. The source tag sits in its top-left corner
                        // (desktop OBS shows the active scene/source here).
                        Box(
                            modifier = Modifier
                                .weight(1f)
                                .fillMaxWidth(),
                        ) {
                            PreviewSourceTag(
                                source = previewName,
                                detail = previewDetail,
                                trailer = previewTrailer,
                                trailerMinutes = previewTrailerMinutes,
                                bigSize = camSize,
                                realSource = previewKind != 0,
                                modifier = Modifier
                                    .align(Alignment.TopStart)
                                    .padding(12.dp),
                            )
                        }

                        // OBS-style dock separator, then the control deck.
                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(1.dp)
                                .background(Color(0xFF3A3A40)),
                        )

                        // Portrait: docks stacked in one column.
                        // Landscape (e.g. tablet): docks side by side, so
                        // the deck stays short and the preview stays tall.
                        BoxWithConstraints(
                            modifier = Modifier
                                .fillMaxWidth()
                                .background(Color(0xF21A1A1C))
                                .padding(horizontal = 12.dp, vertical = 10.dp),
                        ) {
                            if (maxWidth > maxHeight) {
                                Row(
                                    // Same cap+scroll as portrait: with 48dp buttons the
                                    // side-by-side deck's intrinsic height grows; cap keeps
                                    // the weighted preview >= ~38% instead of clipping.
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .heightIn(max = maxHeight * 0.62f)
                                        .verticalScroll(rememberScrollState()),
                                    horizontalArrangement = Arrangement.spacedBy(16.dp),
                                    verticalAlignment = Alignment.Top,
                                ) {
                                    SourcesSection(Modifier.weight(1.2f))
                                    ControlsSection(Modifier.weight(1.05f))
                                    if (!EngineBridge.nativeIsPreview()) {
                                        StreamSection(Modifier.weight(1.3f))
                                    }
                                }
                            } else {
                                Column(
                                    // Cap deck height + scroll: at large font scales the
                                    // stacked docks can exceed the screen; cap keeps the
                                    // weighted preview at least ~38% of remaining height.
                                    modifier = Modifier
                                        .heightIn(max = maxHeight * 0.62f)
                                        .verticalScroll(rememberScrollState()),
                                    verticalArrangement = Arrangement.spacedBy(8.dp),
                                ) {
                                    SourcesSection(Modifier.fillMaxWidth())
                                    ControlsSection(Modifier.fillMaxWidth(), portrait = true)
                                    StreamSection(Modifier.fillMaxWidth())
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /**
     * OBS "Sources" dock: what is capturing right now (green = live), which
     * one is actually on the preview (green border + "on preview" detail,
     * same screen > camera > pattern priority as the engine), and the mic
     * line from the mixer dock. There is no real mic level in the UI state,
     * so the mic row reports state only — no fake meter.
     */
    @Composable
    private fun SourcesSection(modifier: Modifier = Modifier) {
        Column(
            modifier = modifier,
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            DockHeader(stringResource(R.string.dock_sources))
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                SourceChip(
                    stringResource(R.string.chip_camera),
                    cameraActive,
                    displayStatusLine(cameraStatusLine),
                    Modifier.weight(1f),
                    onPreview = cameraActive && !sharingScreen,
                )
                SourceChip(
                    stringResource(R.string.chip_screen),
                    sharingScreen,
                    screenStatusLine,
                    Modifier.weight(1f),
                    onPreview = sharingScreen,
                )
                SourceChip(
                    stringResource(R.string.chip_pattern),
                    !cameraActive && !sharingScreen && !imageActive && !videoActive,
                    if (EngineBridge.nativeIsPreview()) {
                        stringResource(R.string.preview_build)
                    } else {
                        stringResource(R.string.chip_pattern_fallback)
                    },
                    Modifier.weight(1f),
                    onPreview = !cameraActive && !sharingScreen && !imageActive && !videoActive,
                )
                SourceChip(
                    stringResource(R.string.chip_photo),
                    imageActive,
                    imageStatusLine,
                    Modifier.weight(1f),
                    onPreview = imageActive && !sharingScreen && !cameraActive,
                )
                SourceChip(
                    stringResource(R.string.chip_clip),
                    videoActive,
                    videoStatusLine,
                    Modifier.weight(1f),
                    onPreview = videoActive && !sharingScreen && !cameraActive && !imageActive,
                )
            }
            val micDenied = cameraStatusLine.contains("denied")
            val micText = when {
                EngineBridge.nativeIsPreview() -> stringResource(R.string.mic_off_preview_build)
                micDenied -> stringResource(R.string.mic_permission_denied)
                cameraStatusLine.contains("error") ||
                    cameraStatusLine.contains("failed") ||
                    cameraStatusLine.contains("unavailable") ->
                    stringResource(R.string.mic_not_started_camera_problem)
                cameraActive -> stringResource(R.string.mic_with_camera_no_level_meter)
                cameraStatusLine.contains("stopped") -> stringResource(R.string.mic_stopped)
                else -> stringResource(R.string.mic_idle_starts_with_camera)
            }
            MicMixerLine(micText, on = cameraActive && !micDenied)
        }
    }

    /** OBS "Controls" dock: source actions, then record / go-live. */
    @Composable
    private fun ControlsSection(modifier: Modifier = Modifier, portrait: Boolean = false) {
        Column(
            modifier = modifier,
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            DockHeader(stringResource(R.string.dock_controls))
            // No prompt may have appeared yet (e.g. it was dismissed):
            // say so plainly and offer one tap to ask again.
            if (!EngineBridge.nativeIsPreview() && !cameraGranted) {
                Text(
                    stringResource(R.string.controls_camera_mic_off_prompt),
                    color = Color(0xFFFFD34D),
                    fontSize = 12.sp,
                    maxLines = 2,
                )
                // Subtle pulse, only while this button is on screen.
                val pulseTransition = rememberInfiniteTransition(label = "allow-camera-pulse")
                val pulseAlpha by pulseTransition.animateFloat(
                    initialValue = 0.72f,
                    targetValue = 1f,
                    animationSpec = infiniteRepeatable(
                        animation = tween(durationMillis = 700),
                        repeatMode = RepeatMode.Reverse,
                    ),
                    label = "allow-camera-alpha",
                )
                ObsButton(
                    text = stringResource(R.string.button_allow_camera_mic),
                    container = ObsRed,
                    modifier = Modifier.fillMaxWidth().alpha(if (isReducedMotion()) 1f else pulseAlpha),
                ) {
                    launchCameraPermissionRequest()
                }
                // Denied with "never ask again": the system dialog will
                // never show, so the only way back is the app Settings page.
                if (cameraDeniedOnce &&
                    !shouldShowRequestPermissionRationale(Manifest.permission.CAMERA)
                ) {
                    ObsButton(
                        text = stringResource(R.string.button_open_settings),
                        container = ObsAccent,
                        modifier = Modifier.fillMaxWidth(),
                    ) {
                        try {
                            startActivity(
                                Intent(
                                    Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                                    Uri.parse("package:$packageName"),
                                ),
                            )
                        } catch (_: Exception) {
                        }
                    }
                }
            }
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                ObsButton(
                    text = stringResource(
                        if (EngineBridge.nativeIsPreview()) R.string.button_test_pattern else R.string.button_restart_camera
                    ),
                    container = ObsBtnIdle,
                    modifier = Modifier.weight(1f),
                ) {
                    // No CAMERA grant: ask for it instead of failing silently.
                    if (!EngineBridge.nativeIsPreview() && !hasCameraPermission()) {
                        launchCameraPermissionRequest()
                    } else {
                        engine.post {
                            if (lastWidth > 0 && lastHeight > 0) ensureEngine(lastWidth, lastHeight)
                            if (EngineBridge.nativeIsPreview()) {
                                EngineBridge.nativeRenderTestPattern(frame++)
                            } else {
                                cameraController?.start(force = true)
                                // Green waits for "camera live" from the
                                // controller callback, not this start attempt.
                                runOnUiThread { cameraGranted = true }
                                // Lost preview too? Re-push the stored surface
                                // so a failed attach heals without app restart.
                                val storedSurface = lastSurface
                                if (!surfaceReady && storedSurface != null &&
                                    lastWidth > 0 && lastHeight > 0
                                ) {
                                    pushSurface(storedSurface, lastWidth, lastHeight)
                                }
                            }
                            val line = EngineBridge.nativeGlInfo()
                            runOnUiThread { status = line }
                        }
                    }
                }
                if (!EngineBridge.nativeIsPreview()) {
                    ObsButton(
                        text = stringResource(if (sharingScreen) R.string.button_stop_share else R.string.button_share_screen),
                        container = if (sharingScreen) {
                            ObsGreenDark
                        } else {
                            ObsBtnIdle
                        },
                        modifier = Modifier.weight(1f),
                    ) {
                        if (sharingScreen) {
                            engine.post {
                                screenController?.stop()
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    sharingScreen = false
                                    status = line
                                }
                            }
                        } else {
                            val manager = getSystemService(
                                MediaProjectionManager::class.java,
                            )
                            val consentIntent =
                                manager?.createScreenCaptureIntent()
                            if (consentIntent != null) {
                                try {
                                    dialogInFlight = true
                                    screenConsent.launch(consentIntent)
                                } catch (_: Exception) {
                                    dialogInFlight = false
                                }
                            }
                        }
                    }
                    ObsButton(
                        text = stringResource(if (imageActive) R.string.button_remove_photo else R.string.button_add_photo),
                        container = if (imageActive) ObsGreenDark else ObsBtnIdle,
                        modifier = Modifier.weight(1f),
                        a11yDescription = stringResource(if (imageActive) R.string.a11y_remove_photo_overlay else R.string.a11y_add_photo_overlay),
                    ) {
                        if (imageActive) {
                            engine.post {
                                EngineBridge.nativeStopImage()
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    imageActive = false
                                    imageStatusLine = getString(R.string.status_photo_removed)
                                    status = line
                                }
                            }
                        } else {
                            mediaPicker.launch()
                        }
                    }
                    ObsButton(
                        text = stringResource(if (videoActive) R.string.button_stop_clip else R.string.button_clip),
                        container = if (videoActive) ObsGreenDark else ObsBtnIdle,
                        modifier = Modifier.weight(1f),
                        a11yDescription = stringResource(if (videoActive) R.string.a11y_stop_video_clip else R.string.a11y_add_video_clip),
                    ) {
                        if (videoActive) {
                            engine.post {
                                EngineBridge.nativeStopVideo()
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    videoActive = false
                                    videoStatusLine = getString(R.string.status_clip_removed)
                                    status = line
                                }
                            }
                        } else {
                            videoPicker.launch("video/*")
                        }
                    }
                }
            }

            ObsButton(
                text = stringResource(R.string.button_test),
                container = ObsBtnIdle,
                modifier = Modifier.fillMaxWidth(),
                a11yDescription = stringResource(R.string.a11y_test_button),
            ) {
                runTestDiagnostics()
            }

            if (!EngineBridge.nativeIsPreview()) {
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    ObsButton(
                        text = if (recording) {
                            stringResource(R.string.control_stop_timer_format, fmtElapsed(recStartedAt, nowTick))
                        } else {
                            stringResource(R.string.button_record)
                        },
                        container = if (recording) ObsRed else ObsBtnIdle,
                        modifier = Modifier.weight(1f),
                        tall = portrait && recording,
                        a11yDescription = if (recording) "Recording, elapsed ${((nowTick - recStartedAt).coerceAtLeast(0) / 60000)} min" else "Record",
                    ) {
                        // Ignore rapid repeat taps until this toggle lands:
                        // its engine job would otherwise read stale state.
                        if (!recordToggleInFlight) {
                            recordToggleInFlight = true
                            val wasRecording = recording
                            if (!wasRecording) {
                                // Optimistic REC: badge/button/trailer all read `recording`,
                                // so light them NOW; the engine result below downgrades
                                // instantly (recording=false + error line) if start failed.
                                recording = true
                                recStartedAt = SystemClock.elapsedRealtime()
                                nowTick = recStartedAt
                                recordStatusLine = ""
                            }
                            engine.post {
                                val startedOk = if (wasRecording) {
                                    EngineBridge.nativeStopRecording()
                                    true
                                } else {
                                    EngineBridge.nativeStartRecording(
                                        createRecordingTarget(),
                                    )
                                }
                                val nativeNow = startedOk && EngineBridge.nativeIsRecording()
                                // The engine is the truth after the tap: a
                                // failed start leaves recording=false, so the
                                // button never shows a running state.
                                val nowRecording = nativeNow
                                val destLabel = pendingRecordingLabel
                                val recOk = (nowRecording && !wasRecording) || (!nowRecording && wasRecording)
                                val recLine = when {
                                    nowRecording && !wasRecording ->
                                        getString(R.string.status_recording_saved_format, destLabel)
                                    !nowRecording && wasRecording -> {
                                        finishPendingRecording()
                                        getString(R.string.status_recording_stopped_saved_format, destLabel)
                                    }
                                    wasRecording && nowRecording ->
                                        getString(R.string.status_recording_failed_err)
                                    else -> {
                                        discardPendingRecording()
                                        getString(R.string.status_recording_failed_err)
                                    }
                                }
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    recording = nowRecording
                                    recordToggleInFlight = false
                                    recordStatusLine = recLine
                                    recordOk = recOk
                                    recStartedAt = when {
                                        !nowRecording -> 0L
                                        else -> recStartedAt // keep optimistic tap time (start path) / original (stop ignored)
                                    }
                                    nowTick = recStartedAt
                                    status = line
                                }
                            }
                        }
                    }
                    ObsButton(
                        text = if (streaming) {
                            stringResource(R.string.control_stop_timer_format, fmtElapsed(streamStartedAt, nowTick))
                        } else {
                            stringResource(R.string.button_go_live)
                        },
                        container = if (streaming) ObsRed else ObsBtnIdle,
                        modifier = Modifier.weight(1f),
                        tall = portrait && streaming,
                        a11yDescription = if (streaming) "Live, elapsed ${((nowTick - streamStartedAt).coerceAtLeast(0) / 60000)} min" else stringResource(R.string.button_go_live),
                    ) {
                        // Same in-flight guard as Record: ignore rapid taps.
                        if (!streamToggleInFlight) {
                            streamToggleInFlight = true
                            engine.post {
                                val wasStreaming = streaming
                                if (wasStreaming) {
                                    EngineBridge.nativeStopStreaming()
                                } else {
                                    EngineBridge.nativeStartStreaming(
                                        serverUrl,
                                        streamKey,
                                    )
                                }
                                // The engine is the truth after the tap.
                                val nowStreaming = EngineBridge.nativeIsStreaming()
                                val streamOkNow = (nowStreaming && !wasStreaming) || (!nowStreaming && wasStreaming)
                                val liveLine = when {
                                    nowStreaming && !wasStreaming -> getString(R.string.status_you_are_live)
                                    !nowStreaming && wasStreaming -> getString(R.string.status_live_stopped)
                                    else -> getString(R.string.status_go_live_failed_err)
                                }
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    streaming = nowStreaming
                                    streamToggleInFlight = false
                                    streamStatusLine = liveLine
                                    streamOk = streamOkNow
                                    streamStartedAt = when {
                                        !nowStreaming -> 0L
                                        wasStreaming -> streamStartedAt
                                        else -> SystemClock.elapsedRealtime()
                                    }
                                    nowTick = streamStartedAt
                                    // Key now lives only in the native service;
                                    // clear the field so it is not left on screen.
                                    if (nowStreaming) streamKey = ""
                                    status = line
                                }
                            }
                        }
                    }
                }
                if (recordStatusLine.isNotBlank()) {
                    Text(
                        recordStatusLine,
                        color = if (!recordOk) {
                            Color(0xFFFF7A82)
                        } else {
                            Color(0xFF9BD8A7)
                        },
                        fontSize = 14.sp,
                        maxLines = 2,
                        modifier = Modifier.fillMaxWidth(),
                    )
                }
                if (streamStatusLine.isNotBlank()) {
                    Text(
                        streamStatusLine,
                        color = if (!streamOk) {
                            Color(0xFFFF7A82)
                        } else {
                            Color(0xFF9BD8A7)
                        },
                        fontSize = 14.sp,
                        maxLines = 2,
                        modifier = Modifier.fillMaxWidth(),
                    )
                }
            }
        }
    }

    /** OBS settings dock for the stream itself: destination + quality. */
    @Composable
    private fun StreamSection(modifier: Modifier = Modifier) {
        if (EngineBridge.nativeIsPreview()) return
        Column(
            modifier = modifier,
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            DockHeader(stringResource(R.string.dock_stream_settings))
            OutlinedTextField(
                value = serverUrl,
                onValueChange = {
                    serverUrl = it
                    prefs().edit().putString("server_url", it).apply()
                },
                label = {
                    Text(
                        stringResource(
                            if (serverUrl.startsWith("rtmps://")) {
                                R.string.stream_server_url_secure
                            } else {
                                R.string.stream_server_url_unencrypted
                            }
                        ),
                    )
                },
                singleLine = true,
                colors = obsFieldColors(),
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = streamKey,
                onValueChange = { streamKey = it },
                label = { Text(stringResource(R.string.stream_key_label)) },
                singleLine = true,
                visualTransformation = PasswordVisualTransformation(),
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Password),
                colors = obsFieldColors(),
                modifier = Modifier.fillMaxWidth(),
            )

            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                for (preset in listOf(1_500_000, 2_500_000, 5_000_000)) {
                    ObsButton(
                        text = stringResource(
                            if (videoBitrate == preset) R.string.bitrate_selected_format else R.string.bitrate_format,
                            preset / 1_000_000,
                        ),
                        container = if (videoBitrate == preset) {
                            ObsAccent
                        } else {
                            ObsBtnIdle
                        },
                        modifier = Modifier.weight(1f),
                        a11yDescription = stringResource(
                            if (videoBitrate == preset) R.string.bitrate_a11y_selected_format else R.string.bitrate_a11y_not_selected_format,
                            preset / 1_000_000,
                        ),
                    ) {
                        videoBitrate = preset
                        prefs().edit()
                            .putInt("video_bitrate", preset).apply()
                        engine.post {
                            EngineBridge.nativeSetBitrates(
                                preset,
                                128_000,
                            )
                        }
                    }
                }
                ObsButton(
                    text = stringResource(if (useHevc) R.string.codec_hevc else R.string.codec_h264),
                    container = if (useHevc) ObsAccent else ObsBtnIdle,
                    modifier = Modifier.weight(1f),
                    a11yDescription = stringResource(R.string.codec_a11y_current_format, stringResource(if (useHevc) R.string.codec_hevc else R.string.codec_h264)),
                ) {
                    useHevc = !useHevc
                    prefs().edit()
                        .putString(
                            "codec",
                            if (useHevc) "hevc" else "h264",
                        ).apply()
                    engine.post {
                        EngineBridge.nativeSetVideoCodec(
                            if (useHevc) "hevc" else "h264",
                        )
                    }
                }
            }
            Text(
                stringResource(R.string.stream_bitrate_note),
                color = Color(0xFFBDBDC4),
                fontSize = 12.sp,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
    }

    override fun onResume() {
        super.onResume()
        cameraGranted = hasCameraPermission()
        if (cameraGranted) cameraDeniedOnce = false
        // Dialogs (permission/consent) may not re-fire surfaceChanged;
        // re-push so a stopped camera restarts on return.
        val surface = lastSurface
        if (surface != null && lastWidth > 0 && lastHeight > 0 && !dialogInFlight) {
            pushSurface(surface, lastWidth, lastHeight)
        }
    }

    override fun onPause() {
        super.onPause()
        // A system dialog pausing us is not "backgrounded": keep capture
        // and any recording/stream exactly as they are.
        if (dialogInFlight) return
        // Backgrounded: Android blocks background camera access, and a
        // recording/stream would silently go black. Stop everything
        // cleanly (MP4 is finalised on stop); returning re-pushes the
        // surface, which restarts capture.
        engine.post {
            screenController?.stop()
            cameraController?.stop()
            EngineBridge.nativeStopCapture()
            EngineBridge.nativeStopRecording()
            finishPendingRecording()
            EngineBridge.nativeStopStreaming()
            runOnUiThread {
                recording = false
                streaming = false
                sharingScreen = false
                cameraActive = false
                cameraStatusLine = LOGIC_STOPPED_BACKGROUND
                recStartedAt = 0L
                streamStartedAt = 0L
            }
        }
    }

    override fun onDestroy() {
        // Close capture sessions before the engine (and its readers) go
        // away; all run on the engine thread, in this order.
        screenController?.let { controller -> engine.post { controller.stop() } }
        cameraController?.let { controller -> engine.post { controller.stop() } }
        engine.post {
            EngineBridge.nativeStopRecording()
            finishPendingRecording()
        }
        engine.post { EngineBridge.nativeStop() }
        engineThread.quitSafely()
        super.onDestroy()
    }
}

/* ------------------------------------------------------------------ UI bits */

private val ObsRed = Color(0xFFE81123)
private val ObsGreen = Color(0xFF2FA84F)
private val ObsGreenDark = Color(0xFF1F5C33)
private val ObsBtnIdle = Color(0xFF2E2E33)
private val ObsAccent = Color(0xFF3D5A80)

@Composable
private fun obsFieldColors() = OutlinedTextFieldDefaults.colors(
    focusedBorderColor = Color(0xFF6B7280),
    unfocusedBorderColor = Color(0xFF3A3A40),
    focusedTextColor = Color.White,
    unfocusedTextColor = Color.White,
    focusedLabelColor = Color(0xFFBDBDC4),
    unfocusedLabelColor = Color(0xFFBDBDC4),
    cursorColor = Color.White,
    focusedContainerColor = Color(0xFF232327),
    unfocusedContainerColor = Color(0xFF232327),
)

@Composable
private fun ObsButton(
    text: String,
    container: Color,
    modifier: Modifier = Modifier,
    tall: Boolean = false,
    a11yDescription: String? = null,
    onClick: () -> Unit,
) {
    val desc = a11yDescription
    Button(
        onClick = onClick,
        // 48dp minimum touch target (a11y); tall (portrait Stop) stays 56dp.
        modifier = (if (tall) modifier.heightIn(min = 56.dp) else modifier.heightIn(min = 48.dp))
            .then(
                if (desc != null) {
                    Modifier.semantics { contentDescription = desc }
                } else {
                    Modifier
                }
            ),
        colors = ButtonDefaults.buttonColors(
            containerColor = container,
            contentColor = Color.White,
        ),
        shape = RoundedCornerShape(10.dp),
    ) {
        Text(
            text,
            fontSize = 13.sp,
            fontWeight = FontWeight.SemiBold,
            maxLines = 2,
            overflow = TextOverflow.Ellipsis,
        )
    }
}

@Composable
private fun SourceChip(
    label: String,
    active: Boolean,
    detail: String,
    modifier: Modifier = Modifier,
    onPreview: Boolean = false,
) {
    // The chip that is actually on the preview gets a green edge and says
    // so in its detail line — other running sources stay plainly green.
    val shownDetail = if (onPreview) {
        if (detail.isBlank()) stringResource(R.string.chip_on_preview)
        else stringResource(R.string.chip_on_preview_detail_format, detail)
    } else {
        detail
    }
    // TalkBack: state in words ("Camera, live, on preview, …"), not just the dot color.
    val chipState = buildString {
        append(stringResource(if (active) R.string.chip_state_live else R.string.chip_state_off))
        if (onPreview) append(stringResource(R.string.chip_state_on_preview_suffix))
        if (detail.isNotBlank()) append(", ").append(detail)
    }
    val chipA11y = stringResource(R.string.chip_a11y_format, label, chipState)
    Column(
        modifier = modifier
            .semantics(mergeDescendants = true) { contentDescription = chipA11y }
            .background(
                if (active) Color(0xFF1C3325) else Color(0xFF26262A),
                RoundedCornerShape(8.dp),
            )
            .border(
                1.dp,
                if (onPreview) ObsGreen else Color.Transparent,
                RoundedCornerShape(8.dp),
            )
            .padding(horizontal = 10.dp, vertical = 6.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(8.dp)
                    .background(
                        if (active) ObsGreen else Color(0xFF6E6E76),
                        CircleShape,
                    ),
            )
            Spacer(modifier = Modifier.width(6.dp))
            Text(
                label,
                color = Color.White,
                fontSize = 13.sp,
                fontWeight = if (active) FontWeight.Bold else FontWeight.Normal,
            )
        }
        if (shownDetail.isNotBlank()) {
            Text(
                shownDetail,
                color = if (onPreview) Color(0xFF9BD8A7) else Color(0xFF9A9AA3),
                fontSize = 12.sp,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
    }
}

/* Internal logic literals: compared by contains() in mic/chip logic — never localized.
   Display sites map these to localized text via displayStatusLine(). */
private const val LOGIC_PERMISSION_DENIED = "permission denied"
private const val LOGIC_STOPPED_BACKGROUND = "stopped (background)"

@Composable
private fun displayStatusLine(line: String): String = when (line) {
    LOGIC_PERMISSION_DENIED -> stringResource(R.string.status_permission_denied)
    LOGIC_STOPPED_BACKGROUND -> stringResource(R.string.status_camera_stopped_background)
    else -> line
}

/** Small grey dock title, like the desktop OBS dock headers. */
@Composable
private fun DockHeader(text: String) {
    Text(
        text.uppercase(),
        color = Color(0xFF9A9AA3),
        fontSize = 11.sp,
        fontWeight = FontWeight.Bold,
        maxLines = 1,
    )
}

/**
 * Mixer-dock mic row. State only: the app has no mic level in its UI
 * state, so this never draws a fake meter.
 */
@Composable
private fun MicMixerLine(text: String, on: Boolean) {
    val micA11y = stringResource(R.string.mic_a11y_format, text)
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .semantics(mergeDescendants = true) { contentDescription = micA11y }
            .background(Color(0xFF26262A), RoundedCornerShape(8.dp))
            .padding(horizontal = 10.dp, vertical = 7.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(8.dp)
                .background(if (on) ObsGreen else Color(0xFF6E6E76), CircleShape),
        )
        Spacer(modifier = Modifier.width(6.dp))
        Text(
            stringResource(R.string.mic_label),
            color = Color.White,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
        )
        Spacer(modifier = Modifier.width(8.dp))
        Text(
            text,
            color = Color(0xFFBDBDC4),
            fontSize = 11.sp,
            maxLines = 2,
            overflow = TextOverflow.Ellipsis,
            modifier = Modifier.weight(1f),
        )
    }
}

/**
 * Big tag in the preview corner naming the source that is on the
 * preview right now, with its status detail and the REC/LIVE timers
 * while on air. Real sources get a green dot; the test pattern grey.
 */
@Composable
private fun PreviewSourceTag(
    source: String,
    detail: String,
    trailer: String,
    realSource: Boolean,
    modifier: Modifier = Modifier,
    bigSize: String = "",
    trailerMinutes: String = "",
) {
    val tagDesc = listOf(stringResource(R.string.chip_a11y_format, source, stringResource(R.string.chip_on_preview)), bigSize, detail, trailerMinutes)
        .filter { it.isNotBlank() }.joinToString(", ")
    Column(
        modifier = modifier
            .semantics(mergeDescendants = true) { contentDescription = tagDesc }
            .background(Color(0xB3000000), RoundedCornerShape(10.dp))
            .border(1.dp, Color(0xFF45454C), RoundedCornerShape(10.dp))
            .padding(horizontal = 12.dp, vertical = 8.dp),
        verticalArrangement = Arrangement.spacedBy(2.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Box(
                modifier = Modifier
                    .size(10.dp)
                    .background(
                        if (realSource) ObsGreen else Color(0xFF9A9AA3),
                        CircleShape,
                    ),
            )
            Spacer(modifier = Modifier.width(8.dp))
            Text(
                stringResource(R.string.preview_on_preview_format, source),
                color = Color.White,
                fontSize = 15.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
        if (bigSize.isNotBlank()) {
            Text(
                bigSize,
                color = Color(0xFF9BD8A7),
                fontSize = 20.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
            )
        }
        if (detail.isNotBlank()) {
            Text(
                detail,
                color = Color(0xFFBDBDC4),
                fontSize = 12.sp,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis,
            )
        }
        if (trailer.isNotBlank()) {
            Text(
                trailer,
                color = Color(0xFFFF7A82),
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
                overflow = TextOverflow.Ellipsis,
            )
        }
    }
}

@Composable
private fun LiveBadge(kind: String, startedAt: Long, now: Long, pulseEnabled: Boolean = true) {
    val transition = rememberInfiniteTransition(label = "live-dot")
    val alpha by transition.animateFloat(
        initialValue = 0.25f,
        targetValue = 1f,
        animationSpec = infiniteRepeatable(
            animation = tween(durationMillis = 700),
            repeatMode = RepeatMode.Reverse,
        ),
        label = "live-dot-alpha",
    )

    val badgeMins = ((now - startedAt).coerceAtLeast(0) / 60000).toInt()
    val badgeLabel = if (kind == "REC") "Recording" else "Live streaming"
    Row(
        modifier = Modifier
            .semantics(mergeDescendants = true) { contentDescription = "$badgeLabel, $badgeMins min elapsed" }
            .background(Color(0xCC000000), RoundedCornerShape(8.dp))
            .padding(horizontal = 10.dp, vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier
                .size(12.dp)
                .background(ObsRed.copy(alpha = if (pulseEnabled) alpha else 1f), CircleShape),
        )
        Spacer(modifier = Modifier.width(6.dp))
        Text(
            stringResource(if (kind == "REC") R.string.timer_rec_format else R.string.timer_live_format, fmtElapsed(startedAt, now)),
            color = Color.White,
            fontSize = 16.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}

@Composable
private fun isReducedMotion(): Boolean {
    val ctx = LocalContext.current
    return remember {
        Settings.Global.getFloat(ctx.contentResolver, Settings.Global.ANIMATOR_DURATION_SCALE, 1f) == 0f
    }
}

private fun fmtElapsed(startedAt: Long, now: Long): String {
    if (startedAt <= 0L) return "00:00"
    val totalSeconds = (now - startedAt) / 1000
    val hours = totalSeconds / 3600
    val minutes = (totalSeconds % 3600) / 60
    val seconds = totalSeconds % 60
    return if (hours > 0) {
        "%d:%02d:%02d".format(hours, minutes, seconds)
    } else {
        "%02d:%02d".format(minutes, seconds)
    }
}

@Composable
private fun PreviewSurface(
    onCreated: (Surface, Int, Int) -> Unit,
    onChanged: (Surface, Int, Int) -> Unit,
    onDestroyed: (Surface) -> Unit,
    previewDescription: String,
) {
    AndroidView(
        modifier = Modifier.fillMaxSize().semantics { contentDescription = previewDescription },
        factory = { context ->
            SurfaceView(context).also { view ->
                view.holder.addCallback(object : SurfaceHolder.Callback {
                    override fun surfaceCreated(holder: SurfaceHolder) {
                        val rect = holder.surfaceFrame
                        onCreated(holder.surface, rect.width(), rect.height())
                    }

                    override fun surfaceChanged(
                        holder: SurfaceHolder,
                        format: Int,
                        width: Int,
                        height: Int,
                    ) {
                        onChanged(holder.surface, width, height)
                    }

                    override fun surfaceDestroyed(holder: SurfaceHolder) =
                        onDestroyed(holder.surface)
                })
            }
        },
    )
}
