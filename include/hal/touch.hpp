#pragma once

/// @defgroup touch Touch
/// Capacitive touch interface: one key (electrode) measured by charge
/// transfer. The count falls when a finger is on the key; the app keeps the
/// baseline and threshold, as both depend on the pad and the sampling cap.
///
/// @code
/// template <auto G, unsigned Group, unsigned SamplingIo, unsigned ChannelIo>
/// struct touch_key {                                  // stm32hal: TSC
///   static void init();
///   // One acquisition; Error::bus when the max count was reached
///   // (no sampling cap?), Error::timeout when it never ended.
///   static auto acquire(hal::milliseconds) -> hal::result<std::uint16_t>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup touch
/// @{

/// A touch key: `init()` and `acquire(timeout)`, the count (lower when
/// touched).
/// @tparam T the key type.
template <typename T>
concept touch_sensor = requires(T const &k, milliseconds t) {
  { k.init() } -> std::same_as<void>;
  { k.acquire(t) } -> std::same_as<result<std::uint16_t>>;
};

/// @}
} // namespace erworks::hal
