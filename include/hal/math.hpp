#pragma once

/// @defgroup math Math
/// Math accelerators (G4, H5, H7, U5): CORDIC for trigonometry and roots, FMAC
/// for FIR/IIR filters. Values are q1.31 fixed point (-1 to 1); angles are
/// q1.31 of pi (1.0 = 180 degrees).
///
/// @code
/// struct cordic { // stm32hal: CORDIC
///   static auto sin_cos(std::int32_t angle) -> std::array<std::int32_t, 2>;
///   static auto atan2(std::int32_t y, std::int32_t x) -> std::int32_t;
///   static auto sqrt(std::int32_t v) -> std::int32_t;
/// };
///
/// struct fir { // stm32hal: FMAC
///   static auto load(std::span<std::int16_t const> taps) -> hal::result<>;
///   static auto run(std::span<std::int16_t const> in,
///                   std::span<std::int16_t>       out,
///                   hal::milliseconds) -> hal::result<>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <array>
#include <concepts>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup math
/// @{

/// CORDIC: `sin_cos(angle)`, `atan2(y, x)`, `sqrt(v)`, all q1.31.
/// @tparam T the unit type.
template <typename T>
concept cordic_unit = requires(T const &c, std::int32_t v) {
  { c.sin_cos(v) } -> std::same_as<std::array<std::int32_t, 2>>;
  { c.atan2(v, v) } -> std::same_as<std::int32_t>;
  { c.sqrt(v) } -> std::same_as<std::int32_t>;
};

/// A FIR filter engine, q1.15: `load(taps)`, `run(in, out, t)`.
/// @tparam T the unit type.
template <typename T>
concept filter_unit = requires(T const                      &f,
                               std::span<std::int16_t const> in,
                               std::span<std::int16_t>       out,
                               milliseconds                  t) {
  { f.load(in) } -> std::same_as<result<>>;
  { f.run(in, out, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal
