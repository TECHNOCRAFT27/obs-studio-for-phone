package com.technocraft27.obsphone

import android.Manifest
import android.content.pm.PackageManager
import android.os.Bundle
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
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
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
import androidx.compose.ui.viewinterop.AndroidView
import androidx.core.content.ContextCompat
import java.io.File

class MainActivity : ComponentActivity() {
    private val engineThread = HandlerThread("obs-engine").apply { start() }
    private val engine = Handler(engineThread.looper)
    private var frame = 0
    private var attachedSurface: Surface? = null
    private var engineStarted = false
    private var status by mutableStateOf("starting…")

    /**
     * One path for every surface event. A resize keeps the existing EGL surface;
     * a different Surface needs a fresh attach, and a failed attach is retried
     * here instead of staying dead for the life of the activity.
     */
    private fun pushSurface(surface: Surface, width: Int, height: Int) {
        engine.post {
            val sameWindow = surface === attachedSurface
            attachedSurface = surface

            ensureEngine(width, height)

            val ready = (sameWindow &&
                EngineBridge.nativeResizeSurface(width, height)) ||
                EngineBridge.nativeAttachSurface(surface, width, height)

            if (ready && EngineBridge.nativeIsPreview())
                scheduleDraws()

            val line = EngineBridge.nativeGlInfo()
            runOnUiThread { status = line }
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
        registerForActivityResult(ActivityResultContracts.RequestMultiplePermissions()) { }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        if (!EngineBridge.nativeIsPreview() &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) !=
            PackageManager.PERMISSION_GRANTED
        ) {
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
                                EngineBridge.nativeRenderTestPattern(frame++)
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread { status = line }
                            }
                        }) {
                            Text(
                                if (EngineBridge.nativeIsPreview()) "Test pattern"
                                else "Refresh status",
                            )
                        }
                        // The engine (full build) starts on the first surface
                        // and renders through obs_display by itself; the button
                        // above only refreshes the status line there.
                    }
                }
            }
        }
    }

    override fun onDestroy() {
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
