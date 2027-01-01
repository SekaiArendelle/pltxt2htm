import assert from "node:assert/strict";
import { resolve } from "node:path";
import { mock } from "node:test";
import { pathToFileURL } from "node:url";

const { default: createPltxt2htm } = await import(pathToFileURL(resolve(process.argv[2])).href);
const options = Object.freeze({});
const parser = await createPltxt2htm(options);
const { commonParser, fixedadvParser } = parser;
assert.equal(parser.version, [parser._ver_major(), parser._ver_minor(), parser._ver_patch()].join("."));
assert.equal(commonParser("<b>test"), "<strong>test</strong>");
assert.equal(commonParser("{Author}"), "{Author}");
assert.equal(fixedadvParser("{Project}/{Visitor}/{Author}/{CoAuthors}"), "///None");
assert.equal(fixedadvParser("{CoAuthors}", { coauthors: [] }), "None");
assert.throws(() => fixedadvParser("", { coauthors: [123] }), TypeError);
const context = {
    host: "https://example.org",
    project: "实验",
    visitor: "Joe",
    author: "张三",
    coauthors: ["李四", "🌐"],
};
assert.equal(fixedadvParser("{Project}/{Visitor}/{Author}/{CoAuthors}", context), "实验/Joe/张三/李四,🌐");
const id = "6726f367bd3adbd9fcba0296";
const tag = `<discussion=${id}>`;
assert.equal(
    fixedadvParser(`${tag}Hello</discussion>`, context),
    `<a href="${context.host}/p/Discussion/${id}" internal>Hello</a>`,
);

// Regression for #656: fewer than 65536 UTF-16 code units, but more than 64 KiB of UTF-8.
const line = `${tag.repeat(2)}来自散不了一点</discussion></discussion>\n`;
const count = 560;
const text = line.repeat(count);
assert.ok(text.length < 65536 && Buffer.byteLength(text) > 65536);
assert.equal(commonParser(text), commonParser(line).repeat(count));
const large = "中🌐".repeat(10000);
assert.equal(fixedadvParser("{Project}", { project: large }), large);
const code = large + "\nend";
assert.equal(fixedadvParser("```js\n" + code + "\n```"), `<pre><code class="language-js">${code}</code></pre>`);
for (const parse of [commonParser, fixedadvParser]) {
    assert.equal(parse(""), "");
    for (const text of ["\uFEFFx", "\uFEFF" + "x".repeat(20)]) {
        assert.equal(parse(text), text);
    }
    assert.equal(parse(`<b>${large}</b>`), `<strong>${large}</strong>`);
    assert.throws(() => parse("a\0b"), TypeError);
    assert.throws(() => parse("a\ud800b"), TypeError);
}
assert.throws(() => fixedadvParser("", { author: "a\0b" }), TypeError);

// Each call owns one input block (even for six arguments) and one result.
const other = await createPltxt2htm(options);
assert.notEqual(other, parser);
const allocated = [];
const malloc = other._malloc;
other._malloc = size => {
    const ptr = malloc(size);
    allocated.push(ptr);
    return ptr;
};
const freed = [];
const free = other._free;
other._free = ptr => {
    freed.push(ptr);
    free(ptr);
};
for (const parse of [other.commonParser, other.fixedadvParser]) {
    assert.equal(parse("hello", context), "hello");
    assert.equal(allocated.length, 1);
    assert.equal(freed.length, 2);
    assert.notEqual(freed[0], freed[1]);
    assert.equal(freed[1], allocated[0]);
    allocated.length = freed.length = 0;
}

// Decoding can throw after both buffers have been allocated.
const decode = mock.method(TextDecoder.prototype, "decode", () => {
    throw new Error("decode failed");
});
try {
    assert.throws(() => other.fixedadvParser("{Project}", context), /decode failed/);
} finally {
    decode.mock.restore();
}
assert.equal(freed.length, 2);
assert.notEqual(freed[0], freed[1]);
assert.equal(freed[1], allocated[0]);
allocated.length = freed.length = 0;

// A JS exception before the output is available must still free the input.
other._common_parser = () => {
    throw new Error("parse failed");
};
assert.throws(() => other.commonParser("hello"), /parse failed/);
assert.deepEqual(freed, allocated);

for (let i = 0; i < 100; ++i) {
    assert.equal(commonParser("hello"), "hello");
}
