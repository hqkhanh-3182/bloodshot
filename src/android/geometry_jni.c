#include <jni.h>

#include "bloodshot_geometry.h"

JNIEXPORT jint JNICALL
Java_com_buider3d_BloodshotRuntime_triangleCount(JNIEnv *env, jobject receiver, jbyteArray glb)
{
    (void)receiver;
    if (glb == NULL) {
        return -1;
    }
    const jsize length = (*env)->GetArrayLength(env, glb);
    if (length < 12) {
        return -1;
    }
    jbyte *bytes = (*env)->GetByteArrayElements(env, glb, NULL);
    if (bytes == NULL) {
        return -1;
    }

    jint count = -1;
    if (blood_thread_enter() == 0) {
        count = bs_android_triangle_count((const uint8_t *)bytes, (size_t)length);
        if (blood_last_trap_code() != 0) {
            count = -1;
        }
        blood_thread_leave();
    }
    (*env)->ReleaseByteArrayElements(env, glb, bytes, JNI_ABORT);
    return count;
}
