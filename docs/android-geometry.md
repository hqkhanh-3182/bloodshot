# Android runtime

The Android runtime builds Bloodshot 0.1.1's GLB loader and Linux CPU path tracer as Android shared libraries. The editor converts its current mesh to GLB in memory. Bloodshot loads the scene, packs the camera and draw records, then traces a frame on a worker thread. The JNI adapter converts the linear RGB result to sRGB pixels. Android draws those pixels and overlays editing controls.

## Build

Install the pinned Blood toolchain and workspace packages described in [setup.md](setup.md). Set `BLOOD_BIN` to the pinned compiler if it is outside PATH. With Android NDK r29:

```sh
ANDROID_NDK_HOME=/path/to/ndk/29.0.14206865 \
  ./scripts/build-android-geometry /path/to/app/src/main/jniLibs/arm64-v8a
```

The script outputs `libbloodshot_geometry.so` and `libbloodshot_android.so`. The target is ARM64, Android API 28 or later. Android Studio packages these libraries from the app's `jniLibs` directory.

## Viewport scope

The preview uses the CPU backend for the editor's small, untextured meshes and PBR material colors. The editor submits lower resolution and fewer samples during gestures, and a higher quality request when the gesture ends. The worker renders the latest requested camera and mesh after its current frame finishes. The adapter rejects encoded textures and caps input and frame sizes. GPU rendering and the desktop film, video and audio hosts are outside this port.
