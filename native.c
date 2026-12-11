#include "zx/runtime.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#if defined(__ANDROID__) && __has_include("../host/android.h")
#include "../host/android.h"
#include <android/asset_manager_jni.h>
#include <android/configuration.h>
#define I18N_ANDROID 1
#endif

static ZxValue parse_catalog(ZxRuntime *r, ZxValue catalog) {
  ZxValue translations = zx_table(r, 0, 0);
  const uint16_t *text = catalog.heap->text;
  size_t length = catalog.heap->length;
  for (size_t start = 0; start < length;) {
    size_t end = start;
    size_t separator = length;
    while (end < length && text[end] != '\n') {
      if (text[end] == '|' && separator == length) {
        separator = end;
      }
      end++;
    }
    size_t content_end = end;
    if (content_end > start && text[content_end - 1] == '\r') {
      content_end--;
    }
    if (separator > start && separator < content_end) {
      ZxValue key = zx_string(r, text + start, separator - start);
      if (zx_table_get(translations, key).type == ZX_VOID) {
        ZxValue value = zx_string(r, text + separator + 1, content_end - separator - 1);
        zx_table_set(r, translations, key, value);
      }
    }
    start = end + 1;
  }
  return translations;
}

static ZxValue translate(ZxRuntime *r, ZxValue self, const ZxValue *args,
                         size_t count) {
  double language = zx_check_number(args, count, 0, "i18n.translate");
  ZxValue key = count > 1 ? args[1] : zx_void();
  if (!isfinite(language) || language < 0 || floor(language) != language) {
    return key;
  }
  ZxValue catalog = zx_call(r, self.heap->items[0], args, 1);
  if (catalog.type == ZX_NULL) {
    return key;
  }
  if (catalog.type != ZX_STRING) {
    zx_error("i18n catalog must be a string");
  }
  ZxValue sources = self.heap->items[1];
  ZxValue indexes = self.heap->items[2];
  ZxValue slot = zx_number(language + 1);
  ZxValue source = zx_table_get(sources, slot);
  ZxValue index = zx_table_get(indexes, slot);
  if (source.type != ZX_STRING ||
      (source.heap != catalog.heap &&
       (source.heap->length != catalog.heap->length ||
        memcmp(source.heap->text, catalog.heap->text,
               catalog.heap->length * sizeof *catalog.heap->text)))) {
    index = parse_catalog(r, catalog);
    zx_table_set(r, sources, slot, catalog);
    zx_table_set(r, indexes, slot, index);
  }
  ZxValue value = zx_table_get(index, key);
  return value.type == ZX_VOID ? key : value;
}

static ZxValue create(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  if (!count || args[0].type != ZX_FUNCTION) {
    zx_error("i18n.create requires a catalog reader");
  }
  ZxValue captures[] = {args[0], zx_table(r, 0, 0), zx_table(r, 0, 0)};
  return zx_native_closure(r, translate, captures,
                           sizeof captures / sizeof captures[0]);
}

typedef struct {
  const char *code, *name, *direction;
} Language;

