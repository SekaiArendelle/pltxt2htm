/**
 * @file url_node_decl.hh
 * @brief Semantic URL AST node declaration.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include "../../container/non_zero.hh"
#include "../../container/optional.hh"
#include "../../container/string.hh"
#include "../../container/string_view.hh"
#include "../../details/ascii.hh"
#include "../../details/literal_string_match.hh"
#include "../../details/parser/character_reference.hh"
#include "../../details/utf8.hh"

namespace pltxt2htm {

namespace details {

/**
 * @brief Parse a leading supported scheme and return its length.
 * @return The scheme length, or nullopt when no supported scheme starts the input.
 */
[[nodiscard]]
constexpr auto try_parse_url_scheme(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<::pltxt2htm::container::NonZeroUsize> {
    if (::pltxt2htm::details::is_prefix_match<u8"http">(value) == false) {
        return ::pltxt2htm::container::nullopt;
    }
    auto const after_http = value.subview(4);
    if (::pltxt2htm::details::is_prefix_match<u8"://">(after_http)) {
        return ::pltxt2htm::container::NonZeroUsize::from(7);
    }
    if (::pltxt2htm::details::is_prefix_match<u8"s://">(after_http)) {
        return ::pltxt2htm::container::NonZeroUsize::from(8);
    }
    return ::pltxt2htm::container::nullopt;
}

} // namespace details

struct UrlTryParseResult;

/**
 * @brief URL node
 * @details Represents a semantic URL value stored independently of any backend's escaping syntax.
 */
class Url {
    ::pltxt2htm::container::U8String url_str;

    /**
     * @brief Construct from a validated and encoded URL.
     */
    constexpr explicit Url(::pltxt2htm::container::U8String&& url) noexcept
        : url_str(::std::move(url)) {
    }

    /**
     * @brief Check the supported top-level domains for URL parsing.
     * @details The list is intentionally limited to common public suffixes.
     */
    [[nodiscard]]
    static constexpr auto has_allowed_tld(::pltxt2htm::container::U8StringView domain) noexcept -> bool {
        // Legacy gTLDs.
        return domain.ends_with(u8".com") || domain.ends_with(u8".net") || domain.ends_with(u8".org") ||
               domain.ends_with(u8".edu") || domain.ends_with(u8".gov") || domain.ends_with(u8".info") ||
               domain.ends_with(u8".biz") || domain.ends_with(u8".name") || domain.ends_with(u8".mobi") ||
               domain.ends_with(u8".pro") ||
               // Popular newer gTLDs.
               domain.ends_with(u8".xyz") || domain.ends_with(u8".top") || domain.ends_with(u8".site") ||
               domain.ends_with(u8".online") || domain.ends_with(u8".store") || domain.ends_with(u8".tech") ||
               domain.ends_with(u8".club") || domain.ends_with(u8".live") || domain.ends_with(u8".link") ||
               domain.ends_with(u8".app") || domain.ends_with(u8".dev") || domain.ends_with(u8".page") ||
               domain.ends_with(u8".blog") ||
               // Frequently used ccTLDs (East Asia first, then the rest of the world).
               domain.ends_with(u8".cn") || domain.ends_with(u8".jp") || domain.ends_with(u8".kr") ||
               domain.ends_with(u8".hk") || domain.ends_with(u8".tw") || domain.ends_with(u8".sg") ||
               domain.ends_with(u8".in") || domain.ends_with(u8".io") || domain.ends_with(u8".ai") ||
               domain.ends_with(u8".us") || domain.ends_with(u8".uk") || domain.ends_with(u8".ca") ||
               domain.ends_with(u8".mx") || domain.ends_with(u8".br") || domain.ends_with(u8".au") ||
               domain.ends_with(u8".nz") || domain.ends_with(u8".de") || domain.ends_with(u8".fr") ||
               domain.ends_with(u8".it") || domain.ends_with(u8".es") || domain.ends_with(u8".nl") ||
               domain.ends_with(u8".be") || domain.ends_with(u8".at") || domain.ends_with(u8".ch") ||
               domain.ends_with(u8".se") || domain.ends_with(u8".no") || domain.ends_with(u8".dk") ||
               domain.ends_with(u8".fi") || domain.ends_with(u8".pl") || domain.ends_with(u8".pt") ||
               domain.ends_with(u8".cz") || domain.ends_with(u8".ru") || domain.ends_with(u8".eu") ||
               // ccTLDs widely reused outside their home countries (tech community, podcasts, etc.).
               domain.ends_with(u8".co") || domain.ends_with(u8".me") || domain.ends_with(u8".cc") ||
               domain.ends_with(u8".tv") || domain.ends_with(u8".sh") || domain.ends_with(u8".gg") ||
               domain.ends_with(u8".so") || domain.ends_with(u8".to") || domain.ends_with(u8".fm") ||
               domain.ends_with(u8".li") || domain.ends_with(u8".ly") || domain.ends_with(u8".is") ||
               domain.ends_with(u8".im") || domain.ends_with(u8".la");
    }

