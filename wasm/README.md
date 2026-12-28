# JavaScript and TypeScript binding

Download the `wasm32-unknown-emscripten-pltxt2htm-wasm-release.zip` release asset, or [build locally](#build-and-test). Keep these files together in a dedicated directory:

- `pltxt2htm.js` — ES module with the JavaScript binding and Emscripten loader
- `pltxt2htm.wasm` — compiled parser
- `pltxt2htm.d.ts` — TypeScript declarations for the high-level API
- `package.json` — ES module metadata for Node.js and TypeScript

No npm dependencies are required. In a browser, use a module script and serve the `.wasm` file over HTTP with the `application/wasm` MIME type. In Node.js, import from an ES module such as a `.mjs` file.

## Usage

```js
import createPltxt2htm from "./pltxt2htm.js";

const parser = await createPltxt2htm();
console.log(parser.version);
console.log(parser.commonParser("<b>Hello</b>")); // <strong>Hello</strong>
console.log(parser.fixedadvParser("{Author}/{Project}/{CoAuthors}", {
    host: "https://example.org",
    project: "Demo",
    visitor: "Carol",
    author: "Alice",
    coauthors: ["Bob", "Dan"],
})); // Alice/Demo/Bob,Dan
```

Initialization is asynchronous. Each factory call creates an independent instance; reuse it for synchronous parsing. The factory accepts Emscripten options such as `locateFile` for a custom Wasm URL. TypeScript consumers can import `ParseContext`, `Pltxt2htm` and `ModuleOptions` with `import type` from the same module.

- `commonParser(text)` returns an HTML string without expanding project macros.
- `fixedadvParser(text, context?)` returns HTML with Physics-Lab links and macros. `host` supplies the link base. `host`, `project`, `visitor` and `author` default to empty strings. `coauthors` is an array of IDs, joined with commas; an omitted or empty list renders as `None`.
- `version` is the compiled library version as a `major.minor.patch` string.

Pass the **whole document**. The binding encodes all arguments into one temporary Wasm heap allocation and releases both the input and the HTML buffer after conversion. It does not split tags or code blocks at a byte limit. Available Wasm heap memory still limits document size. Embedded NULs and unpaired UTF-16 surrogates throw `TypeError` rather than silently changing the input. An aborted Wasm instance should be discarded.

Existing low-level Emscripten exports remain available. Avoid `cwrap` with `"string"` arguments for long text: it copies the UTF-8 bytes onto the Wasm stack, which can overflow even for shallow markup ([#656](https://github.com/SekaiArendelle/pltxt2htm/issues/656)).

## Build and test

From the repository root, use Pixi on Linux x86-64, macOS x86-64/ARM64 or Windows x86-64:

```sh
pixi run -e wasm build-wasm
pixi run -e wasm build-wasm release
pixi run -e wasm run-wasm-example
pixi run -e wasm run-wasm-example release
pixi run -e wasm test-wasm
pixi run -e wasm test-wasm release
```

The output is in `wasm/build-pixi-debug/` or `wasm/build-pixi-release/`. `run-wasm-example` runs [the example](examples/basic.mjs) and `test-wasm` runs [the binding tests](tests/binding.mjs). Both tasks build the module first and use Node.js. The [Docker release build](docker/wasm32-unknown-emscripten/README.md) runs both against the installed files before packaging them.

Edit [js/binding.js](js/binding.js), not the generated loader. Emscripten includes it via `--pre-js` in each module factory. Keep the public API in sync with [js/pltxt2htm.d.ts](js/pltxt2htm.d.ts).
