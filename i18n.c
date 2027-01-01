#include "../text/diagnostic.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <ziran_value.h>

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

static zx_value parse_catalog(zx_value catalog) {
  zx_value translations = zxv_object();
  size_t length = (size_t)zxv_length(catalog);
  for (size_t start = 0; start < length;) {
    size_t end = start;
    size_t separator = length;
    while (end < length) {
      int unit = (int)zxv_char_code(catalog, (double)end);
      if (unit == '\n') {
        break;
      }
      if (unit == '|' && separator == length) {
        separator = end;
      }
      end++;
    }
    size_t content_end = end;
    if (content_end > start &&
        (int)zxv_char_code(catalog, (double)(content_end - 1)) == '\r') {
      content_end--;
    }
    if (separator > start && separator < content_end) {
      zx_value key = zxv_method2(catalog, "slice", zxv_number((double)start),
                                 zxv_number((double)separator));
      if (zxv_equal(zxv_get(translations, key), zxv_undefined())) {
        zx_value value =
            zxv_method2(catalog, "slice", zxv_number((double)(separator + 1)),
                        zxv_number((double)content_end));
        zxv_set(translations, key, value);
      }
    }
    start = end + 1;
  }
  return translations;
}

/* Imported resources are immutable. A language change replaces the previous
 * index; shared language entries can reuse it without retaining source text. */
static zx_value resource_index(zx_value context, zx_value catalog) {
  if (zxv_equal(zxv_get(context, zxv_string("active")), catalog)) {
    return zxv_get(context, zxv_string("index"));
  }
  zx_value decode = zxv_get(context, zxv_string("decode"));
  zx_value text;
  if (zxv_is_array(catalog)) {
    text = zxv_string("");
    size_t length = (size_t)zxv_length(catalog);
    for (size_t i = 0; i < length; i++) {
      zx_value part = zxv_get(catalog, zxv_number((double)i));
      text = zxv_concat(text, zxv_call1(decode, part));
    }
  } else {
    text = zxv_call1(decode, catalog);
  }
  zx_value index = parse_catalog(text);
  zxv_set(context, zxv_string("active"), catalog);
  zxv_set(context, zxv_string("index"), index);
  return index;
}

static zx_value translate(zx_value context, zx_value arguments) {
  size_t count = (size_t)zxv_length(arguments);
  zx_value language = count ? zxv_get(arguments, zxv_number(0)) : zxv_undefined();
  if (!zxv_is_number(language)) {
    zxv_throw(zxv_concat(
        zxv_string("bad argument #1 to 'i18n.translate' (number expected, got "),
        zxv_concat(zxv_string(zx_text_type_name(language)), zxv_string(")"))));
  }
  double number = zxv_as_number(language);
  zx_value key = count > 1 ? zxv_get(arguments, zxv_number(1)) : zxv_undefined();
  if (number - number != 0 || number < 0 || floor(number) != number) {
    return key;
  }
  zx_value resources = zxv_get(context, zxv_string("resources"));
  if (zxv_is_array(resources)) {
    if (number >= zxv_length(resources)) {
      return key;
    }
    zx_value entry = zxv_get(resources, language);
    zx_value value = zxv_get(resource_index(context, entry), key);
    return zxv_equal(value, zxv_undefined()) ? key : value;
  }
  zx_value catalog =
      zxv_call1(zxv_get(context, zxv_string("read")), zxv_number(number));
  if (zxv_equal(catalog, zxv_null())) {
    return key;
  }
  if (!zxv_is_string(catalog)) {
    zxv_throw(zxv_string("i18n catalog must be a string"));
  }
  zx_value slot = zxv_to_string(zxv_number(number + 1));
  zx_value sources = zxv_get(context, zxv_string("sources"));
  zx_value indexes = zxv_get(context, zxv_string("indexes"));
  zx_value source = zxv_get(sources, slot);
  zx_value index = zxv_get(indexes, slot);
  if (!zxv_is_string(source) || !zxv_equal(source, catalog)) {
    index = parse_catalog(catalog);
    zxv_set(sources, slot, catalog);
    zxv_set(indexes, slot, index);
  }
  zx_value value = zxv_get(index, key);
  return zxv_equal(value, zxv_undefined()) ? key : value;
}

