import { native } from "ziran";

const languages: () => {
  codes: string[];
  names: string[];
  directions: ("ltr" | "rtl")[];
} = native("i18n.languages");

const all = languages();
export const languageCodes = all.codes;
export const languageNames = all.names;
export const languageDirections: ("ltr" | "rtl")[] = all.directions;

export const systemLanguage: () => string = native("i18n.systemLanguage");
