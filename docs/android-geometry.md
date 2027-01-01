# Android runtime

The Android runtime builds Bloodshot 0.1.1's GLB loader and shared path tracer as Android libraries. The editor packs its mesh and face textures into GLB in memory. Bloodshot loads the scene and traces it on a worker thread. Android displays the sRGB frame and draws editing overlays.

The viewport selects the existing Bloodshot WGSL backend through wgpu-native and Vulkan when a hardware adapter is available and accepts the scene. It falls back to the existing CPU tracer for software-only or unavailable adapters and GPU dispatch errors. The editor title identifies the backend that produced the displayed frame.

The app supports opaque base-color images with per-face UVs and color tint. It imports images through the Android file picker, scales them to at most 128 pixels per side, and embeds them as PNG in GLB. The runtime decodes embedded PNG and JPEG using Android BitmapFactory before the existing Bloodshot mip and atlas stages. The viewport caps input and frame sizes for small editable meshes.

## Build

Install the pinned Blood toolchain and workspace packages described in [setup.md](setup.md). Set `BLOOD_BIN` to the pinned compiler if it is outside PATH. With Android NDK r29:

```sh
ANDROID_NDK_HOME=/path/to/ndk/29.0.14206865 \
  ./scripts/build-android-geometry /path/to/app/src/main/jniLibs/arm64-v8a
```

The script verifies the pinned [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native/releases/tag/v29.0.1.1) archive and copies `libbloodshot_geometry.so`, `libbloodshot_android.so`, and `libwgpu_native.so`. The ABI is ARM64 and the minimum version is Android API 28. Android Studio packages these libraries from the app's `jniLibs` directory.

For shader testing on a software-Vulkan emulator, rebuild with `BLOODSHOT_TEST_SOFTWARE_VULKAN=1`. This enables the software Vulkan adapter for diagnostics and labels it separately. Leave the flag unset for the normal CPU fallback policy. Software Vulkan checks verify dispatch and image output, but do not measure hardware acceleration.

The editing viewport uses deterministic primary rays and fixed studio lighting on both backends. It renders at up to 1080 pixels on the long side during gestures and at rest. While dragging, it samples each pixel at its center. After release, it uses a fixed four-position pattern for edge antialiasing.
