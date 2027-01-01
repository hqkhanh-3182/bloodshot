// Decode encoded GLB images on the render thread using Android BitmapFactory.
#include "texture_decode.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

static _Thread_local JNIEnv *decoder_env;
static _Thread_local jclass decoder_class;

void bs_android_texture_decoder(JNIEnv *env, jclass runtime) {
  decoder_env=runtime ? env : NULL;
  decoder_class=runtime;
}

uint32_t *bs_android_decode_image(const uint8_t *bytes, int length, unsigned *width, unsigned *height) {
  JNIEnv *env=decoder_env;
  if (!env || length<3 || length>1024*1024) return NULL;
  const uint8_t png[]={137,80,78,71,13,10,26,10};
  bool is_png=length>=(int)sizeof(png) && !memcmp(bytes,png,sizeof(png));
  bool is_jpeg=bytes[0]==255 && bytes[1]==216 && bytes[2]==255;
  if (!is_png && !is_jpeg) return NULL;
  jmethodID method=(*env)->GetStaticMethodID(env,decoder_class,"decodeTexture","([B)[I");
  jbyteArray source=NULL;
  jintArray image=NULL;
  uint32_t *pixels=NULL;
  if (!method) goto done;
  source=(*env)->NewByteArray(env,length);
  if (!source) goto done;
  (*env)->SetByteArrayRegion(env,source,0,length,(const jbyte *)bytes);
  if ((*env)->ExceptionCheck(env)) goto done;
  image=(*env)->CallStaticObjectMethod(env,decoder_class,method,source);
  if ((*env)->ExceptionCheck(env) || !image || (*env)->GetArrayLength(env,image)<2) goto done;
  jint dims[2];
  (*env)->GetIntArrayRegion(env,image,0,2,dims);
  if (dims[0]<1 || dims[1]<1 || dims[0]>2048 || dims[1]>2048) goto done;
  jsize count=dims[0]*dims[1];
  if ((*env)->GetArrayLength(env,image)!=count+2) goto done;
  pixels=malloc((size_t)count*sizeof(*pixels));
  if (!pixels) goto done;
  (*env)->GetIntArrayRegion(env,image,2,count,(jint *)pixels);
  *width=(unsigned)dims[0];
  *height=(unsigned)dims[1];
done:
  if (image) (*env)->DeleteLocalRef(env,image);
  if (source) (*env)->DeleteLocalRef(env,source);
  if ((*env)->ExceptionCheck(env)) {
    (*env)->ExceptionClear(env);
    free(pixels);
    return NULL;
  }
  return pixels;
}
