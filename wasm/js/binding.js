// --pre-js runs before Emscripten installs exports on the options object.
// Keep each instance independent even when callers reuse the same options.
const optionsCopy = { ...Module };
// Assertion builds also install access guards on the original factory argument.
if (typeof moduleArg !== "undefined" && moduleArg === Module) moduleArg = optionsCopy;
Module = optionsCopy;

const htmlDecoder = new TextDecoder("utf-8", { ignoreBOM: true });
function parsePltxt(parser, args) {
    // cwrap's "string" arguments copy all UTF-8 bytes onto the Wasm stack.
    // Even shallow markup can exhaust the default 64 KiB stack (issue #656).
    // Pack the NUL-terminated strings into one heap block, not separate parses:
    // a tag or a code block can span any proposed chunk boundary.
    const sizes = args.map(value => {
        if (typeof value !== "string") throw new TypeError("Expected a string");
        if (value.includes("\0")) throw new TypeError("Embedded NUL in parser input");
        // Emscripten can consume the next character as part of an unpaired surrogate.
        if (/[\uD800-\uDFFF]/u.test(value)) throw new TypeError("Unpaired UTF-16 surrogate");
        return Module["lengthBytesUTF8"](value) + 1;
    });
    const total = sizes.reduce((sum, size) => sum + size, 0);
    if (total > 0xffffffff) throw new RangeError("Parser input exceeds wasm32 address space");
    const input = Module["_malloc"](total);
    if (!input) throw new Error("Failed to allocate parser input");

    let output = 0;
    try {
        let next = input;
        const pointers = args.map((value, i) => {
            const ptr = next;
            Module["stringToUTF8"](value, ptr, sizes[i]);
            next += sizes[i];
            return ptr;
        });
        output = parser(...pointers);
        // UTF8ToString strips leading U+FEFF only for longer strings. It is
        // document content here, not a byte order mark in an encoded file.
        return htmlDecoder.decode(HEAPU8.subarray(output, HEAPU8.indexOf(0, output)));
    } finally {
        // Decoding copies the result. Both allocations belong to the caller.
        if (output) Module["_free"](output);
        Module["_free"](input);
    }
}

Module["commonParser"] = text => parsePltxt(Module["_common_parser"], [text]);

Module["fixedadvParser"] = (text, context = {}) => {
    const { host = "", project = "", visitor = "", author = "", coauthors = [] } = context;
    if (!Array.isArray(coauthors) || coauthors.some(id => typeof id !== "string")) {
        throw new TypeError("Expected an array of coauthor IDs");
    }
    return parsePltxt(Module["_fixedadv_parser"], [
        text,
        host,
        project,
        visitor,
        author,
        coauthors.join(",") || "None",
    ]);
};

Object.defineProperty(Module, "version", {
    get() {
        return [Module["_ver_major"](), Module["_ver_minor"](), Module["_ver_patch"]()].join(".");
    },
});
