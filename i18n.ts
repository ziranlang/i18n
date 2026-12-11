import { zx_i18n_create } from "./i18n.c";

type Translate = (language: number, key: string) => string;

const bindCatalog = zx_i18n_create as (
  read: (language: number) => string | null
) => Translate;

// Read through the caller's array so updates are visible on every target.
export function createI18n(catalogs: string[]): Translate {
  return bindCatalog((language: number): string | null =>
    language < catalogs.length ? catalogs[language] : null
  );
}
