#pragma once
#include <jni.h>
#include <stdint.h>

void bs_android_texture_decoder(JNIEnv *env, jclass runtime);
uint32_t *bs_android_decode_image(const uint8_t *bytes, int length, unsigned *width, unsigned *height);
