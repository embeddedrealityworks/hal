#pragma once

// Digital to analog converter interface, the same for an on-chip DAC and a
// converter chip on I2C or SPI. The converter implements one primitive and
// names its channels, resolution and full scale; dac_base adds the rest:
//
//   template <auto G, hal::dac_config C>
//   struct dac : hal::dac_base {                      // stm32hal
//     static constexpr unsigned        channels   = 2;
//     static constexpr unsigned        bits       = 12;
//     static constexpr hal::millivolts full_scale = C.vref;
//     auto write(unsigned channel, std::uint16_t code,
//                hal::milliseconds timeout) const -> hal::result<>;
//   };
//   auto r = dac.write_millivolts(0, 1000 * mV, 2 * ms);
//
// full_scale is the voltage of code 2^bits, one past the top code.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <type_traits>

namespace erworks::hal {

template <typename T>
concept dac_device = requires(T const &d, unsigned channel, std::uint16_t code,
                       milliseconds t) {
  { d.write(channel, code, t) } -> std::same_as<result<>>;
  { T::channels } -> std::convertible_to<unsigned>;
  { T::bits } -> std::convertible_to<unsigned>;
  { T::full_scale } -> std::convertible_to<millivolts>;
};

struct dac_base {
  // The nearest code, clamped to the top code.
  auto write_millivolts(this dac_device auto const &self, unsigned channel,
                        millivolts v, milliseconds timeout) -> result<> {
    using T = std::remove_cvref_t<decltype(self)>;
    constexpr std::uint64_t fs = T::full_scale.numerical_value_in(
      mp_units::si::milli<mp_units::si::volt>);
    std::uint64_t const mv =
      v.numerical_value_in(mp_units::si::milli<mp_units::si::volt>);
    auto const code = std::min<std::uint64_t>(
      ((mv << T::bits) + fs / 2) / fs, (1ULL << T::bits) - 1);
    return self.write(channel, static_cast<std::uint16_t>(code), timeout);
  }
};

} // namespace erworks::hal
