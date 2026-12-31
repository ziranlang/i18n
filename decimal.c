#include <ziran_value.h>
#include <stdlib.h>
#include "decimal.h"

static zx_value format_integer(zx_value tag, zx_value number) {
  if (!zxv_is_string(tag) || !zxv_is_string(number) || zxv_length(number) > 20) {
    return zxv_null();
  }
  char *locale = zxv_utf8(tag), *input = zxv_utf8(number);
  if (!locale || !input) {
    free(locale);
    free(input);
    zxv_throw(zxv_string("Integer format allocation failed"));
  }
  size_t length = strlen(locale);
  unsigned profile = zx_decimal_locale(locale, length == zxv_length(tag) ? length : 0);
  char result[ZX_DECIMAL_CAPACITY];
  size_t used = strlen(input) == zxv_length(number)
                    ? zx_decimal_integer(profile, input, strlen(input), result)
                    : 0;
  free(locale);
  free(input);
  return used ? zxv_string_from_utf8(result, used) : zxv_null();
}

static void zx_module_init(void) {
  zxv_type_source("export declare const formatInteger: (locale: string, decimal: "
                  "string) => string | null;\n");
  zxv_export("formatInteger", zxv_callback(format_integer));
}
