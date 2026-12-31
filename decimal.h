#ifndef ZIRAN_I18N_DECIMAL_H
#define ZIRAN_I18N_DECIMAL_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
  const char *name;
  const char *digit[10];
} ZxDecimalDigits;

typedef struct {
  const char *minus, *separator;
  unsigned secondary, minimum, digits;
} ZxDecimalStyle;

typedef struct {
  const char *tag;
  unsigned style;
} ZxDecimalIndex;

typedef struct {
  const char *key, *value;
} ZxDecimalPair;

#include "decimal-data.h"

#define ZX_DEC_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define ZX_DECIMAL_CAPACITY 112

static inline const char *zx_dec_pair(const ZxDecimalPair *pairs, size_t count,
                                      const char *key) {
  size_t low = 0;
  while (low < count) {
    size_t mid = (low + count) / 2;
    int order = strcmp(key, pairs[mid].key);
    if (!order) {
      return pairs[mid].value;
    }
    if (order < 0) {
      count = mid;
    } else {
      low = mid + 1;
    }
  }
  return NULL;
}

static inline int zx_dec_style(const char *tag, const char *system) {
  char key[24];
  strcpy(key, tag);
  if (*system) {
    strcat(key, "@");
    strcat(key, system);
  }
  size_t low = 0, high = ZX_DEC_COUNT(zx_decimal_locales);
  while (low < high) {
    size_t mid = (low + high) / 2;
    int order = strcmp(key, zx_decimal_locales[mid].tag);
    if (!order) {
      return (int)zx_decimal_locales[mid].style;
    }
    if (order < 0) {
      high = mid;
    } else {
      low = mid + 1;
    }
  }
  return -1;
}

/* Language fallback first follows an explicit CLDR parent, then drops the
 * region, retaining a non-default script. Numbering system data falls back
 * independently from the locale's punctuation. */
static inline int zx_dec_resolve(const char *language, const char *script,
                                 const char *region, const char *system) {
  char tag[16];
  strcpy(tag, language);
  if (*region) {
    strcat(tag, "-");
    strcat(tag, region);
  }
  const char *regional =
      *region ? zx_dec_pair(zx_decimal_scripts, ZX_DEC_COUNT(zx_decimal_scripts), tag)
              : NULL;
  const char *likely =
      regional
          ? regional
          : zx_dec_pair(zx_decimal_scripts, ZX_DEC_COUNT(zx_decimal_scripts), language);
  if (likely && !strcmp(script, likely)) {
    script = "";
  }
  strcpy(tag, language);
  if (*script) {
    strcat(tag, "-");
    strcat(tag, script);
  }
  if (*region) {
    strcat(tag, "-");
    strcat(tag, region);
  }
  for (;;) {
    int style = zx_dec_style(tag, system);
    if (style >= 0) {
      return style;
    }
    const char *parent =
        zx_dec_pair(zx_decimal_parents, ZX_DEC_COUNT(zx_decimal_parents), tag);
    if (parent) {
      strcpy(tag, parent);
      regional = NULL;
      continue;
    }
    char *suffix = strrchr(tag, '-');
    if (!suffix || strlen(suffix) == 5) {
      break;
    }
    *suffix = 0;
    if (regional && !strchr(tag, '-')) {
      strcat(tag, "-");
      strcat(tag, regional);
    }
  }
  return -1;
}

/* Accept language[-script][-region], variants and BCP 47 extensions. Keep
 * only the Unicode nu keyword. Invalid locale identifiers use en-US. */
static inline unsigned zx_decimal_locale(const char *locale, size_t length) {
  char language[4] = {0}, script[5] = {0}, region[4] = {0}, system[9] = {0};
  size_t i = 0;
  unsigned char seen[128] = {0};
  int variants = 0, extension = 0, pending = 0, nu = 0;
  unsigned root = ZX_DECIMAL_ROOT * 256 + zx_decimal_styles[ZX_DECIMAL_ROOT].digits;
  while (i < length) {
    char part[9];
    size_t n = 0;
    int alpha = 1, numeric = 1;
    while (i < length && locale[i] != '-') {
      unsigned c = (unsigned char)locale[i++];
      if (c >= 'A' && c <= 'Z') {
        c += 'a' - 'A';
      }
      if (c >= 'a' && c <= 'z') {
        numeric = 0;
      } else if (c >= '0' && c <= '9') {
        alpha = 0;
      } else {
        return root;
      }
      if (n == 8) {
        return root;
      }
      part[n++] = (char)c;
    }
    if (!n || (i < length && ++i == length)) {
      return root;
    }
    part[n] = 0;
    if (!*language) {
      if (!alpha || n < 2 || n > 3) {
        return root;
      }
      strcpy(language, part);
    } else if (extension == 'x') {
      pending = 0;
    } else if (n == 1) {
      if (pending || seen[(unsigned char)part[0]]) {
        return root;
      }
      seen[(unsigned char)part[0]] = 1;
      extension = part[0];
      pending = 1;
      nu = 0;
    } else if (extension) {
      pending = 0;
      if (extension == 'u') {
        if (n == 2) {
          nu = !strcmp(part, "nu") && !*system;
        } else if (nu == 1) {
          strcpy(system, part);
          nu = 2;
        } else if (nu == 2) {
          system[0] = 0;
          nu = 0;
        }
      }
    } else if (!variants && !*region && !*script && n == 4 && alpha) {
      strcpy(script, part);
    } else if (!variants && !*region && ((n == 2 && alpha) || (n == 3 && numeric))) {
      strcpy(region, part);
    } else if (n >= 5 || (n == 4 && part[0] >= '0' && part[0] <= '9')) {
      variants = 1;
    } else {
      return root;
    }
  }
  if (!*language || pending) {
    return root;
  }
  int style = -1, digits = -1;
  for (size_t j = 0; j < ZX_DEC_COUNT(zx_decimal_digits); j++) {
    if (!strcmp(system, zx_decimal_digits[j].name)) {
      digits = (int)j;
      style = zx_dec_resolve(language, script, region, system);
      break;
    }
  }
  if (style < 0) {
    style = zx_dec_resolve(language, script, region, "");
  }
  if (style < 0) {
    style = ZX_DECIMAL_ROOT;
  }
  return (unsigned)style * 256 +
         (digits < 0 ? zx_decimal_styles[style].digits : (unsigned)digits);
}

static inline char *zx_dec_append(char *out, const char *value) {
  while (*value) {
    *out++ = *value++;
  }
  return out;
}

/* At most 19 four-byte digits, eight three-byte separators and a seven-byte
 * sign. Input is a canonical signed decimal string, with no precision loss. */
static inline size_t zx_decimal_integer(unsigned locale, const char *input, size_t n,
                                        char out[ZX_DECIMAL_CAPACITY]) {
  unsigned index = locale / 256, digits = locale % 256;
  if (index >= ZX_DEC_COUNT(zx_decimal_styles) ||
      digits >= ZX_DEC_COUNT(zx_decimal_digits)) {
    return 0;
  }
  int negative = n && *input == '-';
  if (negative) {
    input++;
    n--;
  }
  if (!n || n > 19 || (input[0] == '0' && (negative || n > 1))) {
    return 0;
  }
  if (n == 19 &&
      memcmp(input, negative ? "9223372036854775808" : "9223372036854775807", 19) > 0) {
    return 0;
  }
  const ZxDecimalStyle *style = &zx_decimal_styles[index];
  char *p = out;
  if (negative) {
    p = zx_dec_append(p, style->minus);
  }
  for (size_t i = 0; i < n; i++) {
    unsigned d = (unsigned)(input[i] - '0');
    if (d > 9) {
      return 0;
    }
    size_t remaining = n - i;
    if (i && n >= 3 + style->minimum && remaining >= 3 &&
        (remaining - 3) % style->secondary == 0) {
      p = zx_dec_append(p, style->separator);
    }
    p = zx_dec_append(p, zx_decimal_digits[digits].digit[d]);
  }
  *p = 0;
  return (size_t)(p - out);
}

static inline size_t zx_decimal_i64(unsigned locale, int64_t value,
                                    char out[ZX_DECIMAL_CAPACITY]) {
  char input[20];
  size_t i = sizeof input;
  uint64_t magnitude = value < 0 ? 0 - (uint64_t)value : (uint64_t)value;
  do {
    input[--i] = (char)('0' + magnitude % 10);
    magnitude /= 10;
  } while (magnitude);
  if (value < 0) {
    input[--i] = '-';
  }
  return zx_decimal_integer(locale, input + i, sizeof input - i, out);
}

#undef ZX_DEC_COUNT
#endif
