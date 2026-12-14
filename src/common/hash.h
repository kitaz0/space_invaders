#pragma once

#include <memory> // for std::hash, or choose any other header listed here: https://en.cppreference.com/w/cpp/utility/hash
#include <cstdint>

namespace Common {

// https://stackoverflow.com/questions/19195183/how-to-properly-hash-the-custom-struct
template <class T> void hash_combine(std::size_t& s, const T& v) {
    std::hash<T> h;
    s ^= h(v) + 0x9e3779b9 + (s << 6) + (s >> 2);
}
} // namespace Common