static const Language languages[] = {
    {"en", "English", "ltr"},
    {"de", "Deutsch", "ltr"},
    {"es", "Español", "ltr"},
    {"cs", "Čeština", "ltr"},
    {"fr", "Français", "ltr"},
    {"pt", "Português", "ltr"},
    {"ru", "Русский", "ltr"},
    {"ja", "日本語", "ltr"},
    {"ko", "한국어", "ltr"},
    {"zh", "中文", "ltr"},
    {"ab", "Аԥсуа", "ltr"},
    {"ace", "Bahasa Aceh .", "ltr"},
    {"ach", "Acholi", "ltr"},
    {"af", "Afrikaans", "ltr"},
    {"ak", "Twi (Akan) .", "ltr"},
    {"alz", "Alur", "ltr"},
    {"am", "አማርኛ", "ltr"},
    {"ar", "عربي", "rtl"},
    {"as", "অসমীয়া", "ltr"},
    {"awa", "अवधी", "ltr"},
    {"ay", "Aymara aru", "ltr"},
    {"az", "Azərbaycan dili", "ltr"},
    {"ba", "Башҡорт .", "ltr"},
    {"ban", "Basa Bali", "ltr"},
    {"bbc", "Hata Batak Toba", "ltr"},
    {"be", "Беларуская", "ltr"},
    {"bew", "Betawi", "ltr"},
    {"bg", "български", "ltr"},
    {"bho", "भोजपुरी के बा", "ltr"},
    {"bik", "Bikol", "ltr"},
    {"bm", "Bamanankan na", "ltr"},
    {"bn", "বাংলা", "ltr"},
    {"br", "Brezhoneg", "ltr"},
    {"bs", "bosanski", "ltr"},
    {"bts", "Batak Simalungun", "ltr"},
    {"btx", "Kata Batak Karo .", "ltr"},
    {"bua", "Буряад", "ltr"},
    {"ca", "català", "ltr"},
    {"ceb", "Cebuano", "ltr"},
    {"cgg", "Ekiga", "ltr"},
    {"chm", "Луговой мари", "ltr"},
    {"ckb", "کوردی (سۆرانی)", "rtl"},
    {"cnh", "Hakha Chin", "ltr"},
    {"co", "Corsu", "ltr"},
    {"crh", "Къырымтатар тили .", "ltr"},
    {"crs", "Kreol Seselwa", "ltr"},
    {"cv", "Чуваши", "ltr"},
    {"cy", "Cymraeg", "ltr"},
    {"da", "dansk", "ltr"},
    {"din", "Dïnkë", "ltr"},
    {"doi", "डोगरी", "ltr"},
    {"dov", "Dombe", "ltr"},
    {"dv", "ދިވެހީ", "rtl"},
    {"dz", "རྫོང་ཁ།", "ltr"},
    {"ee", "Alẽwo", "ltr"},
    {"el", "Ελληνικά", "ltr"},
    {"eo", "Esperanto", "ltr"},
    {"et", "eesti keel", "ltr"},
    {"eu", "euskara", "ltr"},
    {"fa", "فارسی", "rtl"},
    {"ff", "Fulfulde", "ltr"},
    {"fi", "suomeksi", "ltr"},
    {"fil", "Filipino (Tagalog)", "ltr"},
    {"fj", "Vaka-Viti", "ltr"},
    {"fr-CA", "Français canadien", "ltr"},
    {"fr-FR", "Français (Français)", "ltr"},
    {"fy", "Frysk", "ltr"},
    {"ga", "Gaeilge", "ltr"},
    {"gaa", "Gã", "ltr"},
    {"gd", "Gàidhlig na h-Alba", "ltr"},
    {"gl", "galego", "ltr"},
    {"gn", "Guarani guarani", "ltr"},
    {"gu", "ગુજરાતી", "ltr"},
    {"ha", "Hausa", "ltr"},
    {"haw", "Hawaii", "ltr"},
    {"he", "עברית", "rtl"},
    {"hi", "हिन्दी", "ltr"},
    {"hil", "Hiligaynon", "ltr"},
    {"hmn", "Hmoob", "ltr"},
    {"hr", "hrvatski", "ltr"},
    {"hrx", "Hunsrik", "ltr"},
    {"ht", "Kreyòl ayisyen", "ltr"},
    {"hu", "magyar", "ltr"},
    {"hy", "հայ", "ltr"},
    {"id", "Bahasa Indonesia", "ltr"},
    {"ig", "Igbo", "ltr"},
    {"ilo", "Iloko", "ltr"},
    {"is", "íslenska", "ltr"},
    {"it", "italiano", "ltr"},
    {"jv", "Basa Jawa", "ltr"},
    {"ka", "ქართ", "ltr"},
    {"kk", "қазақ", "ltr"},
    {"km", "ខ្មែរ", "ltr"},
    {"kn", "ಕನ್ನಡ", "ltr"},
    {"kok", "कोंकणी", "ltr"},
    {"kri", "Krio we dɛn kɔl Krio", "ltr"},
    {"ktu", "Kituba", "ltr"},
    {"ku", "Kurdî (Kurmancî)", "ltr"},
    {"ky", "кыргыз", "ltr"},
    {"la", "Latin", "ltr"},
    {"lb", "Lëtzebuergesch", "ltr"},
    {"lg", "Ganda (Oluganda) .", "ltr"},
    {"li", "Limburgaans", "ltr"},
    {"lij", "Ligure", "ltr"},
    {"lmo", "Lombard", "ltr"},
    {"ln", "Monɔkɔ ya Lingala", "ltr"},
    {"lo", "ພາສາລາວ", "ltr"},
    {"lt", "lietuvių", "ltr"},
    {"lus", "Mizo", "ltr"},
};

