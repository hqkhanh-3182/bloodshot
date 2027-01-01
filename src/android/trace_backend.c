// Android uses the shared CPU integrator without the desktop GPU dispatcher.
#include "../linux/trace/transport.h"

const char *pt_gpu(Scene *scene, Exposure *exposure, bool *active) {
  (void)scene;
  (void)exposure;
  *active = false;
  return NULL;
}
