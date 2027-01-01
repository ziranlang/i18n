import { print } from "ziran";
import { createResourceI18n } from "../resources";
import first from "./first.txt?resource";
import second from "./second.txt?resource";

const invalid = { __ziranResource: -1, mime: "text/plain" };
const t = createResourceI18n([first, second, [second, first], invalid]);
if (
  t(0, "key") !== "Hola" ||
  t(0, "other") !== "Otro" ||
  t(1, "key") !== "日本語 🌱" ||
  t(1, "other") !== "other" ||
  t(2, "other") !== "Otro" ||
  t(2, "key") !== "日本語 🌱" ||
  t(0, "key") !== "Hola" ||
  t(-1, "key") !== "key" ||
  t(4, "key") !== "key"
) {
  throw "translation mismatch";
}
let rejected = false;
try {
  t(3, "key");
} catch {
  rejected = true;
}
if (!rejected || t(0, "key") !== "Hola") {
  throw "bad handle corrupted active translation";
}
print("lazy translations passed");
