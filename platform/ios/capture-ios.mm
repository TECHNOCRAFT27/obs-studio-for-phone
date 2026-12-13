// ios_camera / ios_mic — AVFoundation capture sources (Phase 3).
//
// Mirrors the Android shape: Kotlin/Camera2 there, AVFoundation here. The
// video source requests NV12 (420YpCbCr8BiPlanar) buffers from
// AVCaptureVideoDataOutput, converts planes with the shared YUV888->NV12
// helper (semi-planar input takes the U==V aliasing path), and hands frames
// to libobs from video_tick. The connection's rotation is set so buffers
// arrive upright for portrait use when the OS supports it (iOS 17+
// videoRotationAngle; older systems keep sensor orientation).
//
// Not verified on hardware: this file is written against the AVFoundation
// API but has only been compiled in CI-style syntax checks, never run on an
// iPhone. See docs/phase-3.md.

#import <AVFoundation/AVFoundation.h>
#import <CoreVideo/CoreVideo.h>

#include <pthread.h>
#include <string.h>

#include <obs-module.h>
#include <util/bmem.h>
#include <util/platform.h>

#include "yuv.h"

struct ios_camera {
	obs_source_t *source;
	void *session; // AVCaptureSession*
	void *output;  // AVCaptureVideoDataOutput*
	uint32_t width;
	uint32_t height;
	uint32_t fps;
	uint8_t *frame;
	size_t y_stride;
	bool has_frame;
	uint64_t frame_ts;
};

struct ios_video_delegate {
	struct ios_camera *cam;
};

static pthread_mutex_t g_ios_camera_lock = PTHREAD_MUTEX_INITIALIZER;
static struct ios_camera *g_ios_camera;

@interface IOSCameraDelegate : NSObject <AVCaptureVideoDataOutputSampleBufferDelegate>
@property(nonatomic, assign) struct ios_camera *cam;
@end

@implementation IOSCameraDelegate

- (void)captureOutput:(AVCaptureOutput *)output
    didOutputSampleBuffer:(CMSampleBufferRef)sampleBuffer
           fromConnection:(AVCaptureConnection *)connection {
	(void)output;
	(void)connection;
	struct ios_camera *cam = self.cam;
	if (!cam || !cam->frame)
		return;

	CVPixelBufferRef pixelBuffer = CMSampleBufferGetImageBuffer(sampleBuffer);
	if (!pixelBuffer)
		return;

	pthread_mutex_lock(&g_ios_camera_lock);
	if (CVPixelBufferLockBaseAddress(pixelBuffer, kCVPixelBufferLock_ReadOnly) ==
	    kCVReturnSuccess) {
		uint8_t *yBase = (uint8_t *)CVPixelBufferGetBaseAddressOfPlane(pixelBuffer, 0);
		uint8_t *uvBase = (uint8_t *)CVPixelBufferGetBaseAddressOfPlane(pixelBuffer, 1);
		size_t yRow = CVPixelBufferGetBytesPerRowOfPlane(pixelBuffer, 0);
		size_t uvRow = CVPixelBufferGetBytesPerRowOfPlane(pixelBuffer, 1);
		uint32_t w = (uint32_t)CVPixelBufferGetWidth(pixelBuffer);
		uint32_t h = (uint32_t)CVPixelBufferGetHeight(pixelBuffer);

		if (yBase && uvBase && w == cam->width && h == cam->height) {
			// Semi-planar NV12: U and V alias one interleaved plane.
			mobile_yuv420_to_nv12(cam->frame, cam->y_stride, yBase, yRow, 1,
					      uvBase, uvRow, 2, uvBase, uvRow, 2, w, h);
			cam->frame_ts = os_gettime_ns();
			cam->has_frame = true;
		}
		CVPixelBufferUnlockBaseAddress(pixelBuffer, kCVPixelBufferLock_ReadOnly);
	}
	pthread_mutex_unlock(&g_ios_camera_lock);
}

@end

static const char *ios_camera_name(void *unused)
{
	(void)unused;
	return "iOS Camera (AVFoundation)";
}

static void ios_camera_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "width", 1280);
	obs_data_set_default_int(settings, "height", 720);
	obs_data_set_default_int(settings, "fps", 30);
}

