import { resolve } from "node:path";
import { pathToFileURL } from "node:url";

const { default: createPltxt2htm } = await import(pathToFileURL(resolve(process.argv[2])).href);
const parser = await createPltxt2htm();

console.log(parser.commonParser("<b>test"));
console.log(parser.fixedadvParser("{Author}: {Project}", { author: "Alice", project: "Demo" }));
