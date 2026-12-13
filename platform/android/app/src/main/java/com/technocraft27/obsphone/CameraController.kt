package com.technocraft27.obsphone

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.hardware.camera2.CameraCaptureSession
import android.hardware.camera2.CameraCharacteristics
import android.hardware.camera2.CameraDevice
import android.hardware.camera2.CameraManager
import android.hardware.camera2.CaptureRequest
import android.os.Build
import android.os.Handler
import android.util.Size
import android.view.Surface
import androidx.core.content.ContextCompat

/**
 * Camera2 session feeding the native `android_camera` source.
 *
 * Kotlin owns device/session management; native owns the AImageReader behind
 * the surface handed out by [EngineBridge.nativeCameraSurface]. Every method
 * here must run on the engine thread (the activity posts calls there), which
 * is also the handler Camera2 callbacks are delivered on, so no extra
 * locking is needed.
 *
 * Frames arrive in sensor orientation. The clockwise turn that makes them
 * upright for the current display rotation (sensor orientation minus display
 * rotation) is computed here and applied by the native source to every NV12
 * frame, so rotation only costs a settings update, not a session restart.
 */
class CameraController(
    private val context: Context,
    private val engine: Handler,
    private val onStatus: (String) -> Unit,
) {
    private var cameraDevice: CameraDevice? = null
    private var session: CameraCaptureSession? = null
    private var surface: Surface? = null
    private var started = false
    private var sensorOrientation = -1
    private var lastRotationCw = -1

    fun start(force: Boolean = false) {
        if (started && !force) return
        if (started) stop()

        if (ContextCompat.checkSelfPermission(context, Manifest.permission.CAMERA) !=
            PackageManager.PERMISSION_GRANTED
        ) {
            onStatus("camera permission denied")
            return
        }

        val manager = context.getSystemService(CameraManager::class.java) ?: run {
            onStatus("no camera manager")
            return
        }
        val cameraId = pickCamera(manager) ?: run {
            onStatus("no camera found")
            return
        }
        val characteristics = manager.getCameraCharacteristics(cameraId)
        sensorOrientation =
            characteristics.get(CameraCharacteristics.SENSOR_ORIENTATION) ?: 0
        val size = pickSize(characteristics) ?: run {
            onStatus("camera has no preview size")
            return
        }

        val rotationCw = uprightRotationCw()
        lastRotationCw = rotationCw
        if (!EngineBridge.nativeStartCapture(size.width, size.height, FPS, rotationCw)) {
            onStatus("camera source start failed (see logcat)")
            return
        }

        val target =
            EngineBridge.nativeCameraSurface() ?: run {
                onStatus("camera surface unavailable")
                return
            }
        surface = target

        try {
            manager.openCamera(cameraId, object : CameraDevice.StateCallback() {
                override fun onOpened(device: CameraDevice) {
                    cameraDevice = device
                    createSession(device, target)
                }

                override fun onDisconnected(device: CameraDevice) {
                    device.close()
                    if (cameraDevice === device) cameraDevice = null
                }

                override fun onError(device: CameraDevice, error: Int) {
                    device.close()
                    if (cameraDevice === device) cameraDevice = null
                    started = false
                    onStatus("camera error $error")
                }
            }, engine)
        } catch (e: Exception) {
            onStatus("camera open failed: ${e.message}")
            return
        }
        started = true
        onStatus("camera ${size.width}x${size.height}@$FPS")
    }

    /** Device rotated: tell the native source the new upright turn. */
    fun refreshRotation() {
        if (!started || sensorOrientation < 0) return
        val rotationCw = uprightRotationCw()
        if (rotationCw != lastRotationCw) {
            lastRotationCw = rotationCw
            EngineBridge.nativeSetCameraRotation(rotationCw)
        }
    }

    fun stop() {
        try {
            session?.close()
        } catch (_: Exception) {
        }
        session = null
        try {
            cameraDevice?.close()
        } catch (_: Exception) {
        }
        cameraDevice = null
        surface?.release()
        surface = null
        started = false
    }

    private fun createSession(device: CameraDevice, target: Surface) {
        try {
            @Suppress("DEPRECATION")
            device.createCaptureSession(
                listOf(target),
                object : CameraCaptureSession.StateCallback() {
                    override fun onConfigured(captureSession: CameraCaptureSession) {
                        session = captureSession
                        try {
                            val request =
                                device.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW)
                            request.addTarget(target)
                            request.set(
                                CaptureRequest.CONTROL_MODE,
                                CaptureRequest.CONTROL_MODE_AUTO,
                            )
                            captureSession.setRepeatingRequest(
                                request.build(),
                                null,
                                engine,
                            )
                        } catch (e: Exception) {
                            onStatus("camera request failed: ${e.message}")
                        }
                    }

                    override fun onConfigureFailed(captureSession: CameraCaptureSession) {
                        started = false
                        onStatus("camera session failed")
                    }
                },
                engine,
            )
        } catch (e: Exception) {
            started = false
            onStatus("camera session failed: ${e.message}")
        }
    }

    private fun pickCamera(manager: CameraManager): String? {
        var fallback: String? = null
        for (id in manager.cameraIdList) {
            if (fallback == null) fallback = id
            val facing = manager.getCameraCharacteristics(id)
                .get(CameraCharacteristics.LENS_FACING)
            if (facing == CameraCharacteristics.LENS_FACING_BACK) return id
        }
        return fallback
    }

    /** 1280x720 if offered, otherwise the closest smaller/equal size. */
    private fun pickSize(characteristics: CameraCharacteristics): Size? {
        val map = characteristics.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP)
            ?: return null
        @Suppress("UNCHECKED_CAST")
        val sizes = (map.getOutputSizes(Surface::class.java) ?: return null)
            .filter { it.width % 2 == 0 && it.height % 2 == 0 && it.width <= MAX_WIDTH }
        if (sizes.isEmpty()) return null

        val targetArea = 1280 * 720
        return sizes.minWithOrNull(
            compareBy<Size> { kotlin.math.abs(it.width * it.height - targetArea) }
                .thenBy { it.width },
        )
    }

    private fun uprightRotationCw(): Int {
        val displayDegrees = displayRotationDegrees()
        return ((sensorOrientation - displayDegrees) % 360 + 360) % 360
    }

    private fun displayRotationDegrees(): Int {
        @Suppress("DEPRECATION")
        val rotation =
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                context.display?.rotation ?: Surface.ROTATION_0
            } else {
                val wm = context.getSystemService(android.view.WindowManager::class.java)
                wm?.defaultDisplay?.rotation ?: Surface.ROTATION_0
            }
        return when (rotation) {
            Surface.ROTATION_0 -> 0
            Surface.ROTATION_90 -> 90
            Surface.ROTATION_180 -> 180
            else -> 270
        }
    }

    private companion object {
        const val FPS = 30
        const val MAX_WIDTH = 1920
    }
}
