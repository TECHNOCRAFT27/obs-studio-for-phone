package com.technocraft27.obsphone

import android.Manifest
import android.content.pm.PackageManager
import android.os.Bundle
import android.os.Environment
import android.os.Handler
import android.os.HandlerThread
import android.view.Surface
import android.view.SurfaceHolder
import android.view.SurfaceView
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.text.input.PasswordVisualTransformation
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
    private var lastSurface: Surface? = null
    private var lastWidth = 0
    private var lastHeight = 0
    private var status by mutableStateOf("starting…")
    private var recording by mutableStateOf(false)
    private var streaming by mutableStateOf(false)
    // Stream key is held in memory only for this activity's lifetime; the
    // app never persists it.
    private var serverUrl by mutableStateOf("rtmp://192.168.1.10/live")
    private var streamKey by mutableStateOf("")

    private fun newRecordingFile(): File {
        val base = getExternalFilesDir(Environment.DIRECTORY_MOVIES) ?: filesDir
        val dir = File(base, "recordings").apply { mkdirs() }
        val stamp = SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date())
        return File(dir, "obs-$stamp.mp4")
    }

    private fun hasCapturePermissions(): Boolean =
        ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) ==
            PackageManager.PERMISSION_GRANTED &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.RECORD_AUDIO) ==
            PackageManager.PERMISSION_GRANTED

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

            if (ready && EngineBridge.nativeIsPreview())
                scheduleDraws()

            // Real capture replaces the test pattern on the same display.
            // start() is a no-op once running; refreshRotation() covers the
            // device having turned since the session opened.
            var denied = false
            if (ready && !EngineBridge.nativeIsPreview()) {
                val controller = cameraController
                if (controller != null && hasCapturePermissions()) {
                    controller.start()
                    controller.refreshRotation()
                } else if (controller != null) {
                    denied = true
                }
            }

            val line = EngineBridge.nativeGlInfo()
            runOnUiThread {
                status = if (denied) "camera/mic permission denied — $line" else line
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
        if (engineStarted || EngineBridge.nativeIsPreview())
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

        if (!engineStarted) {
            runOnUiThread { status = "engine start failed (see logcat)" }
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
            // Granting permissions is what turns the test pattern into the
            // real camera, so re-push the current surface to start capture.
            if (results.values.all { it }) {
                val surface = lastSurface
                if (surface != null && lastWidth > 0 && lastHeight > 0) {
                    pushSurface(surface, lastWidth, lastHeight)
                }
            }
        }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        cameraController = CameraController(this, engine) { line ->
            runOnUiThread { status = line }
        }

        if (!EngineBridge.nativeIsPreview() && !hasCapturePermissions()) {
            permissions.launch(
                arrayOf(Manifest.permission.CAMERA, Manifest.permission.RECORD_AUDIO),
            )
        }

        setContent {
            MaterialTheme {
                Box(
                    modifier = Modifier
                        .fillMaxSize()
                        .background(Color.Black),
                ) {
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
                                if (surface === attachedSurface)
                                    attachedSurface = null
                            }
                        },
                    )

                    Column(
                        modifier = Modifier
                            .align(Alignment.TopStart)
                            .padding(16.dp),
                        verticalArrangement = Arrangement.spacedBy(8.dp),
                    ) {
                        Text(
                            "obs-studio-for-phone ${EngineBridge.nativeVersion()}",
                            color = Color.White,
                        )
                        Text(
                            status,
                            color = Color.LightGray,
                            fontSize = 11.sp,
                        )
                        Button(onClick = {
                            engine.post {
                                if (EngineBridge.nativeIsPreview()) {
                                    EngineBridge.nativeRenderTestPattern(frame++)
                                } else {
                                    // Retry capture (e.g. after a camera
                                    // error) and refresh the status line.
                                    cameraController?.start(force = true)
                                }
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread { status = line }
                            }
                        }) {
                            Text(
                                if (EngineBridge.nativeIsPreview()) "Test pattern"
                                else "Restart camera",
                            )
                        }
                        // The engine (full build) starts on the first surface
                        // and renders through obs_display by itself.
                        if (!EngineBridge.nativeIsPreview()) {
                            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                Button(onClick = {
                                    engine.post {
                                        val nowRecording = if (recording) {
                                            EngineBridge.nativeStopRecording()
                                            false
                                        } else {
                                            EngineBridge.nativeStartRecording(
                                                newRecordingFile().absolutePath,
                                            )
                                        }
                                        val line = EngineBridge.nativeGlInfo()
                                        runOnUiThread {
                                            recording = nowRecording
                                            status = line
                                        }
                                    }
                                }) {
                                    Text(if (recording) "Stop recording" else "Record")
                                }
                                Button(onClick = {
                                    engine.post {
                                        val nowStreaming = if (streaming) {
                                            EngineBridge.nativeStopStreaming()
                                            false
                                        } else {
                                            EngineBridge.nativeStartStreaming(
                                                serverUrl,
                                                streamKey,
                                            )
                                        }
                                        val line = EngineBridge.nativeGlInfo()
                                        runOnUiThread {
                                            streaming = nowStreaming
                                            status = line
                                        }
                                    }
                                }) {
                                    Text(if (streaming) "Stop stream" else "Go live")
                                }
                            }
                            OutlinedTextField(
                                value = serverUrl,
                                onValueChange = { serverUrl = it },
                                label = { Text("RTMP server URL") },
                                singleLine = true,
                                modifier = Modifier.width(320.dp),
                            )
                            OutlinedTextField(
                                value = streamKey,
                                onValueChange = { streamKey = it },
                                label = { Text("Stream key") },
                                singleLine = true,
                                visualTransformation = PasswordVisualTransformation(),
                                modifier = Modifier.width(320.dp),
                            )
                        }
                    }
                }
            }
        }
    }

    override fun onPause() {
        super.onPause()
        // Backgrounded: Android blocks background camera access, and a
        // recording/stream would silently go black. Stop everything
        // cleanly (MP4 is finalised on stop); returning re-pushes the
        // surface, which restarts capture.
        engine.post {
            cameraController?.stop()
            EngineBridge.nativeStopCapture()
            EngineBridge.nativeStopRecording()
            EngineBridge.nativeStopStreaming()
            runOnUiThread {
                recording = false
                streaming = false
            }
        }
    }

    override fun onDestroy() {
        // Close the camera session before the engine (and its AImageReader)
        // goes away; both run on the engine thread, in this order.
        cameraController?.let { controller -> engine.post { controller.stop() } }
        engine.post { EngineBridge.nativeStop() }
        engineThread.quitSafely()
        super.onDestroy()
    }
}

@Composable
private fun PreviewSurface(
    onCreated: (Surface, Int, Int) -> Unit,
    onChanged: (Surface, Int, Int) -> Unit,
    onDestroyed: (Surface) -> Unit,
) {
    AndroidView(
        modifier = Modifier.fillMaxSize(),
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
