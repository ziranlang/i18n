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