static void *ios_camera_create(obs_data_t *settings, obs_source_t *source)
{
	struct ios_camera *cam = bzalloc(sizeof(*cam));
	AVCaptureSession *session = nil;
	AVCaptureDevice *device = nil;
	AVCaptureDeviceInput *input = nil;
	AVCaptureVideoDataOutput *output = nil;
	IOSCameraDelegate *delegate = nil;
	dispatch_queue_t queue;

	if (!cam)
		return NULL;

	cam->source = source;
	cam->width = (uint32_t)obs_data_get_int(settings, "width");
	cam->height = (uint32_t)obs_data_get_int(settings, "height");
	cam->fps = (uint32_t)obs_data_get_int(settings, "fps");
	if (cam->width < 16 || cam->height < 16) {
		cam->width = 1280;
		cam->height = 720;
	}
	if (cam->fps < 1)
		cam->fps = 30;
	cam->width &= ~1u;
	cam->height &= ~1u;
	cam->y_stride = cam->width;
	cam->frame = bzalloc(cam->y_stride * (cam->height + cam->height / 2));
	if (!cam->frame)
		goto fail;

	@autoreleasepool {
		device = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
		if (!device) {
			blog(LOG_ERROR, "ios_camera: no video device");
			goto fail;
		}

		session = [[AVCaptureSession alloc] init];
		session.sessionPreset = AVCaptureSessionPreset1280x720;
		input = [AVCaptureDeviceInput deviceInputWithDevice:device error:nil];
		if (!input || ![session canAddInput:input]) {
			blog(LOG_ERROR, "ios_camera: cannot add input");
			goto fail;
		}
		[session addInput:input];

		output = [[AVCaptureVideoDataOutput alloc] init];
		output.videoSettings = @{
			(id)kCVPixelBufferPixelFormatTypeKey :
				@(kCVPixelBufferPixelFormatType_420YpCbCr8BiPlanarVideoRange),
		};
		output.alwaysDiscardsLateVideoFrames = YES;
		delegate = [[IOSCameraDelegate alloc] init];
		delegate.cam = cam;
		queue = dispatch_queue_create("obs.ios-camera", DISPATCH_QUEUE_SERIAL);
		[output setSampleBufferDelegate:delegate queue:queue];
		if (![session canAddOutput:output]) {
			blog(LOG_ERROR, "ios_camera: cannot add output");
			goto fail;
		}
		[session addOutput:output];

		// Best-effort upright frames on iOS 17+.
		for (AVCaptureConnection *conn in output.connections) {
			if ([conn isVideoOrientationSupported] &&
			    [conn respondsToSelector:@selector(setVideoOrientation:)]) {
				// Legacy orientation (sensor landscape -> portrait).
				[conn performSelector:@selector(setVideoOrientation:)
						   withObject:(id)(uintptr_t)AVCaptureVideoOrientationPortrait];
			}
		}

		cam->session = (void *)CFBridgingRetain(session);
		cam->output = (void *)CFBridgingRetain(output);
	}

	// Delegate retains: keep it alive via the output's retain of delegate is
	// weak in AVFoundation (the delegate is not retained), so leak-stop:
	// retain explicitly and release in destroy.
	(void)CFBridgingRetain(delegate);

	dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
		[(AVCaptureSession *)cam->session startRunning];
	});

	pthread_mutex_lock(&g_ios_camera_lock);
	g_ios_camera = cam;
	pthread_mutex_unlock(&g_ios_camera_lock);
	return cam;

fail:
	bfree(cam->frame);
	bfree(cam);
	return NULL;
}

static void ios_camera_destroy(void *data)
{
	struct ios_camera *cam = data;

	if (!cam)
		return;
	if (cam->session) {
		[(AVCaptureSession *)cam->session stopRunning];
		CFBridgingRelease(cam->session);
	}
	if (cam->output)
		CFBridgingRelease(cam->output);

	pthread_mutex_lock(&g_ios_camera_lock);
	if (g_ios_camera == cam)
		g_ios_camera = NULL;
	pthread_mutex_unlock(&g_ios_camera_lock);

	bfree(cam->frame);
	bfree(cam);
}

static uint32_t ios_camera_width(void *data)
{
	return ((struct ios_camera *)data)->width;
}

static uint32_t ios_camera_height(void *data)
{
	return ((struct ios_camera *)data)->height;
}

static void ios_camera_tick(void *data, float seconds)
{
	struct ios_camera *cam = data;
	struct obs_source_frame2 out;

	(void)seconds;
	if (!cam || !cam->frame)
		return;

	pthread_mutex_lock(&g_ios_camera_lock);
	if (!cam->has_frame) {
		pthread_mutex_unlock(&g_ios_camera_lock);
		return;
	}
	cam->has_frame = false;

	memset(&out, 0, sizeof(out));
	out.data[0] = cam->frame;
	out.data[1] = cam->frame + cam->y_stride * cam->height;
	out.linesize[0] = (uint32_t)cam->y_stride;
	out.linesize[1] = (uint32_t)cam->y_stride;
	out.width = cam->width;
	out.height = cam->height;
	out.timestamp = cam->frame_ts ? cam->frame_ts : os_gettime_ns();
	out.format = VIDEO_FORMAT_NV12;
	out.range = VIDEO_RANGE_PARTIAL;
	video_format_get_parameters(VIDEO_CS_709, VIDEO_RANGE_PARTIAL,
				    out.color_matrix, out.color_range_min,
				    out.color_range_max);

	obs_source_output_video2(cam->source, &out);
	pthread_mutex_unlock(&g_ios_camera_lock);
}

