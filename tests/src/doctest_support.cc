#include <doctest_config.hh>

#include <iterator>
#include <limits>
#include <stdexcept>

// Both registrations expand on the same line; __LINE__ alone would collide.
#define PLTXT2HTM_OPTION_CASES \
    TEST_CASE("doctest preserves signed option syntax") { \
        auto const& options = *doctest::getContextOptions(); \
        CHECK(options.rand_seed == 42u); \
        CHECK(options.last == std::numeric_limits<unsigned>::max() - 1u); \
    } \
    TEST_CASE("doctest ignores empty, zero and out-of-range integer options") { \
        auto const& options = *doctest::getContextOptions(); \
        CHECK(options.first == 0u); \
        CHECK(options.abort_after == 0); \
        CHECK(options.subcase_filter_levels == std::numeric_limits<int>::max()); \
    }
PLTXT2HTM_OPTION_CASES
#undef PLTXT2HTM_OPTION_CASES

TEST_CASE("doctest string capacity includes a terminator") {
    CHECK_THROWS_AS(doctest::String("", doctest::String::npos), std::logic_error);
}

int main() {
    char const* const args[]{"doctest_support",
                             "--rand-seed= +42suffix",
                             "--last=-2",
                             "--first=",
                             "--abort-after=999999999999999999999",
                             "--subcase-filter-levels=0"};
    doctest::Context context{std::size(args), args};
    return context.run();
}
