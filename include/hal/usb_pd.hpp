#pragma once

/// @defgroup usb_pd USB PD
/// USB Type-C and Power Delivery, sink side: what the cable offers, and
/// asking a PD source for a voltage. UCPD (G0, G4, L5, U5, H5, H7R/S, N6) or a PD chip
/// (FUSB302, STUSB4500) implements it.
///
/// @code
/// struct pd {                                           // stm32hal: UCPD
///   static auto offer() -> hal::type_c_current;         // from CC, before PD
///   static auto request(hal::millivolts, std::uint16_t milliamps, hal::milliseconds)
///     -> hal::result<>;                                 // Error::denied: not offered
/// };
/// @endcode
///
/// shortcut: sink only, fixed supplies; source role and PPS when a board
/// supplies power.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup usb_pd
/// @{

/// What the source advertises on CC.
enum class type_c_current : std::uint8_t {
  none,     ///< Nothing attached.
  usb,      ///< Default USB power (500/900 mA).
  amps_1_5, ///< 1.5 A at 5 V.
  amps_3_0, ///< 3 A at 5 V.
};

/// A sink port: `offer()` and `request(voltage, current, t)`.
/// @tparam T the port type.
template <typename T>
concept pd_sink = requires(T const &p, millivolts v, std::uint16_t ma, milliseconds t) {
  { p.offer() } -> std::same_as<type_c_current>;
  { p.request(v, ma, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal
