#include "../decimal.h"
#include <assert.h>

static void check(const char *tag, int64_t value, const char *expected) {
  char out[ZX_DECIMAL_CAPACITY];
  unsigned profile = zx_decimal_locale(tag, strlen(tag));
  size_t size = zx_decimal_i64(profile, value, out);
  assert(size == strlen(expected));
  assert(!strcmp(out, expected));
}

int main(void) {
  check("en", INT64_MIN, "-9,223,372,036,854,775,808");
  check("en-IN", INT64_MAX, "92,23,37,20,36,85,47,75,807");
  check("bn", 12345678, "১,২৩,৪৫,৬৭৮");
  check("es-ES", 1000, "1000");
  check("es-ES", 10000, "10.000");
  check("es-PY", 1234567, "1.234.567");
  check("es-MX", 1234567, "1,234,567");
  check("de-Latn-CH", 1000, "1'000");
  check("fr-CA", -1000,
        "-1\xc2\xa0"
        "000");
  check("ar-EG", -1234, "\xd8\x9c-١٬٢٣٤");
  check("ar-EG-u-nu-latn", 1234, "1,234");
  check("ar-EG-u-nu-thai", 1234, "๑٬๒๓๔");
  check("fr-u-nu-hanidec", 0, "〇");
  check("de-u-nu-missing", -1000, "-1.000");
  check("de-u-nu-latn-u-nu-thai", -1000, "-1,000");
  check("fr_XX", 1000, "1,000");
  check("C", 1000, "1,000");
  char out[ZX_DECIMAL_CAPACITY];
  const char *invalid[] = {"",
                           "-",
                           "-0",
                           "+1",
                           "01",
                           "1.5",
                           "1234x",
                           "9223372036854775808",
                           "-9223372036854775809"};
  for (size_t i = 0; i < sizeof invalid / sizeof *invalid; i++) {
    assert(!zx_decimal_integer(0, invalid[i], strlen(invalid[i]), out));
  }
  return 0;
}