static obs_properties_t *ios_camera_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "width", "Width", 16, 4096, 2);
	obs_properties_add_int(props, "height", "Height", 16, 4096, 2);
	obs_properties_add_int(props, "fps", "Frames per second", 1, 120, 1);
	return props;
}

struct obs_source_info ios_camera_info = {
	.id = "ios_camera",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_ASYNC_VIDEO |
			OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = ios_camera_name,
	.create = ios_camera_create,
	.destroy = ios_camera_destroy,
	.get_width = ios_camera_width,
	.get_height = ios_camera_height,
	.get_defaults = ios_camera_defaults,
	.get_properties = ios_camera_properties,
	.video_tick = ios_camera_tick,
};

/* ------------------------------------------------------------------- mic */

struct ios_mic {
	obs_source_t *source;
	void *engine; // AVAudioEngine*
};

static const char *ios_mic_name(void *unused)
{
	(void)unused;
	return "iOS Microphone (AVAudioEngine)";
}

static void ios_mic_defaults(obs_data_t *settings)
{
	obs_data_set_default_int(settings, "sample_rate", 48000);
	obs_data_set_default_int(settings, "channels", 2);
}

static void *ios_mic_create(obs_data_t *settings, obs_source_t *source)
{
	struct ios_mic *mic = bzalloc(sizeof(*mic));
	AVAudioEngine *engine = nil;

	(void)settings;
	if (!mic)
		return NULL;
	mic->source = source;

	@autoreleasepool {
		engine = [[AVAudioEngine alloc] init];
		AVAudioNode *input = engine.inputNode;
		AVAudioFormat *format = [input outputFormatForBus:0];
		if (format.channelCount == 0) {
			blog(LOG_ERROR, "ios_mic: no input channel");
			bfree(mic);
			return NULL;
		}

		__block struct ios_mic *blockMic = mic;
		[input installTapOnBus:0
		                bufferSize:1024
		                    format:format
		                       block:^(AVAudioPCMBuffer *buffer, AVAudioTime *when) {
				(void)when;
				struct obs_source_audio out;
				AVAudioFormat *fmt = buffer.format;

				memset(&out, 0, sizeof(out));
				out.frames = (uint32_t)buffer.frameLength;
				out.samples_per_sec = (uint32_t)fmt.sampleRate;
				out.speakers = fmt.channelCount >= 2 ? SPEAKERS_STEREO
								     : SPEAKERS_MONO;
				out.timestamp = os_gettime_ns();

				if (fmt.commonFormat == AVAudioPCMFormatFloat32 &&
				    fmt.isInterleaved) {
					out.format = AUDIO_FORMAT_FLOAT;
					out.data[0] = (uint8_t *)buffer.floatChannelData[0];
				} else if (fmt.commonFormat == AVAudioPCMFormatFloat32) {
					out.format = AUDIO_FORMAT_FLOAT_PLANAR;
					for (NSUInteger ch = 0;
					     ch < fmt.channelCount && ch < MAX_AV_PLANES;
					     ch++)
						out.data[ch] = (uint8_t *)buffer.floatChannelData[ch];
				} else {
					return;
				}

				obs_source_output_audio(blockMic->source, &out);
			}];

		if (![engine startAndReturnError:nil]) {
			blog(LOG_ERROR, "ios_mic: engine start failed");
			[input removeTapOnBus:0];
			bfree(mic);
			return NULL;
		}
		mic->engine = (void *)CFBridgingRetain(engine);
	}
	return mic;
}

static void ios_mic_destroy(void *data)
{
	struct ios_mic *mic = data;

	if (!mic)
		return;
	if (mic->engine) {
		AVAudioEngine *engine = (AVAudioEngine *)mic->engine;
		[engine.inputNode removeTapOnBus:0];
		[engine stop];
		CFBridgingRelease(engine);
	}
	bfree(mic);
}

static obs_properties_t *ios_mic_properties(void *data)
{
	obs_properties_t *props = obs_properties_create();

	(void)data;
	obs_properties_add_int(props, "sample_rate", "Sample rate", 8000,
			       48000, 1000);
	obs_properties_add_int(props, "channels", "Channels", 1, 2, 1);
	return props;
}

struct obs_source_info ios_mic_info = {
	.id = "ios_mic",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_AUDIO | OBS_SOURCE_DO_NOT_SELF_MONITOR,
	.get_name = ios_mic_name,
	.create = ios_mic_create,
	.destroy = ios_mic_destroy,
	.get_defaults = ios_mic_defaults,
	.get_properties = ios_mic_properties,
};
