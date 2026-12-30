#include <benchmark/benchmark.h>
#include <pltxt2htm/format/format.hh>
#include <cstdint>
#include <limits>

namespace {

template<typename T, ::std::size_t N>
void measure_append(::benchmark::State& state, T const (&values)[N]) {
    ::pltxt2htm::container::U8String out{};
    bool const reuse = state.range(0) != 0;
    if (reuse) {
        out.reserve(384);
    }
    ::std::size_t index{};
    for (auto _ : state) {
        auto value = values[index];
        index = (index + 1) % N;
        ::benchmark::DoNotOptimize(value);
        if (reuse) {
            out.clear();
        }
        else {
            out = ::pltxt2htm::container::U8String{};
        }
        ::pltxt2htm::format::append_decimal(out, value);
        ::benchmark::DoNotOptimize(out);
        ::benchmark::ClobberMemory();
    }
}

void SmallInteger(::benchmark::State& state) {
    constexpr int values[]{0, 1, -5, 12, 42, -99, 100, 1024};
    measure_append(state, values);
}

void LargeInteger(::benchmark::State& state) {
    constexpr ::std::uint64_t values[]{10000000000ULL, 123456789012345ULL, 10000000000000000000ULL,
                                       ::std::numeric_limits<::std::uint64_t>::max()};
    measure_append(state, values);
}

void FixedPoint(::benchmark::State& state) {
    constexpr double values[]{1.0, 12.5, -0.125, 123.456, 1.0 / 3.0, 0.01, -42.75, 123456789.25};
    measure_append(state, values);
}

void LeadingZeroes(::benchmark::State& state) {
    constexpr double values[]{1e-25, -1.25e-47, 1e-100, ::std::numeric_limits<double>::denorm_min()};
    measure_append(state, values);
}

BENCHMARK(SmallInteger)->ArgName("reuse")->Arg(0)->Arg(1);
BENCHMARK(LargeInteger)->ArgName("reuse")->Arg(0)->Arg(1);
BENCHMARK(FixedPoint)->ArgName("reuse")->Arg(0)->Arg(1);
BENCHMARK(LeadingZeroes)->ArgName("reuse")->Arg(0)->Arg(1);

} // namespace
