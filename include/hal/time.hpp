#pragma once

/// @defgroup time Time
/// Time interface: a platform clock gives now(), a monotonic millisecond count
/// that wraps (uint32_t: about 49 days), and gets delay() and deadline() from
/// clock_base.
///
/// @code
/// struct clock : hal::clock_base {      // stm32hal: SysTick
///   static auto now() -> hal::milliseconds;
/// };
/// hal::clock{}.delay(500 * ms);        // using namespace hal::units
/// auto const expired = hal::clock{}.deadline(10 * ms);
/// while (not ready()) { if (expired()) return std::unexpected(hal::Error::timeout); }
/// @endcode
#include <hal/units.hpp>

#include <mp-units/systems/si.h>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup time
/// @{

/// A duration or time point in whole milliseconds (uint32_t: wraps after
/// about 49 days). Every timeout in the hal is one.
using milliseconds =
  mp_units::quantity<mp_units::si::milli<mp_units::si::second>, std::uint32_t>;

/// A platform clock: `now()` gives a monotonic millisecond count.
/// @tparam T the clock type.
template <typename T>
concept monotonic_clock = requires(T const &c) {
  { c.now() } -> std::same_as<milliseconds>;
};

/// Adds deadline() and delay() to a platform clock (a monotonic_clock that
/// derives from it).
struct clock_base {
  /// A callable that turns true once d has passed. Unsigned subtraction keeps
  /// the elapsed time right across the wrap.
  /// @param self the platform object (deducing this).
  /// @param d how long from now.
  /// @return a callable `bool()`: true once d has passed.
  [[nodiscard]] auto deadline(this monotonic_clock auto const &self,
                              milliseconds d) {
    return [clk = self, start = self.now(), d] { return clk.now() - start >= d; };
  }

  /// Busy-waits until d has passed.
  /// @param self the platform object (deducing this).
  /// @param d how long.
  void delay(this monotonic_clock auto const &self, milliseconds d) {
    auto const expired = self.deadline(d);
    while (not expired()) {}
  }
};

/// @}
} // namespace erworks::hal
