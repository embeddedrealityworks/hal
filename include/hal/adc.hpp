#pragma once

// Analog to digital converter interface, the same for an on-chip ADC and a
// converter chip on I2C or SPI. The converter implements one primitive and
// names its resolution and full scale; adc_base adds the rest:
//
//   template <auto G, hal::adc_config C>
//   struct adc : hal::adc_base {                      // stm32hal
//     static constexpr unsigned          bits       = 12;
//     static constexpr hal::millivolts   full_scale = C.vref;
//     auto convert(unsigned channel, hal::milliseconds timeout) const
//       -> hal::result<std::uint16_t>;                // one conversion
//   };
//   auto v = adc.read_millivolts(0, 2 * ms);          // hal::result<millivolts>
//
// full_scale is the voltage of code 2^bits, one past the top code.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace erworks::hal {

template <typename T>
concept adc_device = requires(T const &a, unsigned channel, milliseconds t) {
  { a.convert(channel, t) } -> std::same_as<result<std::uint16_t>>;
  { T::bits } -> std::convertible_to<unsigned>;
  { T::full_scale } -> std::convertible_to<millivolts>;
};

struct adc_base {
  auto read(this adc_device auto const &self, unsigned channel, milliseconds timeout)
    -> result<std::uint16_t> {
    return self.convert(channel, timeout);
  }

  // Rounded to the nearest millivolt.
  auto read_millivolts(this adc_device auto const &self, unsigned channel,
                       milliseconds timeout) -> result<millivolts> {
    return self.convert(channel, timeout).transform(
      [&](std::uint16_t code) { return self.to_millivolts(code); });
  }

  // A code (from read or a scan) in millivolts, rounded.
  auto to_millivolts(this adc_device auto const &self, std::uint16_t code)
    -> millivolts {
    using T = std::remove_cvref_t<decltype(self)>;
    constexpr std::uint64_t fs = T::full_scale.numerical_value_in(
      mp_units::si::milli<mp_units::si::volt>);
    auto const mv = (code * fs + (1ULL << (T::bits - 1))) >> T::bits;
    return static_cast<std::uint32_t>(mv) *
           mp_units::si::milli<mp_units::si::volt>;
  }
};

} // namespace erworks::hal
