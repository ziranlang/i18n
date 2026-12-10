import { native } from "ziran/host";

type Translate = (language: number, key: string) => string;
const bindCatalog: (read: (language: number) => string | null) => Translate =
  native("i18n.create");

// Read through the caller's array so updates are visible on every target.
export function createI18n(catalogs: string[]): Translate {
  return bindCatalog((language: number): string | null =>
    language < catalogs.length ? catalogs[language] : null
  );
}
