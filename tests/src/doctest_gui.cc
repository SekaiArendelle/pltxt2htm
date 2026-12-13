#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest_config.hh>

#include <pltxt2htm/gui/rich_text.hh>
#include <pltxt2htm/parser.hh>

namespace {

using namespace pltxt2htm;
using namespace pltxt2htm::gui;
using ::pltxt2htm::container::U8String;
using ::pltxt2htm::container::U8StringView;
using ::pltxt2htm::container::Vector;

struct TextCall {
    Point origin;
    U8String text;
    U8String family;
    U8String link;
    double size;
    Color foreground;
    bool bold;
    bool italic;
    bool underline;
    bool strikethrough;
    double baseline_shift;
};

struct RectCall {
    Rect rect;
    Color color;
};

struct LineCall {
    Point from;
    Point to;
    Color color;
    double thickness;
};

enum class Operation {
    text,
    rect,
    line,
};

struct MockSurface {
    Vector<TextCall> texts{};
    Vector<RectCall> rectangles{};
    Vector<LineCall> lines{};
    Vector<Operation> operations{};
    ::std::size_t measures{};
    bool valid_utf8{true};

    [[nodiscard]]
    constexpr auto measure(U8StringView text, Font const& font) noexcept -> TextMetrics {
        ++measures;
        ::std::size_t count{};
        while (text.is_empty() == false) {
            auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(text);
            valid_utf8 = valid_utf8 && decoded.valid;
            text = text.subview(decoded.consumed_size);
            ++count;
        }
        return {static_cast<double>(count) * font.size / 2.0, font.size * 0.75, font.size * 0.25, 0};
    }

    constexpr void draw_text(Point origin, U8StringView text, Style const& style) noexcept {
        texts.push_back(TextCall{origin, U8String{text}, U8String{style.font.family}, U8String{style.link},
                                 style.font.size, style.foreground, style.font.bold, style.font.italic, style.underline,
                                 style.strikethrough, style.baseline_shift});
        operations.push_back(Operation::text);
    }

    constexpr void draw_rect(Rect rect, Color color) noexcept {
        rectangles.push_back(RectCall{rect, color});
        operations.push_back(Operation::rect);
    }

    constexpr void draw_line(Point from, Point to, Color color, double thickness) noexcept {
        lines.push_back(LineCall{from, to, color, thickness});
        operations.push_back(Operation::line);
    }
};

static_assert(TextSurface<MockSurface>);
static_assert(TextSurface<MockSurface const> == false);
static_assert(TextSurface<int> == false);
static_assert(parse_color(u8"#aB39") == Color{170, 187, 51, 153});
static_assert(parse_color(u8"#12345678") == Color{18, 52, 86, 120});
static_assert(parse_color(u8" ReD\t") == Color{255, 0, 0});
static_assert(parse_color(u8"unknown", Color{1, 2, 3, 4}) == Color{1, 2, 3, 4});

[[nodiscard]]
constexpr auto text_ast(U8StringView text) noexcept -> Ast {
    auto result = Ast{};
    result.append_text(text);
    return result;
}

template<typename Node>
[[nodiscard]]
constexpr auto wrap(U8StringView text) noexcept -> PlTxtNode {
    return PlTxtNode::emplace<Node>(text_ast(text));
}

} // namespace

TEST_CASE("gui color syntax and deterministic fallbacks") {
    CHECK(parse_color(u8"#abc") == Color{170, 187, 204});
    CHECK(parse_color(u8"#ABCDEF") == Color{171, 205, 239});
    CHECK(parse_color(u8"transparent") == Color{0, 0, 0, 0});
    CHECK(parse_color(u8"GREEN") == Color{0, 128, 0});
    CHECK(parse_color(u8"grey") == parse_color(u8"gray"));
    CHECK(parse_color(u8"orange") == Color{255, 165, 0});
    auto const fallback = Color{11, 22, 33, 44};
    for (auto const value : {u8"", u8"#12", u8"#12345", u8"#ggg", u8"rgb(1,2,3)", u8"missing"}) {
        CHECK(parse_color(U8StringView{value, ::std::char_traits<char8_t>::length(value)}, fallback) == fallback);
    }
}

