import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const { default: createPltxt2htm } = await import(pathToFileURL(resolve(process.argv[2])).href);
const pltxt2htm = await createPltxt2htm();

console.log(pltxt2htm.commonParser("<b>test"));
console.log(pltxt2htm.fixedadvParser("{Author}: {Project}", { author: "Alice", project: "Demo" }));
