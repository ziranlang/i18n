import { zx_i18n_languages, zx_i18n_system_language } from "./i18n.c";

const registry = zx_i18n_languages as () => {
  codes: string[];
  names: string[];
  directions: ("ltr" | "rtl")[];
};
const match = zx_i18n_system_language as () => string;

const all = registry();
export const languageCodes = all.codes;
export const languageNames = all.names;
export const languageDirections: ("ltr" | "rtl")[] = all.directions;

export function systemLanguage(): string {
  return match();
}
