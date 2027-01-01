import type { Resource } from "ziran";
import { resourceText } from "ziran/assets/assets";
import { zx_i18n_resources } from "./i18n.c";

export type Catalog = Resource | Resource[];

/** Decode only the selected catalog, keeping one parsed index at a time. */
export function createResourceI18n(catalogs: Catalog[]) {
  return zx_i18n_resources(catalogs, resourceText) as (
    language: number,
    key: string
  ) => string;
}
