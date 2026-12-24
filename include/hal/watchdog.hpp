#pragma once

/// @defgroup watchdog Watchdogs
/// Watchdog interface: once started it resets the chip unless kicked in time;
/// it cannot be stopped. The platform watchdog implements:
///
/// @code
/// template <auto G, hal::watchdog_config C>
/// struct iwdg {                       // stm32hal (also wwdg)
///   static void start();              // timeout from C, then running
///   static void kick();               // restart the countdown
/// };
/// auto hal::reset_cause() -> hal::ResetCause;   // stm32hal: read and clear
/// @endcode
///
/// A windowed watchdog (WWDG) also resets on a kick earlier than C.window.
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup watchdog
/// @{

/// Watchdog settings.
struct watchdog_config {
  milliseconds timeout =
    1000U * mp_units::si::milli<mp_units::si::second>; ///< Reset unless kicked
                                                       ///< within this.
  milliseconds window =
    0U * mp_units::si::milli<mp_units::si::second>; ///< Earliest kick (windowed
                                                    ///< watchdogs only); 0: any
                                                    ///< time.
};

/// What reset the chip last, from the platform's reset flags.
enum class ResetCause : std::uint8_t {
  power_on,
  pin, ///< the reset button
  software,
  iwdg,
  wwdg,
  low_power,
};

/// A watchdog: `start()`, then `kick()` within the timeout, forever.
/// @tparam T the watchdog type.
template <typename T>
concept watchdog = requires(T const &w) {
  { w.start() } -> std::same_as<void>;
  { w.kick() } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal
