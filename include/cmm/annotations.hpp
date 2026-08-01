#ifndef CALLMEMAYBE_ANNOTATIONS_HPP
#define CALLMEMAYBE_ANNOTATIONS_HPP

#include <meta>

namespace cmm {

struct reflectable_t {
    friend constexpr bool operator==(reflectable_t, reflectable_t) = default;
};

// Tag members with [[=cmm::reflectable]] to have them be registered for reflection.
// Otherwise, they will be ignored
inline constexpr reflectable_t reflectable{};

consteval bool is_reflectable(std::meta::info entity) {
#if defined(__clang__)
    // P3394's current API spelling, implemented by Clang/P2996.
    return !std::meta::annotations_of(entity, ^^reflectable_t).empty();
#else
    // GCC 16's experimental implementation currently uses this spelling.
    return !std::meta::annotations_of_with_type(entity, ^^reflectable_t).empty();
#endif
}

} // namespace cmm

#endif // CALLMEMAYBE_ANNOTATIONS_HPP
