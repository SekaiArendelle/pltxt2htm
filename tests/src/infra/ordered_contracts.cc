#include <string_view>

#include <pltxt2htm/container/map.hh>
#include <pltxt2htm/container/set.hh>

int main(int argc, char** argv) {
    ::pltxt2htm::container::Map<int, int> values{{1, 10}};
    if (argc == 2) {
        ::std::string_view const scenario{argv[1]};
        if (scenario == "missing-key") {
            values[2] = 20;
            return 0;
        }
        if (scenario == "missing-const-key") {
            auto const& const_values = values;
            [[maybe_unused]] auto const value = const_values[2];
            return 0;
        }
        if (scenario == "map-foreign-iterator") {
            ::pltxt2htm::container::Map<int, int> other{{2, 20}};
            values.erase(other.begin());
            return 0;
        }
        ::pltxt2htm::container::Set<int> keys{1};
        ::pltxt2htm::container::Set<int> other{2};
        if (scenario == "set-foreign-iterator") {
            keys.erase(other.begin());
            return 0;
        }
        if (scenario == "set-foreign-empty-range") {
            keys.erase(other.end(), other.end());
            return 0;
        }
        if (scenario == "set-foreign-range-first") {
            keys.erase(other.begin(), keys.end());
            return 0;
        }
        if (scenario == "set-foreign-range-last") {
            keys.erase(keys.begin(), other.end());
            return 0;
        }
        if (scenario == "set-iterator-after-swap") {
            auto const saved = keys.begin();
            keys.swap(other);
            keys.erase(saved);
            return 0;
        }
        return 2;
    }
    values[1] = 11;
    auto const& const_values = values;
    ::pltxt2htm::container::Set<int> keys{1};
    return const_values[1] == 11 && values.size() == 1 && keys.contains(1) ? 0 : 1;
}
