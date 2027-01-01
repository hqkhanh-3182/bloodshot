# Android geometry runtime

This port builds the Bloodshot 0.1.1 GLB scene loader as an Android shared library. The JNI adapter accepts a GLB byte array and returns the number of placed triangles, or -1 for invalid input or a runtime trap. The Kotlin editor uses the result to check its own GLB output before opening the document picker.

## Build

Install the Blood toolchain and workspace packages using the pinned setup in [setup.md](setup.md). Set `BLOOD_BIN` to the pinned compiler if it is outside PATH. With Android NDK r29:

```sh
ANDROID_NDK_HOME=/path/to/ndk/29.0.14206865 \
  ./scripts/build-android-geometry /path/to/app/src/main/jniLibs/arm64-v8a
```

The output includes the Blood geometry library and its JNI adapter. The target is ARM64, Android API 28 or later.

The Android editor uses its own Canvas viewport. Porting Bloodshot rendering requires a separate Android graphics host and adapting the scene submission and render backends to it.
