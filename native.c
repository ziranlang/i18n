#include "zx/runtime.h"

#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#if defined(__ANDROID__) && __has_include("../host/android.h")
#include "../host/android.h"
#include <android/asset_manager_jni.h>
#include <android/configuration.h>
#define I18N_ANDROID 1
#endif

enum { LOCALE_BYTES = 32 };

#ifdef __EMSCRIPTEN__
EM_JS(int, browser_language, (char *out, int size), {
  var browser = globalThis.navigator;
  var tag = browser && browser.language ? browser.language : "";
  if (lengthBytesUTF8(tag) >= size) {
    return 0;
  }
  stringToUTF8(tag, out, size);
  return 1;
});
#endif

#ifdef I18N_ANDROID
static char android_locale[LOCALE_BYTES];

static void read_android_locale(ZxAndroidContext *context) {
  JNIEnv *env = context ? context->env : NULL;
  if (!env || !context->application) {
    return;
  }
  jclass type = (*env)->GetObjectClass(env, context->application);
  jmethodID method = (*env)->GetMethodID(env, type, "getAssets",
                                         "()Landroid/content/res/AssetManager;");
  jobject assets =
      method ? (*env)->CallObjectMethod(env, context->application, method) : NULL;
  if ((*env)->ExceptionCheck(env)) {
    (*env)->ExceptionClear(env);
    assets = NULL;
  }
  AAssetManager *manager = assets ? AAssetManager_fromJava(env, assets) : NULL;
  AConfiguration *configuration = manager ? AConfiguration_new() : NULL;
  if (configuration) {
    char language[2], country[2];
    AConfiguration_fromAssetManager(configuration, manager);
    AConfiguration_getLanguage(configuration, language);
    AConfiguration_getCountry(configuration, country);
    if (language[0] && language[1]) {
      android_locale[0] = language[0];
      android_locale[1] = language[1];
      size_t at = 2;
      if (country[0] && country[1]) {
        android_locale[at++] = '-';
        android_locale[at++] = country[0];
        android_locale[at++] = country[1];
      }
      android_locale[at] = 0;
    }
    AConfiguration_delete(configuration);
  }
  if (assets) {
    (*env)->DeleteLocalRef(env, assets);
  }
  (*env)->DeleteLocalRef(env, type);
}
#endif

/* The raw platform locale; registry matching lives in the portable module. */
static ZxValue host_locale(ZxRuntime *r, ZxValue self, const ZxValue *args,
                           size_t count) {
  (void)self;
  (void)args;
  (void)count;
  const char *locale = "";
#ifdef I18N_ANDROID
  locale = android_locale;
#elif defined(__EMSCRIPTEN__)
  char tag[LOCALE_BYTES];
  if (browser_language(tag, sizeof tag)) {
    locale = tag;
  }
#else
  static const char *names[] = {"LC_ALL", "LC_MESSAGES", "LANG"};
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    const char *value = getenv(names[i]);
    if (value && *value) {
      locale = value;
      break;
    }
  }
#endif
  return zx_utf8(r, locale);
}

void zx_i18n_register(ZxRuntime *r, void *host) {
#ifdef I18N_ANDROID
  read_android_locale(host);
#else
  (void)host;
#endif
  zx_register_native(r, "i18n.hostLocale", host_locale);
}
