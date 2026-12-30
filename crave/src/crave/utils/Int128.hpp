#pragma once

#include <cstdint>
#include <limits>

#if defined(__SIZEOF_INT128__) && !defined(CRAVE_FORCE_BOOST_INT128)

namespace crave {

using int128_t = __int128;
using uint128_t = unsigned __int128;

inline uint128_t uint128_max() { return ~static_cast<uint128_t>(0); }

inline uint64_t int128_to_u64(int128_t v) { return static_cast<uint64_t>(v); }

inline uint128_t int128_bitwise_not_mag(int128_t v) {
  return v < 0 ? ~static_cast<uint128_t>(v) : static_cast<uint128_t>(v);
}

}  // namespace crave

#else

#include <boost/multiprecision/cpp_int.hpp>

namespace crave {

using int128_t = boost::multiprecision::int128_t;
using uint128_t = boost::multiprecision::uint128_t;

inline uint128_t uint128_max() { return std::numeric_limits<uint128_t>::max(); }

inline uint64_t int128_to_u64(int128_t v) {
  if (v >= 0) return static_cast<uint64_t>(v);
  // Two's-complement low 64 bits of negative v: ~low64(-(v + 1)).
  return ~static_cast<uint64_t>(-(v + 1));
}

inline uint128_t int128_bitwise_not_mag(int128_t v) {
  // Two's-complement ~v == -(v + 1) for v < 0.
  return v < 0 ? static_cast<uint128_t>(-(v + 1)) : static_cast<uint128_t>(v);
}

}  // namespace crave

#endif
