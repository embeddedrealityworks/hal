#pragma once

/// @defgroup adc ADC
/// Analog to digital converter interface, the same for an on-chip ADC and a
/// converter chip on I2C or SPI. The converter implements one primitive and
/// names its resolution and full scale; adc_base adds the rest:
///
/// @code
/// template <auto G, hal::adc_config C>
/// struct adc : hal::adc_base {                      // stm32hal
///   static constexpr unsigned          bits       = 12;
///   static constexpr hal::millivolts   full_scale = C.vref;
///   auto convert(unsigned channel, hal::milliseconds timeout) const
///     -> hal::result<std::uint16_t>;                // one conversion
/// };
/// auto v = adc.read_millivolts(0, 2 * ms);          // hal::result<millivolts>
/// @endcode
///
/// full_scale is the voltage of code 2^bits, one past the top code.
///
/// Continuous scans are a stream (stream.hpp) of one frame per scan, paced
/// by a timer; the on-chip ADC's own sensors give the chip temperature and
/// its supply voltage:
/// @code
/// template <auto G, hal::adc_scan_config C, typename Handler, typename Dma>
/// // stm32hal: ADC + DMA circular
/// struct adc_scan {
///   static constexpr hal::adc_scan_config settings = C;
///   // Handler::consume
///   using frame_type = hal::frame<std::uint16_t, C.channels>;
///   static void start();
///   static void stop();
///   static auto running() -> bool;
/// };
///
/// struct internal { // stm32hal: TS, VREFINT
///   // completes with millicelsius
///   static auto temperature() -> async::sender auto;
///   static auto supply() -> async::sender auto; // millivolts
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/sensor.hpp>
#include <hal/stream.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <nexus/callback.hpp>

#include <array>
#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace erworks::hal {
/// @addtogroup adc
/// @{

/// A converter: `convert(channel, timeout)` gives one raw code; `bits` and
/// `full_scale` give its scale.
/// @tparam T the converter type.
template <typename T>
concept adc_device = requires(T const &a, unsigned channel, milliseconds t) {
  { a.convert(channel, t) } -> std::same_as<result<std::uint16_t>>;
  { T::bits } -> std::convertible_to<unsigned>;
  { T::full_scale } -> std::convertible_to<millivolts>;
};

/// Adds read(), read_millivolts() and to_millivolts() to a converter (an
/// adc_device that derives from it).
struct adc_base {
  /// One conversion, as a raw code.
  /// @param self the platform object (deducing this).
  /// @param channel the input channel.
  /// @param timeout for the whole conversion.
  /// @return the code, 0 to 2^bits - 1, or the converter's Error.
  auto read(this adc_device auto const &self,
            unsigned                    channel,
            milliseconds                timeout) -> result<std::uint16_t> {
    return self.convert(channel, timeout);
  }

  /// One conversion in millivolts, rounded to the nearest millivolt.
  /// @param self the platform object (deducing this).
  /// @param channel the input channel.
  /// @param timeout for the whole conversion.
  /// @return the voltage, or the converter's Error.
  auto read_millivolts(this adc_device auto const &self,
                       unsigned                    channel,
                       milliseconds timeout) -> result<millivolts> {
    return self.convert(channel, timeout).transform([&](std::uint16_t code) {
      return self.to_millivolts(code);
    });
  }

  /// A code (from read() or a scan) in millivolts, rounded.
  /// @param self the platform object (deducing this).
  /// @param code a raw code.
  /// @return code * full_scale / 2^bits.
  auto to_millivolts(this adc_device auto const &self, std::uint16_t code)
    -> millivolts {
    using T = std::remove_cvref_t<decltype(self)>;
    constexpr std::uint64_t fs =
      T::full_scale.numerical_value_in(mp_units::si::milli<mp_units::si::volt>);
    auto const mv = (code * fs + (1ULL << (T::bits - 1))) >> T::bits;
    return static_cast<std::uint32_t>(mv) *
           mp_units::si::milli<mp_units::si::volt>;
  }
};

/// Scan settings: which channels, in order, and how often.
struct adc_scan_config {
  std::uint8_t channels = 1;                          ///< Channels per scan.
  hertz        rate     = 1000 * mp_units::si::hertz; ///< Scans per second.
  std::array<std::uint8_t, 16>
                order{};    ///< The channel numbers, first `channels` used.
  std::uint16_t frames = 1; ///< Scans per half buffer (per Handler call).
  std::uint32_t sample_ns =
    0; ///< Sample each channel at least this long; 0: as long as it can.
};

/// A continuous scan: a stream with a static `settings`, `channels` per frame.
/// @tparam T the scan type.
template <typename T>
concept adc_stream = stream<T> && requires {
  { T::settings } -> std::convertible_to<adc_scan_config>;
};

/// Watchdog limits: codes under low or over high are out of range.
struct adc_watchdog_config {
  std::uint16_t low     = 0;      ///< The lowest good code.
  std::uint16_t high    = 0xFFFF; ///< The highest good code.
  std::int8_t   channel = -1;     ///< The one watched; -1: every one.
};

/// The service an ADC's watchdog calls, in interrupt context, for every
/// conversion out of range.
/// @tparam Watchdog the platform's watchdog type.
template <typename Watchdog>
struct adc_out_of_range : callback::service<> {};

/// The chip's own sensors: a temperature_sensor with `supply()`, VDDA
/// measured against VREFINT.
/// @tparam T the type.
template <typename T>
concept adc_internal = temperature_sensor<T> && requires(T const &a) {
  { a.supply() } -> async::sender_of<async::set_value_t(millivolts)>;
};

/// @}
} // namespace erworks::hal