    /**
     * @brief Parse a domain at the start of the view.
     * @return The domain length, or nullopt if a label or top-level domain is invalid.
     */
    [[nodiscard]]
    static constexpr auto try_parse_domain(::pltxt2htm::container::U8StringView pltext) noexcept
        -> ::pltxt2htm::container::Optional<::pltxt2htm::container::NonZeroUsize> {
        ::std::size_t const pltext_size{pltext.size()};
        ::std::size_t current_index{};
        bool label_has_char{};
        bool label_ended_with_hyphen{};
        while (current_index < pltext_size) {
            auto const chr = pltext[current_index];
            if (::pltxt2htm::details::is_ascii_alpha(chr) || ::pltxt2htm::details::is_ascii_digit(chr)) {
                label_has_char = true;
                label_ended_with_hyphen = false;
            }
            else if (chr == u8'-') {
                if (label_has_char == false) {
                    return ::pltxt2htm::container::nullopt;
                }
                label_ended_with_hyphen = true;
            }
            else if (chr == u8'.') {
                if (label_has_char == false || label_ended_with_hyphen) {
                    return ::pltxt2htm::container::nullopt;
                }
                label_has_char = false;
                label_ended_with_hyphen = false;
            }
            else {
                break;
            }
            ++current_index;
        }

        if (label_has_char == false || label_ended_with_hyphen) {
            return ::pltxt2htm::container::nullopt;
        }
        auto const domain = pltext.subview(0, current_index);
        if (Url::has_allowed_tld(domain) == false) {
            return ::pltxt2htm::container::nullopt;
        }
        return ::pltxt2htm::container::NonZeroUsize::from(current_index);
    }

    /**
     * @brief Parse a port at the start of the view.
     * @return The port length, or nullopt if the port or its following delimiter is invalid.
     */
    [[nodiscard]]
    static constexpr auto try_parse_port(::pltxt2htm::container::U8StringView pltext) noexcept
        -> ::pltxt2htm::container::Optional<::pltxt2htm::container::NonZeroUsize> {
        ::std::size_t const pltext_size{pltext.size()};
        ::std::uint_least32_t port{};
        ::std::size_t current_index{};
        ::std::size_t port_size{};
        while (current_index < pltext_size) {
            auto const chr = pltext[current_index];
            if (::pltxt2htm::details::is_ascii_digit(chr) == false) {
                break;
            }
            port = port * 10 + static_cast<::std::uint_least32_t>(chr - u8'0');
            ++current_index;
            ++port_size;
            if (port_size > 5) {
                return ::pltxt2htm::container::nullopt;
            }
        }
        if (port_size == 0 || port > 65535) {
            return ::pltxt2htm::container::nullopt;
        }
        if (current_index < pltext_size) {
            auto const next_chr = pltext[current_index];
            if (next_chr != u8'/' && next_chr != u8'?' && next_chr != u8'#') {
                return ::pltxt2htm::container::nullopt;
            }
        }
        return ::pltxt2htm::container::NonZeroUsize::from(current_index);
    }

    static constexpr void append_percent_encoded_byte(::pltxt2htm::container::U8String& result, char8_t byte) noexcept {
        result.push_back(u8'%');
        auto const hi = static_cast<unsigned>(byte) >> 4;
        auto const lo = static_cast<unsigned>(byte) & 0x0F;
        result.push_back(static_cast<char8_t>(hi < 10 ? u8'0' + hi : u8'A' + (hi - 10)));
        result.push_back(static_cast<char8_t>(lo < 10 ? u8'0' + lo : u8'A' + (lo - 10)));
    }

    static constexpr void append_code_point(::pltxt2htm::container::U8String& result, char32_t code_point) noexcept {
        if (code_point < char32_t{0x80}) {
            auto const chr = static_cast<char8_t>(code_point);
            if (chr < u8'!' || chr > u8'~' || chr == u8'\'' || chr == u8'<' || chr == u8'>' || chr == u8'"') {
                Url::append_percent_encoded_byte(result, chr);
            }
            else {
                result.push_back(chr);
            }
            return;
        }

        auto const encoded = ::pltxt2htm::details::encode_utf8_code_point(code_point);
        for (::std::size_t index{}; index < encoded.size; ++index) {
            Url::append_percent_encoded_byte(result, encoded.code_units[index]);
        }
    }

public:
    /**
     * @brief Parse a URL prefix whose path stops before non-ASCII bytes.
     * @details A port must be followed by '/', '?', '#', or the end of the view.
     * @return The parsed URL, or nullopt if no URL starts the input.
     */
    [[nodiscard]]
    static constexpr auto try_parse_ascii(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<UrlTryParseResult>;

    /**
     * @brief Parse a URL prefix whose path accepts non-ASCII bytes.
     * @details A port must be followed by '/', '?', '#', or the end of the view.
     * @return The parsed URL, or nullopt if no URL starts the input.
     */
    [[nodiscard]]
    static constexpr auto try_parse_unicode(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<UrlTryParseResult>;

    /**
     * @brief Parse an entire URL whose path stops before non-ASCII bytes.
     * @details Equivalent to `try_parse_ascii` when the whole input is consumed.
     * @return The URL on a complete match, or nullopt otherwise.
     */
    [[nodiscard]]
    static constexpr auto try_init_ascii(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<Url>;

    /**
     * @brief Parse an entire URL whose path accepts non-ASCII bytes.
     * @details Equivalent to `try_parse_unicode` when the whole input is consumed.
     * @return The URL on a complete match, or nullopt otherwise.
     */
    [[nodiscard]]
    static constexpr auto try_init_unicode(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<Url>;

    constexpr Url(Url const&) noexcept = default;
    constexpr Url(Url&&) noexcept = default;
    constexpr ~Url() noexcept = default;
    constexpr auto operator=(Url const&) noexcept -> Url& = default;
    constexpr auto operator=(this Url& self, Url&&) noexcept -> Url& = default;

    [[nodiscard]]
    constexpr auto operator==(this Url const&, Url const&) noexcept -> bool = default;

    [[nodiscard]]
    constexpr auto as_string(this Url const& self) noexcept -> ::pltxt2htm::container::U8String const& {
        return self.url_str;
    }
};

struct UrlTryParseResult {
    ::std::size_t advance_count;
    Url url;
};

constexpr auto Url::try_parse_ascii(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<UrlTryParseResult> {
    auto const opt_scheme_length = ::pltxt2htm::details::try_parse_url_scheme(value);
    auto const scheme_length = opt_scheme_length.has_value() ? opt_scheme_length.value().get() : ::std::size_t{};
    auto const authority = value.subview(scheme_length);
    auto const domain_length = Url::try_parse_domain(authority);
    if (domain_length.has_value() == false) {
        return ::pltxt2htm::container::nullopt;
    }

    auto authority_length = domain_length.value().get();
    auto const after_domain = authority.subview(authority_length);
    if (after_domain.is_empty() == false && after_domain[0] == u8':') {
        auto const port_length = Url::try_parse_port(after_domain.subview(1));
        if (port_length.has_value() == false) {
            return ::pltxt2htm::container::nullopt;
        }
        authority_length += 1 + port_length.value().get();
    }

    auto const prefix_length = scheme_length + authority_length;
    ::pltxt2htm::container::U8String result{};
    result.reserve(prefix_length);
    result.append(value.data(), prefix_length);

    auto const path = value.subview(prefix_length);
    ::std::size_t path_length{};
    if (path.is_empty() == false) {
        auto const first = path[0];
        if (first == u8'/' || first == u8'?' || first == u8'#') {
            while (path_length < path.size()) {
                auto const chr = path[path_length];
                if (chr < u8'!' || chr == u8'<' || chr == u8'>' || chr == u8'"' || chr > u8'~') {
                    break;
                }
                if (chr == u8'&') {
                    auto const reference =
                        ::pltxt2htm::details::try_decode_character_reference(path.subview(path_length));
                    if (reference.has_value()) {
                        auto const& decoded = reference.value();
                        Url::append_code_point(result, decoded.first_code_point);
                        if (decoded.has_second_code_point()) {
                            Url::append_code_point(result, decoded.second_code_point);
                        }
                        path_length += decoded.consumed_size;
                        continue;
                    }
                }
                if (chr == u8'\'') {
                    Url::append_percent_encoded_byte(result, chr);
                }
                else {
                    result.push_back(chr);
                }
                ++path_length;
            }
        }
    }
    return UrlTryParseResult{.advance_count = prefix_length + path_length, .url = Url{::std::move(result)}};
}

constexpr auto Url::try_parse_unicode(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<UrlTryParseResult> {
    auto const opt_scheme_length = ::pltxt2htm::details::try_parse_url_scheme(value);
    auto const scheme_length = opt_scheme_length.has_value() ? opt_scheme_length.value().get() : ::std::size_t{};
    auto const authority = value.subview(scheme_length);
    auto const domain_length = Url::try_parse_domain(authority);
    if (domain_length.has_value() == false) {
        return ::pltxt2htm::container::nullopt;
    }

    auto authority_length = domain_length.value().get();
    auto const after_domain = authority.subview(authority_length);
    if (after_domain.is_empty() == false && after_domain[0] == u8':') {
        auto const port_length = Url::try_parse_port(after_domain.subview(1));
        if (port_length.has_value() == false) {
            return ::pltxt2htm::container::nullopt;
        }
        authority_length += 1 + port_length.value().get();
    }

    auto const prefix_length = scheme_length + authority_length;
    ::pltxt2htm::container::U8String result{};
    result.reserve(prefix_length);
    result.append(value.data(), prefix_length);

    auto const path = value.subview(prefix_length);
    ::std::size_t path_length{};
    if (path.is_empty() == false) {
        auto const first = path[0];
        if (first == u8'/' || first == u8'?' || first == u8'#') {
            while (path_length < path.size()) {
                auto const chr = path[path_length];
                if (chr < u8'!' || chr == u8'<' || chr == u8'>' || chr == u8'"') {
                    break;
                }
                if (chr == u8'&') {
                    auto const reference =
                        ::pltxt2htm::details::try_decode_character_reference(path.subview(path_length));
                    if (reference.has_value()) {
                        auto const& decoded = reference.value();
                        Url::append_code_point(result, decoded.first_code_point);
                        if (decoded.has_second_code_point()) {
                            Url::append_code_point(result, decoded.second_code_point);
                        }
                        path_length += decoded.consumed_size;
                        continue;
                    }
                }
                if (chr > u8'~' || chr == u8'\'') {
                    Url::append_percent_encoded_byte(result, chr);
                }
                else {
                    result.push_back(chr);
                }
                ++path_length;
            }
        }
    }
    return UrlTryParseResult{.advance_count = prefix_length + path_length, .url = Url{::std::move(result)}};
}

constexpr auto Url::try_init_ascii(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<Url> {
    auto parsed = Url::try_parse_ascii(value);
    if (parsed.has_value() == false || parsed.value().advance_count != value.size()) {
        return ::pltxt2htm::container::nullopt;
    }
    return ::pltxt2htm::container::Optional<Url>{::std::move(parsed.value().url)};
}

constexpr auto Url::try_init_unicode(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<Url> {
    auto parsed = Url::try_parse_unicode(value);
    if (parsed.has_value() == false || parsed.value().advance_count != value.size()) {
        return ::pltxt2htm::container::nullopt;
    }
    return ::pltxt2htm::container::Optional<Url>{::std::move(parsed.value().url)};
}

} // namespace pltxt2htm
