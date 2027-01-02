// platform (tests): for the emulator alone. Its Android 11 hands the computer's Vulkan version on (1.3), but its driver knows
// only what was there up to 1.1: what is asked of 1.2 and 1.3 stays empty. So wgpu hides the card (version 0.0 of the conformance test), or finds that
// no buffer may have a byte. Here such a card says 1.1, as it is: linked with --wrap=dlsym, so that packages/gpu/native knows nothing of it. A phone needs none of it.
#include <android/log.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vulkan/vulkan.h>

static PFN_vkGetInstanceProcAddr real;
static PFN_vkGetPhysicalDeviceProperties properties;
static PFN_vkGetPhysicalDeviceProperties2 properties2;

static void honest(VkPhysicalDeviceProperties *p) {
  if (p->apiVersion >= VK_API_VERSION_1_2) p->apiVersion = VK_API_VERSION_1_1;
}
static VKAPI_ATTR void VKAPI_CALL of_card(VkPhysicalDevice d, VkPhysicalDeviceProperties *p) {
  properties(d, p);
  honest(p);
}
static VKAPI_ATTR void VKAPI_CALL of_card2(VkPhysicalDevice d, VkPhysicalDeviceProperties2 *p) {
  properties2(d, p);
  honest(&p->properties);
}
static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL find(VkInstance i, const char *name) {
  PFN_vkVoidFunction f = real(i, name);
  if (!f) return f;
  if (!strcmp(name, "vkGetPhysicalDeviceProperties")) {
    properties = (PFN_vkGetPhysicalDeviceProperties)f;
    return (PFN_vkVoidFunction)of_card;
  }
  if (!strcmp(name, "vkGetPhysicalDeviceProperties2") || !strcmp(name, "vkGetPhysicalDeviceProperties2KHR")) {
    properties2 = (PFN_vkGetPhysicalDeviceProperties2)f;
    return (PFN_vkVoidFunction)of_card2;
  }
  return f;
}

void *__real_dlsym(void *library, const char *name);
void *__wrap_dlsym(void *library, const char *name);
void *__wrap_dlsym(void *library, const char *name) {
  void *f = __real_dlsym(library, name);
  if (!f || strcmp(name, "vkGetInstanceProcAddr")) return f;
  real = (PFN_vkGetInstanceProcAddr)f;
  return (void *)find;
}

#ifdef NO_CARD
// An app of Velt's asks for no card by its environment (velvet/gpu), and an app on Android is given none.
// And what it prints goes nowhere there: here into the log, a line each.
static void *prints(void *from) {
  char line[1024];
  while (fgets(line, sizeof line, from)) __android_log_write(ANDROID_LOG_INFO, "velvet", line);
  return NULL;
}
__attribute__((constructor)) static void no_card(void) {
  int ends[2];
  pthread_t t;
  setenv("VELVET_GPU", "none", 1);
  if (pipe(ends)) return;
  dup2(ends[1], 1);
  dup2(ends[1], 2);
  FILE *from = fdopen(ends[0], "r");
  if (from && !pthread_create(&t, NULL, prints, from)) pthread_detach(t);
}
#endif