zx_value zx_i18n_resources(zx_value catalogs, zx_value decode) {
  zx_value context = zxv_object();
  zxv_set(context, zxv_string("resources"), catalogs);
  zxv_set(context, zxv_string("decode"), decode);
  return zxv_bind(translate, context);
}

zx_value zx_i18n_create(zx_value read) {
  if (!zxv_equal(zxv_typeof(read), zxv_string("function"))) {
    zxv_throw(zxv_string("i18n.create requires a catalog reader"));
  }
  zx_value context = zxv_object();
  zxv_set(context, zxv_string("read"), read);
  zxv_set(context, zxv_string("sources"), zxv_object());
  zxv_set(context, zxv_string("indexes"), zxv_object());
  return zxv_bind(translate, context);
}

zx_value zx_i18n_languages(void) {
  zx_value codes = zxv_array();
  zx_value names = zxv_array();
  zx_value directions = zxv_array();
  for (size_t i = 0; i < LANGUAGES; i++) {
    zxv_set(codes, zxv_number((double)i), zxv_string(languages[i].code));
    zxv_set(names, zxv_number((double)i), zxv_string(languages[i].name));
    zxv_set(directions, zxv_number((double)i), zxv_string(languages[i].direction));
  }
  zx_value result = zxv_object();
  zxv_set(result, zxv_string("codes"), codes);
  zxv_set(result, zxv_string("names"), names);
  zxv_set(result, zxv_string("directions"), directions);
  return result;
}

static int known_code(const uint16_t *tag, size_t length) {
  for (size_t i = 0; i < LANGUAGES; i++) {
    const char *code = languages[i].code;
    size_t size = 0;
    while (code[size]) {
      size++;
    }
    if (size == length) {
      size_t at = 0;
      while (at < length && (uint16_t)code[at] == tag[at]) {
        at++;
      }
      if (at == length) {
        return (int)i;
      }
    }
  }
  return -1;
}

static int registry_index(zx_value locale) {
  uint16_t tag[LOCALE_BYTES];
  size_t length = 0, language = 0;
  size_t total = (size_t)zxv_length(locale);
  for (size_t at = 0; at < total; at++) {
    int c = (int)zxv_char_code(locale, (double)at);
    if (c == '.' || c == '@') {
      break;
    }
    if (c == '_') {
      c = '-';
    }
    if (length + 1 >= LOCALE_BYTES) {
      return -1;
    }
    if (c == '-') {
      if (!language) {
        language = length;
      }
    } else if (c >= 'A' && c <= 'Z') {
      c -= 'A' - 'a';
    } else if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) {
      return -1;
    }
    tag[length++] = (uint16_t)c;
  }
  if (!language) {
    language = length;
  }
  if (!language || (length == 1 && tag[0] == 'c') ||
      (length == 5 && tag[0] == 'p' && tag[1] == 'o' && tag[2] == 's' &&
       tag[3] == 'i' && tag[4] == 'x')) {
    return -1;
  }
  size_t region = language + 1;
  size_t end = region;
  while (end < length && tag[end] != '-') {
    end++;
  }
  if (end - region == 2) {
    for (size_t i = region; i < end; i++) {
      if (tag[i] >= 'a' && tag[i] <= 'z') {
        tag[i] = (uint16_t)(tag[i] - 'a' + 'A');
      }
    }
  }
  int index = known_code(tag, length);
  return index >= 0 ? index : known_code(tag, language);
}

zx_value zx_i18n_system_language(void) {
  zx_value locale = zxv_host_locale();
  if (!zxv_is_string(locale)) {
    return zxv_string("");
  }
  int index = registry_index(locale);
  return zxv_string(index >= 0 ? languages[index].code : "");
}