enum { LANGUAGES = sizeof languages / sizeof *languages, LOCALE_BYTES = 32 };

static ZxValue list_languages(ZxRuntime *r, ZxValue self, const ZxValue *args,
                              size_t count) {
  (void)self;
  (void)args;
  (void)count;

  ZxValue codes[LANGUAGES], names[LANGUAGES], directions[LANGUAGES];
  for (size_t i = 0; i < LANGUAGES; i++) {
    codes[i] = zx_utf8(r, languages[i].code);
    names[i] = zx_utf8(r, languages[i].name);
    directions[i] = zx_utf8(r, languages[i].direction);
  }
  ZxValue keys[] = {zx_utf8(r, "codes"), zx_utf8(r, "names"), zx_utf8(r, "directions")};
  ZxValue fields[] = {zx_array(r, codes, LANGUAGES), zx_array(r, names, LANGUAGES),
                      zx_array(r, directions, LANGUAGES)};
  return zx_object(r, keys, fields, 3);
}

static int known_code(const char *code, size_t length) {
  for (size_t i = 0; i < LANGUAGES; i++) {
    if (strlen(languages[i].code) == length &&
        !memcmp(languages[i].code, code, length)) {
      return (int)i;
    }
  }
  return -1;
}

static int registry_index(const char *locale) {
  char tag[LOCALE_BYTES];
  size_t length = 0, language = 0;
  for (const char *at = locale; *at && *at != '.' && *at != '@'; at++) {
    char c = *at == '_' ? '-' : *at;
    if (length + 1 >= sizeof tag) {
      return -1;
    }
    if (c == '-') {
      if (!language) {
        language = length;
      }
    } else if (c >= 'A' && c <= 'Z') {
      c = (char)(c - 'A' + 'a');
    } else if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) {
      return -1;
    }
    tag[length++] = c;
  }
  if (!language) {
    language = length;
  }
  if (!language || (length == 1 && tag[0] == 'c') ||
      (length == 5 && !memcmp(tag, "posix", 5))) {
    return -1;
  }
  size_t region = language + 1;
  size_t end = region;
  while (end < length && tag[end] != '-') {
    end++;
  }
  for (size_t i = region; end - region == 2 && i < end; i++) {
    if (tag[i] >= 'a' && tag[i] <= 'z') {
      tag[i] = (char)(tag[i] - 'a' + 'A');
    }
  }
  int index = known_code(tag, length);
  return index >= 0 ? index : known_code(tag, language);
}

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

static ZxValue system_language(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)self;
  (void)args;
  (void)count;
  int index = -1;
#if defined(I18N_ANDROID)
  index = registry_index(android_locale);
#elif defined(__EMSCRIPTEN__)
  char tag[LOCALE_BYTES];
  if (browser_language(tag, sizeof tag)) {
    index = registry_index(tag);
  }
#else
  static const char *names[] = {"LC_ALL", "LC_MESSAGES", "LANG"};
  for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
    const char *value = getenv(names[i]);
    if (value && *value) {
      index = registry_index(value);
      break;
    }
  }
#endif
  return zx_utf8(r, index >= 0 ? languages[index].code : "");
}

void zx_i18n_register(ZxRuntime *r, void *host) {
#ifdef I18N_ANDROID
  read_android_locale(host);
#else
  (void)host;
#endif
  zx_register_native(r, "i18n.create", create);
  zx_register_native(r, "i18n.languages", list_languages);
  zx_register_native(r, "i18n.systemLanguage", system_language);
  /* What the i18n grant gives an embedded guest: building a translator from
     its own catalog reader. No host files or accounts. */
  static const ZxGuestBinding guest_i18n[] = {{"i18n.create", create}, {NULL, NULL}};
  zx_register_guest_grant(r, "i18n", guest_i18n);
}
