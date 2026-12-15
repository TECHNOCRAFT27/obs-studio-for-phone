package com.technocraft27.obsphone

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.graphics.ImageFormat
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
    private var opening = false
    // Bumped on every start/stop: async Camera2 callbacks from an older
    // attempt bail out instead of resurrecting a stopped camera.
    private var generation = 0
    private var sensorOrientation = -1
    private var lastRotationCw = -1

    /** Reports failure and drops the native source back to the test pattern. */
    private fun failStop(message: String) {
        generation++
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
        opening = false
        onStatus(message)
        EngineBridge.nativeStopCapture()
    }

    fun start(force: Boolean = false) {
        if ((started || opening) && !force) return
        if (started || opening) stop()
        val gen = ++generation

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
                failStop("camera surface unavailable")
                return
            }
        surface = target
        opening = true

        try {
            manager.openCamera(cameraId, object : CameraDevice.StateCallback() {
                override fun onOpened(device: CameraDevice) {
                    if (gen != generation) {
                        device.close()
                        return
                    }
                    cameraDevice = device
                    createSession(device, target, gen)
                }

                override fun onDisconnected(device: CameraDevice) {
                    device.close()
                    if (gen == generation && cameraDevice === device) {
                        cameraDevice = null
                        failStop("camera disconnected")
                    }
                }

                override fun onError(device: CameraDevice, error: Int) {
                    device.close()
                    if (gen != generation) return
                    if (cameraDevice === device) cameraDevice = null
                    failStop("camera error $error")
                }
            }, engine)
        } catch (e: Exception) {
            failStop("camera open failed: ${e.message}")
            return
        }
        onStatus(
            "camera ${size.width}x${size.height}@$FPS " +
                "sensor=$sensorOrientation rot=$rotationCw (opening…)",
        )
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
        generation++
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
        opening = false
        EngineBridge.nativeStopCapture()
    }

    private fun createSession(device: CameraDevice, target: Surface, gen: Int) {
        try {
            @Suppress("DEPRECATION")
            device.createCaptureSession(
                listOf(target),
                object : CameraCaptureSession.StateCallback() {
                    override fun onConfigured(captureSession: CameraCaptureSession) {
                        if (gen != generation) {
                            captureSession.close()
                            return
                        }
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
                            started = true
                            opening = false
                            // Session is really delivering frames: only now
                            // may the UI show the camera as live.
                            onStatus("camera live")
                        } catch (e: Exception) {
                            failStop("camera request failed: ${e.message}")
                        }
                    }

                    override fun onConfigureFailed(captureSession: CameraCaptureSession) {
                        if (gen != generation) return
                        failStop("camera session failed")
                    }
                },
                engine,
            )
        } catch (e: Exception) {
            if (gen == generation) {
                failStop("camera session failed: ${e.message}")
            }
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

    /**
     * 1280x720 if offered, otherwise the closest smaller/equal size.
     * Sizes come from the YUV_420_888 list — the format the AImageReader
     * actually consumes; Surface-class sizes are not guaranteed to be
     * YUV-configurable and caused session configure failures.
     */
    private fun pickSize(characteristics: CameraCharacteristics): Size? {
        val map = characteristics.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP)
            ?: return null
        val yuvSizes = map.getOutputSizes(ImageFormat.YUV_420_888)
            ?.filter { it.width % 2 == 0 && it.height % 2 == 0 && it.width <= MAX_WIDTH }
        @Suppress("UNCHECKED_CAST")
        val sizes = if (!yuvSizes.isNullOrEmpty()) {
            yuvSizes
        } else {
            (map.getOutputSizes(Surface::class.java) ?: return null)
                .filter { it.width % 2 == 0 && it.height % 2 == 0 && it.width <= MAX_WIDTH }
        }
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
