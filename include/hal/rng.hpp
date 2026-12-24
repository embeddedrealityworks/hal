#pragma once

/// @defgroup rng RNG
/// True random number generator interface.
///
/// @code
/// struct rng {                                                    // stm32hal
///   static void init();
///   // Error::bus on a seed or clock error, Error::timeout when none came.
///   static auto next(hal::milliseconds) -> hal::result<std::uint32_t>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup rng
/// @{

/// A random number generator: `init()` and `next(timeout)`.
/// @tparam T the generator type.
template <typename T>
concept random_source = requires(T const &r, milliseconds t) {
  { r.init() } -> std::same_as<void>;
  { r.next(t) } -> std::same_as<result<std::uint32_t>>;
};

/// @}
} // namespace erworks::hal
