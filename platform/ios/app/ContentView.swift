import SwiftUI
import UIKit

/// SwiftUI shell for the iOS build (Phase 3). Mirrors the Android screen:
/// preview, status line, camera/mic, record and RTMP controls. The preview
/// layer is a CAEAGLLayer placeholder until the graphics backend spike
/// (EAGL shim vs Metal, docs/phase-3.md) lands; all engine calls go through
/// the C bridge in OBSPhoneBridge.h on the main thread.

private struct PreviewView: UIViewRepresentable {
    func makeUIView(context: Context) -> UIView {
        let view = UIView(frame: .zero)
        view.backgroundColor = .black
        return view
    }

    func updateUIView(_ uiView: UIView, context: Context) {}
}

struct ContentView: View {
    @State private var status = "starting…"
    @State private var recording = false
    @State private var streaming = false
    @State private var cameraOn = false
    @State private var serverURL = "rtmp://192.168.1.10/live"
    @State private var streamKey = ""

    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            ZStack(alignment: .topLeading) {
                PreviewView()
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                Text(status)
                    .font(.footnote)
                    .foregroundStyle(.secondary)
                    .padding(12)
            }

            HStack(spacing: 8) {
                Button(cameraOn ? "Stop camera" : "Start camera") {
                    if cameraOn {
                        mobile_ios_stop_capture()
                        cameraOn = false
                    } else {
                        cameraOn = mobile_ios_start_camera(1280, 720, 30) &&
                            mobile_ios_start_mic()
                    }
                    status = String(cString: mobile_ios_status_line())
                }
                Button(recording ? "Stop recording" : "Record") {
                    recording = recording
                        ? (mobile_ios_stop_recording(), false).1
                        : mobile_ios_start_recording(recordingPath())
                    status = String(cString: mobile_ios_status_line())
                }
                Button(streaming ? "Stop stream" : "Go live") {
                    streaming = streaming
                        ? (mobile_ios_stop_streaming(), false).1
                        : mobile_ios_start_streaming(serverURL, streamKey)
                    status = String(cString: mobile_ios_status_line())
                }
            }

            TextField("RTMP server URL", text: $serverURL)
                .textFieldStyle(.roundedBorder)
                .autocapitalization(.none)
            SecureField("Stream key", text: $streamKey)
                .textFieldStyle(.roundedBorder)
        }
        .padding()
        .onAppear {
            startEngineIfNeeded()
            status = String(cString: mobile_ios_status_line())
        }
        .onDisappear {
            // Backgrounding stops capture/record/stream like Android:
            // AVFoundation capture is foreground-only in v1.
            mobile_ios_stop_capture()
            mobile_ios_stop_recording()
            mobile_ios_stop_streaming()
            recording = false
            streaming = false
            cameraOn = false
        }
    }

    private func startEngineIfNeeded() {
        let fm = FileManager.default
        guard let docs = fm.urls(for: .documentDirectory, in: .userDomainMask).first else {
            return
        }
        let dataDir = docs.appendingPathComponent("libobs-data")
        let configDir = docs.appendingPathComponent("obs-config")
        try? fm.createDirectory(at: configDir, withIntermediateDirectories: true)
        // Effect files are copied from the bundle by the app target's
        // resources phase (see docs/phase-3.md).
        _ = mobile_ios_startup(
            dataDir.path,
            configDir.path,
            720,
            1280,
            30
        )
    }

    private func recordingPath() -> String {
        let fm = FileManager.default
        let docs = fm.urls(for: .documentDirectory, in: .userDomainMask)[0]
        let dir = docs.appendingPathComponent("recordings")
        try? fm.createDirectory(at: dir, withIntermediateDirectories: true)
        let stamp = ISO8601DateFormatter().string(from: Date())
            .replacingOccurrences(of: ":", with: "-")
        return dir.appendingPathComponent("obs-\(stamp).mp4").path
    }
}

#Preview {
    ContentView()
}
