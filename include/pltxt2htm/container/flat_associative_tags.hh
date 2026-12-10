/**
 * @file flat_associative_tags.hh
 * @brief Tags shared by flat associative containers.
 */

#pragma once

namespace pltxt2htm::container {

/**
 * @brief Indicates that an input sequence is already strictly sorted and unique.
 */
struct sorted_unique_t {
    explicit constexpr sorted_unique_t() noexcept = default;
};

inline constexpr sorted_unique_t sorted_unique{};

} // namespace pltxt2htm::container
