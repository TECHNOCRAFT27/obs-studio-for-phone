package com.technocraft27.obsphone

import android.Manifest
import android.content.pm.PackageManager
import android.os.Bundle
import android.os.Handler
import android.os.HandlerThread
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

class MainActivity : ComponentActivity() {
    private val engineThread = HandlerThread("obs-engine").apply { start() }
    private val engine = Handler(engineThread.looper)
    private var frame = 0
    private var status by mutableStateOf("starting…")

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
                            engine.post {
                                val attached =
                                    EngineBridge.nativeAttachSurface(surface, width, height)
                                if (attached) {
                                    EngineBridge.nativeRenderTestPattern(frame++)
                                }
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread {
                                    status = if (attached) line else "surface attach failed"
                                }
                            }
                        },
                        onChanged = { surface, width, height ->
                            engine.post {
                                val ok = EngineBridge.nativeResizeSurface(width, height) ||
                                    EngineBridge.nativeAttachSurface(surface, width, height)
                                if (ok) {
                                    // The surface comes back empty after a rotation,
                                    // so draw a frame immediately instead of waiting
                                    // for the next tap.
                                    EngineBridge.nativeRenderTestPattern(frame++)
                                }
                                val line = EngineBridge.nativeGlInfo()
                                runOnUiThread { status = line }
                            }
                        },
                        onDestroyed = {
                            engine.post { EngineBridge.nativeDetachSurface() }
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
                            Text("Test pattern")
                        }
                        // nativeStart() is wired for Phase 2, when libobs-gles exists;
                        // until then the engine cannot start on a GLES-only device.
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
    onCreated: (android.view.Surface, Int, Int) -> Unit,
    onChanged: (android.view.Surface, Int, Int) -> Unit,
    onDestroyed: () -> Unit,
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

                    override fun surfaceDestroyed(holder: SurfaceHolder) = onDestroyed()
                })
            }
        },
    )
}