TEST_CASE("gui joins adjacent Text storage before measuring UTF-8") {
    auto input = U8String{};
    for (::std::size_t index{}; index < Text::capacity() - 1; ++index) {
        input.push_back(u8'a');
    }
    input.append(u8"\U0001F642\u4E2D");
    auto ast = text_ast(input);
    REQUIRE(ast.size() > 1);
    ast.push_back(PlTxtNode::emplace<InvalidUtf8>());
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 2);
    CHECK(surface.valid_utf8);
    CHECK(surface.texts[0].text == input);
    CHECK(surface.texts[1].text == u8"\uFFFD");
    CHECK(surface.measures == 2);
    CHECK(result.line_count == 1);
    CHECK(result.text_runs == 2);
}

TEST_CASE("gui whitespace and explicit breaks advance logical lines") {
    auto ast = text_ast(u8"A");
    ast.push_back(PlTxtNode::emplace<Space>());
    ast.push_back(PlTxtNode::emplace<Tab>());
    ast.push_back(PlTxtNode::emplace<LineBreak>());
    ast.push_back(wrap<Group>(u8"BC"));
    ast.push_back(PlTxtNode::emplace<HtmlBr>());
    ast.push_back(PlTxtNode::emplace<LineBreak>());
    ast.append_text(u8"D");
    auto surface = MockSurface{};
    auto options = RenderOptions{};
    options.origin = {10, 20};
    auto const result = render_ast(ast, surface, options);
    REQUIRE(surface.texts.size() == 5);
    CHECK(surface.texts[0].origin == Point{10, 32});
    CHECK(surface.texts[1].text == u8" ");
    CHECK(surface.texts[2].text == u8"    ");
    CHECK(surface.texts[2].origin.x == 26);
    CHECK(surface.texts[3].origin == Point{10, 48});
    CHECK(surface.texts[4].origin == Point{10, 80});
    CHECK(result.bounds == Rect{{10, 20}, {48, 64}});
    CHECK(result.line_count == 4);
}

TEST_CASE("gui caller-constructed text accepts newlines and tabs") {
    auto const ast = text_ast(u8"a\n\tb\n");
    auto surface = MockSurface{};
    auto options = RenderOptions{};
    options.tab_spaces = 2;
    auto const result = render_ast(ast, surface, options);
    REQUIRE(surface.texts.size() == 3);
    CHECK(surface.texts[1].text == u8"  ");
    CHECK(surface.texts[2].origin == Point{16, 28});
    CHECK(result.line_count == 2);
    CHECK(result.bounds.size.height == 32);
}

TEST_CASE("gui nested styles inherit and restore across groups and siblings") {
    auto bold = Ast{};
    bold.push_back(wrap<UnityI>(u8"BI"));
    auto colored = Ast{};
    colored.push_back(PlTxtNode::emplace<UnityB>(::std::move(bold)));
    colored.append_text(u8"R");
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<UnityColor>(::std::move(colored), U8String{u8"red"}));
    ast.push_back(PlTxtNode::emplace<UnityColor>(text_ast(u8"N"), U8String{u8"unknown"}));
    auto options = RenderOptions{};
    options.style.foreground = {1, 2, 3};
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface, options);
    REQUIRE(surface.texts.size() == 3);
    CHECK(surface.texts[0].bold);
    CHECK(surface.texts[0].italic);
    CHECK(surface.texts[0].foreground == Color{255, 0, 0});
    CHECK_FALSE(surface.texts[1].bold);
    CHECK_FALSE(surface.texts[1].italic);
    CHECK(surface.texts[1].foreground == Color{255, 0, 0});
    CHECK(surface.texts[2].foreground == options.style.foreground);
    CHECK(result.line_count == 1);
}

TEST_CASE("gui links carry semantic URLs and highlights precede glyph drawing") {
    auto highlighted = Ast{};
    highlighted.push_back(wrap<HtmlMark>(u8"link"));
    auto url = Url::try_init(u8"https://example.com/?a=1&b=2");
    REQUIRE(url.has_value());
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<HtmlA>(::std::move(highlighted), ::std::move(url.value()), false));
    ast.append_text(u8"tail");
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 2);
    CHECK(surface.texts[0].link == u8"https://example.com/?a=1&b=2");
    CHECK(surface.texts[0].underline);
    CHECK(surface.texts[0].foreground == RenderOptions{}.link_color);
    CHECK(surface.texts[1].link.is_empty());
    CHECK_FALSE(surface.texts[1].underline);
    REQUIRE(surface.rectangles.size() == 1);
    CHECK(surface.rectangles[0].rect == Rect{{0, 0}, {32, 16}});
    CHECK(surface.rectangles[0].color == Color{255, 255, 0});
    REQUIRE(surface.lines.size() == 1);
    CHECK(surface.lines[0].from == Point{0, 14});
    CHECK(surface.lines[0].to == Point{32, 14});
    REQUIRE(surface.operations.size() == 4);
    CHECK(surface.operations[0] == Operation::rect);
    CHECK(surface.operations[1] == Operation::text);
    CHECK(surface.operations[2] == Operation::line);
    CHECK(result.text_runs == 2);
}

TEST_CASE("gui HTML and Markdown emphasis code and decorations") {
    auto ast = Ast{};
    ast.push_back(wrap<HtmlStrong>(u8"strong"));
    ast.push_back(wrap<HtmlEm>(u8"em"));
    ast.push_back(wrap<HtmlU>(u8"u"));
    ast.push_back(wrap<HtmlS>(u8"s"));
    ast.push_back(wrap<HtmlDel>(u8"del"));
    ast.push_back(wrap<MdSingleEmphasisAsterisk>(u8"i"));
    ast.push_back(wrap<MdDoubleEmphasisUnderscore>(u8"b"));
    ast.push_back(wrap<MdTripleEmphasisAsterisk>(u8"bi"));
    ast.push_back(wrap<MdCodeSpan1Backtick>(u8"code1"));
    ast.push_back(wrap<MdCodeSpan2Backtick>(u8"code2"));
    ast.push_back(wrap<MdCodeSpan3Backtick>(u8"code3"));
    ast.push_back(wrap<HtmlCode>(u8"code4"));
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 12);
    CHECK(surface.texts[0].bold);
    CHECK(surface.texts[1].italic);
    CHECK(surface.texts[2].underline);
    CHECK(surface.texts[3].strikethrough);
    CHECK(surface.texts[4].strikethrough);
    CHECK(surface.texts[5].italic);
    CHECK(surface.texts[6].bold);
    CHECK(surface.texts[7].bold);
    CHECK(surface.texts[7].italic);
    CHECK(surface.lines.size() == 3);
    REQUIRE(surface.rectangles.size() == 4);
    for (::std::size_t index{8}; index < 12; ++index) {
        CHECK(surface.texts[index].family == u8"monospace");
        CHECK(surface.rectangles[index - 8].color == RenderOptions{}.code_background);
    }
    CHECK(result.line_count == 1);
}

TEST_CASE("gui span size and script shifts share a measured line baseline") {
    auto ast = text_ast(u8"base");
    ast.push_back(wrap<HtmlSup>(u8"sup"));
    ast.push_back(wrap<HtmlSub>(u8"sub"));
    ast.push_back(PlTxtNode::emplace<HtmlSpan>(text_ast(u8"span"), U8String{u8"#00f"}, FontSize{200, Unit::percent},
                                               ::pltxt2htm::container::nullopt));
    ast.push_back(PlTxtNode::emplace<UnityVoffset>(text_ast(u8"offset"), ValueWithUnit<::std::ptrdiff_t>{2, Unit::px}));
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 5);
    CHECK(surface.texts[0].origin.y == 24);
    CHECK(surface.texts[1].size == 12);
    CHECK(surface.texts[1].origin.y == doctest::Approx(18.4));
    CHECK(surface.texts[2].origin.y == doctest::Approx(27.2));
    CHECK(surface.texts[3].size == 32);
    CHECK(surface.texts[3].foreground == Color{0, 0, 255});
    CHECK(surface.texts[4].origin.y == 22);
    CHECK(result.bounds.size.height == 32);
}

TEST_CASE("gui relative sizes saturate and zero-sized runs stay inert") {
    auto nested = Ast{};
    nested.push_back(PlTxtNode::emplace<UnitySize>(text_ast(u8"large"), FontSize{1000000, Unit::em}));
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<UnitySize>(::std::move(nested), FontSize{2, Unit::em}));
    ast.push_back(PlTxtNode::emplace<UnitySize>(text_ast(u8"hidden"), FontSize{}));
    auto hidden_items = Ast{};
    hidden_items.push_back(wrap<ListLi>(u8"hidden item"));
    auto hidden_list = Ast{};
    hidden_list.push_back(PlTxtNode::emplace<ListUl>(::std::move(hidden_items)));
    ast.push_back(PlTxtNode::emplace<UnitySize>(::std::move(hidden_list), FontSize{}));
    ast.append_text(u8"normal");
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 2);
    CHECK(surface.texts[0].size == FontSize::max_value);
    CHECK(surface.texts[1].size == 16);
    CHECK(surface.texts[1].origin.x == 0);
    CHECK(result.text_runs == 2);
}

TEST_CASE("gui margin and alignment scopes restore the enclosing layout") {
    auto aligned = Ast{};
    aligned.push_back(PlTxtNode::emplace<UnityAlign>(text_ast(u8"AB"), TextAlign::right));
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<UnityMargin>(::std::move(aligned), ValueWithUnit<::std::size_t>{5, Unit::percent},
                                                  ValueWithUnit<::std::size_t>{20, Unit::px}));
    ast.append_text(u8"C");
    auto options = RenderOptions{};
    options.origin = {10, 5};
    options.max_width = 200;
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface, options);
    REQUIRE(surface.texts.size() == 2);
    CHECK(surface.texts[0].origin == Point{174, 17});
    CHECK(surface.texts[1].origin == Point{10, 33});
    CHECK(result.bounds.size == Size{180, 32});

    auto centered = MockSurface{};
    options.align = TextAlign::center;
    auto const centered_result = render_ast(text_ast(u8"AB"), centered, options);
    REQUIRE(centered.texts.size() == 1);
    CHECK(centered.texts[0].origin.x == 102);
    CHECK(centered_result.line_count == 1);
}

TEST_CASE("gui headings paragraphs divs and semantic containers recurse") {
    auto ast = Ast{};
    ast.push_back(wrap<HtmlH1>(u8"h1"));
    ast.push_back(wrap<HtmlH2>(u8"h2"));
    ast.push_back(wrap<HtmlH3>(u8"h3"));
    ast.push_back(wrap<HtmlH4>(u8"h4"));
    ast.push_back(wrap<HtmlH5>(u8"h5"));
    ast.push_back(wrap<HtmlH6>(u8"h6"));
    ast.push_back(wrap<HtmlP>(u8"paragraph"));
    ast.push_back(PlTxtNode::emplace<HtmlDiv>(text_ast(u8"div"), ValueWithUnit<::std::size_t>{8, Unit::px},
                                              ::pltxt2htm::container::nullopt));
    ast.push_back(PlTxtNode::emplace<PlInternal>(text_ast(u8"semantic"), U8String{u8"value"}));
    ast.push_back(wrap<MdLatexInline>(u8"math"));
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 10);
    constexpr double sizes[]{32, 24, 18.72, 16, 13.28, 10.72};
    for (::std::size_t index{}; index < 6; ++index) {
        CHECK(surface.texts[index].bold);
        CHECK(surface.texts[index].size == doctest::Approx(sizes[index]));
    }
    CHECK(surface.texts[6].size == 16);
    CHECK_FALSE(surface.texts[6].bold);
    CHECK(surface.texts[7].origin.x == 8);
    CHECK(surface.texts[8].text == u8"semantic");
    CHECK(surface.texts[9].text == u8"math");
    CHECK(result.line_count == 9);
}

TEST_CASE("gui nested lists preserve numbering and continuation indentation") {
    auto nested_items = Ast{};
    nested_items.push_back(wrap<ListLi>(u8"nested"));
    auto first = text_ast(u8"one");
    first.push_back(PlTxtNode::emplace<ListUl>(::std::move(nested_items)));
    first.append_text(u8"tail");
    auto items = Ast{};
    items.push_back(PlTxtNode::emplace<ListLi>(::std::move(first)));
    items.push_back(wrap<ListLi>(u8"two"));
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<ListOl>(::std::move(items), 9));
    ast.push_back(PlTxtNode::emplace<ListLiCheckbox>(text_ast(u8"done"), true));
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 9);
    CHECK(surface.texts[0].text == u8"9.");
    CHECK(surface.texts[1].origin == Point{24, 12});
    CHECK(surface.texts[2].text == u8"\u2022");
    CHECK(surface.texts[2].origin == Point{24, 28});
    CHECK(surface.texts[3].origin == Point{48, 28});
    CHECK(surface.texts[4].text == u8"tail");
    CHECK(surface.texts[4].origin == Point{24, 44});
    CHECK(surface.texts[5].text == u8"10.");
    CHECK(surface.texts[6].origin == Point{28, 60});
    CHECK(surface.texts[7].text == u8"[x]");
    CHECK(surface.texts[8].text == u8"done");
    CHECK(result.line_count == 5);
}

