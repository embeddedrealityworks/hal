#pragma once

/// @defgroup dac DAC
/// Digital to analog converter interface, the same for an on-chip DAC and a
/// converter chip on I2C or SPI. The converter implements one primitive and
/// names its channels, resolution and full scale; dac_base adds the rest:
///
/// @code
/// template <auto G, hal::dac_config C>
/// struct dac : hal::dac_base { // stm32hal
///   static constexpr unsigned        channels   = 2;
///   static constexpr unsigned        bits       = 12;
///   static constexpr hal::millivolts full_scale = C.vref;
///   auto write(unsigned channel, std::uint16_t code) const -> async::sender
///     auto;
/// };
///
/// dac.write_millivolts(0, 1000 * mV) | async::start_detached();
/// @endcode
///
/// full_scale is the voltage of code 2^bits, one past the top code.
///
/// Waveforms are a stream (stream.hpp), one frame per sample, paced by a
/// timer:
/// @code
/// template <auto G, hal::dac_wave_config C, typename Handler, typename Dma>
/// // stm32hal: DAC + timer + DMA
/// struct dac_wave {
///   using frame_type = hal::frame<std::uint16_t, C.channels>;
///   static void start();
///   static void stop();
///   static auto running() -> bool;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/stream.hpp>
#include <hal/units.hpp>

#include <algorithm>
#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace erworks::hal {
/// @addtogroup dac
/// @{

/// A converter: `write(channel, code)` sets one output; `channels`,
/// `bits` and `full_scale` describe it.
/// @tparam T the converter type.
template <typename T>
concept dac_device =
  requires(T const &d, unsigned channel, std::uint16_t code) {
    { d.write(channel, code) } -> async::sender_of<async::set_value_t()>;
    { T::channels } -> std::convertible_to<unsigned>;
    { T::bits } -> std::convertible_to<unsigned>;
    { T::full_scale } -> std::convertible_to<millivolts>;
  };

/// Adds write_millivolts() to a converter (a dac_device that derives from it).
struct dac_base {
  /// Sets an output to the nearest code for v, clamped to the top code.
  /// @param self the platform object (deducing this).
  /// @param channel the output channel.
  /// @param v the voltage.
  /// @return a sender that completes when written, or fails with an Error.
  auto write_millivolts(this dac_device auto const &self,
                        unsigned                    channel,
                        millivolts                  v) -> async::sender auto {
    using T = std::remove_cvref_t<decltype(self)>;
    constexpr std::uint64_t fs =
      T::full_scale.numerical_value_in(mp_units::si::milli<mp_units::si::volt>);
    std::uint64_t const mv =
      v.numerical_value_in(mp_units::si::milli<mp_units::si::volt>);
    auto const code = std::min<std::uint64_t>(((mv << T::bits) + fs / 2) / fs,
                                              (1ULL << T::bits) - 1);
    return self.write(channel, static_cast<std::uint16_t>(code));
  }
};

/// Waveform settings.
struct dac_wave_config {
  std::uint8_t  channels = 1;                           ///< 1 or 2.
  hertz         rate     = 48000 * mp_units::si::hertz; ///< Samples per second.
  std::uint16_t frames   = 64; ///< Samples per half buffer (per Handler call).
};

/// A waveform output: a stream with a static `settings` (`config` is its cib
/// configuration).
/// @tparam T the output type.
template <typename T>
concept dac_stream = stream<T> && requires {
  { T::settings } -> std::convertible_to<dac_wave_config>;
};

/// @}
} // namespace erworks::hal
