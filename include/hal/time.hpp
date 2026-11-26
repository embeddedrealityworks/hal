#pragma once

// Time interface: a platform clock gives now(), a monotonic millisecond count
// that wraps (uint32_t: about 49 days), and gets delay() and deadline() from
// clock_base.
//
//   struct clock : hal::clock_base {      // stm32hal: SysTick
//     static auto now() -> hal::milliseconds;
//   };
//   hal::clock{}.delay(500 * ms);        // using namespace hal::units
//   auto const expired = hal::clock{}.deadline(10 * ms);
//   while (not ready()) { if (expired()) return std::unexpected(hal::Error::timeout); }
#include <hal/units.hpp>

#include <mp-units/systems/si.h>

#include <concepts>
#include <cstdint>

namespace erworks::hal {

using milliseconds =
  mp_units::quantity<mp_units::si::milli<mp_units::si::second>, std::uint32_t>;

template <typename T>
concept monotonic_clock = requires(T const &c) {
  { c.now() } -> std::same_as<milliseconds>;
};

struct clock_base {
  // A callable that turns true once d has passed. Unsigned subtraction keeps
  // the elapsed time right across the wrap.
  [[nodiscard]] auto deadline(this monotonic_clock auto const &self,
                              milliseconds d) {
    return [clk = self, start = self.now(), d] { return clk.now() - start >= d; };
  }

  void delay(this monotonic_clock auto const &self, milliseconds d) {
    auto const expired = self.deadline(d);
    while (not expired()) {}
  }
};

} // namespace erworks::hal
