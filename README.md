# Translation catalogs

Keep locale text in the application, for example `apps/my-app/i18n/en.txt`:

```text
welcome|Welcome
save|Save
```

Import the files in the application's locale adapter and create its lookup:

```ts
import { createI18n } from "../../modules/i18n/i18n";
import en from "./i18n/en.txt";
import de from "./i18n/de.txt";

export const t = createI18n([en, de]);
// t(0, "welcome") → "Welcome"
```

For many offline languages, import each catalog with `.txt?resource` and use
`createResourceI18n` from `ziran/i18n/resources`. The image holds the UTF-8 bytes.
Only the selected catalog is decoded and indexed. Selecting another replaces the
index. A catalog can also be an immutable array of resources to concatenate in
order. End each part with a newline. The first definition of a key wins.

The app controls its catalogs and can choose its own locale names, codes and order.
The `languages.ts` registry shares canonical BCP 47 tags, native names and
script directions between Entity and Habits. Its first ten indices retain their
original meaning; additions append without renumbering saved preferences. `systemLanguage()` returns the registry code of the
device's language, or `""` when it is unset or not in the registry: Linux reads
`LC_ALL`, then `LC_MESSAGES`, then `LANG`; Android reads the activity's
configuration; the web reads `navigator.language`. A region such as `fr_CA`
selects `fr-CA` when the registry has it and the bare language otherwise. The
lookup module itself imports no registry or application text. Text imports are embedded in the compiled image,
native executable or web build, so deployment needs no loose catalog files.
The checked compiler uses ordinary imports for wiring instead of the scene
compiler's `@catalog` injection. No translation-specific compiler case is needed.

New app catalogs are machine translated and structurally validated; they have not
been reviewed by native speakers. Catalogs are embedded at build time. No
translation service is used by the applications. The current inventory target is
all 194 languages and variants in the [published NMT language list](https://docs.cloud.google.com/translate/docs/languages). Currently 109 complete catalogs are wired into Entity and Habits; 85 are still pending translation after the authoring service returned HTTP 429. Script direction metadata enables browser directionality; native text shaping and bidirectional layout remain incomplete.

Rows use the first `|` as the separator. Values may contain further pipes, leading
or trailing spaces, or be empty. LF and CRLF files work. Missing keys and invalid
locale indices return the requested key. Catalogs never select another language.

## Integer formatting

`formatInteger(locale, decimal)` from `ziran/i18n/decimal` accepts a locale
tag and the canonical decimal string of a signed 64-bit integer. This preserves
all digits even on hosts where numbers use double precision. For example,
`formatInteger("en-IN", "12345678")` returns `"1,23,45,678"`. Input outside
the signed range, leading zeroes, `-0`, `+`, spaces and fractions return `null`.

For native callers, resolve `zx_decimal_locale(tag, byte_length)` once and pass
its result to `zx_decimal_i64(profile, value, buffer)` in `decimal.h`. Allocate
`ZX_DECIMAL_CAPACITY` bytes. The return value excludes the trailing NUL. Hosts
supply a language tag such as `fr-CA` or `ar-EG-u-nu-latn`. The formatter
uses CLDR parent locales and likely scripts for symbol fallback. An unknown
numbering system keeps the resolved locale's digits. The default is en-US.

This C99 profile shares localized signs, digits and grouping rules between
CLI counts and portable app labels. The translation registry supplies language
choices but has no numeric data. The C locale API depends on installed host
locales. Instead, the header embeds the integer fields of ICU4X 2.2.0 data
(CLDR 48.2.0, Unicode License v3). Regenerate with `python3 tools/decimal.py DIR`
where `DIR` contains unpacked `icu_decimal_data-2.2.0` and `icu_locale_data-2.2.0`.
No Rust compiler or host locale database is needed to build or use the module.
