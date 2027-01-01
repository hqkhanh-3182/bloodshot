// Render the editor GLB with the Bloodshot CPU tracer and deliver sRGB pixels.
#include <android/log.h>
#include <jni.h>

#include "../linux/trace/maps.h"
#include "bloodshot_geometry.h"

enum { MaxVertices = 4096, MaxDraws = 64, MaxSide = 512, CameraArgs = 5 };
typedef struct {
  float vertices[MaxVertices * 8];
  uint32_t indices[MaxVertices * 3];
  uint32_t spans[MaxDraws * 4];
  float packet[CameraWords + MaxDraws * DrawWords];
} Preview;

static void release_preview(Scene *scene) {
  Bank *bank = &scene->bank;
  for (uint32_t i = 0; i < bank->ns / 4; ++i)
    pt_free_tree(&bank->meshes[i].tree);
  free(bank->meshes);
  free(bank->vertices);
  free(bank->spans);
  free(bank->indices);
  pt_drop_maps(scene->maps);
  free(scene->packet);
}

static uint32_t srgb8(float linear) {
  const float value = sat(linear);
  const float encoded = value <= 0.0031308f ? 12.92f * value : 1.055f * powf(value, 1.f / 2.4f) - 0.055f;
  return (uint32_t)lroundf(255.f * sat(encoded));
}

JNIEXPORT jintArray JNICALL
Java_com_buider3d_BloodshotRuntime_render(JNIEnv *env, jobject receiver, jbyteArray glb,
                                         jfloatArray camera, jint width, jint height) {
  (void)receiver;
  if (!glb || !camera || width < 1 || height < 1 || width > MaxSide || height > MaxSide ||
      (*env)->GetArrayLength(env, camera) != CameraArgs)
    return NULL;

  const jsize length = (*env)->GetArrayLength(env, glb);
  if (length < 12 || length > 512 * 1024) return NULL;
  float args[CameraArgs];
  (*env)->GetFloatArrayRegion(env, camera, 0, CameraArgs, args);
  for (size_t i = 0; i < CameraArgs; ++i)
    if (!isfinite(args[i])) return NULL;
  if (args[3] <= 0.f || args[3] >= 170.f || args[4] < 1.f || args[4] > 8.f) return NULL;

  Preview *preview = malloc(sizeof(*preview));
  jbyte *bytes = (*env)->GetByteArrayElements(env, glb, NULL);
  uint32_t used[4] = {0};
  bool ok = false;
  if (bytes && preview && blood_thread_enter() == 0) {
    ok = bs_android_scene((const uint8_t *)bytes, (size_t)length, args, CameraArgs,
                         preview->vertices, MaxVertices * 8, preview->indices, MaxVertices * 3,
                         preview->spans, MaxDraws * 4, preview->packet, CameraWords + MaxDraws * DrawWords,
                         used, 4) == 0 && blood_last_trap_code() == 0;
    blood_thread_leave();
  }
  if (bytes) (*env)->ReleaseByteArrayElements(env, glb, bytes, JNI_ABORT);
  if (!ok) { free(preview); return NULL; }

  Scene scene = {0};
  Input input = {preview->vertices, preview->indices, preview->spans, NULL, preview->packet,
                 used[0], used[1], used[2], 0, used[3]};
  const char *error = pt_prepare(&scene, input, NULL, 0);
  free(preview);

  const size_t count = (size_t)width * height;
  float *linear = malloc(count * 4 * sizeof(float));
  float *backdrop = malloc(count * 4 * sizeof(float));
  jint *pixels = malloc(count * sizeof(jint));
  if (!linear || !backdrop || !pixels) error = "Viewport allocation failed";
  if (!error) {
    for (size_t i = 0; i < count; ++i) {
      backdrop[4*i] = 0.008f;
      backdrop[4*i+1] = 0.012f;
      backdrop[4*i+2] = 0.023f;
      backdrop[4*i+3] = 1.f;
    }
    error = pt_render(&scene, width, height, backdrop, linear);
  }

  jintArray image = NULL;
  if (!error) {
    for (size_t i = 0; i < count; ++i) {
      const float *rgb = linear + 4*i;
      pixels[i] = (jint)(0xff000000u | srgb8(rgb[0]) << 16 | srgb8(rgb[1]) << 8 | srgb8(rgb[2]));
    }
    image = (*env)->NewIntArray(env, (jsize)count);
    if (image) (*env)->SetIntArrayRegion(env, image, 0, (jsize)count, pixels);
  } else {
    __android_log_print(ANDROID_LOG_ERROR, "Bloodshot", "%s", error);
  }
  free(pixels);
  free(backdrop);
  free(linear);
  release_preview(&scene);
  return image;
}
