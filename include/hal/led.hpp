#pragma once

/// @defgroup led LEDs
/// Addressable LED strips (WS2812B, SK6812, APA102), driven over SPI or a
/// timer with DMA.
///
/// @code
/// using strip = hal::device::ws2812<hal::spi_controller<mcu::spi1>>;   // devices
/// std::array<hal::rgb888, 30> leds{};
/// strip{}.write(leds, 10 * ms);
/// @endcode
#include <hal/display.hpp>
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <span>

namespace erworks::hal {
/// @addtogroup led
/// @{

/// A strip: `write(colours, t)`, first LED first; the strip latches at the
/// end.
/// @tparam T the strip type.
template <typename T>
concept led_strip = requires(T const &s, std::span<rgb888 const> leds, milliseconds t) {
  { s.write(leds, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal
