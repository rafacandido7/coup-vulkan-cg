#pragma once
#include <cstdint>
#include <cstdlib>

using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

using i8  = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

using f32 = float;
using f64 = double;

#if defined(NDEBUG)
inline constexpr bool kDebug = false;
#else
inline constexpr bool kDebug = true;
#endif

#define COUP_ASSERT(x) do { if (!(x)) std::abort(); } while (0)