TEST_CASE("gui parser-produced nested list containers retain their parent indentation") {
    for (auto const input : {U8StringView{u8"- parent\n  - child\n- sibling"},
                             U8StringView{u8"<ul><li>parent<ul><li>child</li></ul></li><li>sibling</li></ul>"}}) {
        auto const ast = parse_pltxt(input);
        auto surface = MockSurface{};
        auto const result = render_ast(ast, surface);
        REQUIRE(surface.texts.size() == 6);
        CHECK(surface.texts[0].origin == Point{0, 12});
        CHECK(surface.texts[1].origin == Point{24, 12});
        CHECK(surface.texts[2].origin == Point{24, 28});
        CHECK(surface.texts[3].origin == Point{48, 28});
        CHECK(surface.texts[4].origin == Point{0, 44});
        CHECK(surface.texts[5].origin == Point{24, 44});
        CHECK(result.line_count == 3);
    }
}

TEST_CASE("gui list markers share the first paragraph line") {
    auto paragraphs = Ast{};
    paragraphs.push_back(wrap<HtmlP>(u8"first"));
    paragraphs.push_back(wrap<HtmlP>(u8"second"));
    auto items = Ast{};
    items.push_back(PlTxtNode::emplace<ListLi>(::std::move(paragraphs)));
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<ListUl>(::std::move(items)));
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface);
    REQUIRE(surface.texts.size() == 3);
    CHECK(surface.texts[0].origin == Point{0, 12});
    CHECK(surface.texts[1].origin == Point{24, 12});
    CHECK(surface.texts[2].origin == Point{24, 28});
    CHECK(result.line_count == 2);
}

TEST_CASE("gui renders parser-produced paragraphs links code and lists") {
    auto const ast = parse_pltxt(
        u8"<p style=\"text-align:right\"><b>bold</b><br><mark>marked</mark></p>\n"
        u8"<ul><li><i>item</i></li></ul>\n"
        u8"[link](https://example.com/) `code`");
    auto options = RenderOptions{};
    options.max_width = 160;
    auto surface = MockSurface{};
    auto const result = render_ast(ast, surface, options);
    auto bold_found = false;
    auto item_found = false;
    auto link_found = false;
    auto code_found = false;
    for (auto const& call : surface.texts) {
        if (call.text == u8"bold") {
            bold_found = call.bold && call.origin.x == 128;
        }
        if (call.text == u8"item") {
            item_found = call.italic && call.origin.x == 24;
        }
        if (call.text == u8"link") {
            link_found = call.link == u8"https://example.com/" && call.underline;
        }
        if (call.text == u8"code") {
            code_found = call.family == u8"monospace";
        }
    }
    CHECK(bold_found);
    CHECK(item_found);
    CHECK(link_found);
    CHECK(code_found);
    CHECK(surface.rectangles.size() == 2);
    CHECK(surface.valid_utf8);
    CHECK(result.line_count >= 4);
}

TEST_CASE("gui empty AST and horizontal rules have deterministic bounds") {
    auto surface = MockSurface{};
    auto const empty = render_ast(Ast{}, surface);
    CHECK(empty.bounds == Rect{});
    CHECK(empty.line_count == 0);
    CHECK(surface.measures == 0);
    auto ast = Ast{};
    ast.push_back(PlTxtNode::emplace<HtmlHr>());
    auto options = RenderOptions{};
    options.max_width = 80;
    auto const result = render_ast(ast, surface, options);
    REQUIRE(surface.lines.size() == 1);
    CHECK(surface.lines[0].from == Point{0, 8});
    CHECK(surface.lines[0].to == Point{80, 8});
    CHECK(result.bounds.size == Size{80, 16});
    CHECK(result.line_count == 1);
    CHECK(result.text_runs == 0);
}
