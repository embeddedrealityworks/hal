#pragma once

/// @defgroup led LEDs
/// Addressable LED strips (WS2812B, SK6812, APA102), driven over SPI or a
/// timer with DMA.
///
/// @code
/// // devices
/// using strip = hal::device::ws2812<hal::spi_controller<mcu::spi1>>;
/// std::array<hal::rgb888, 30> leds{};
/// // leds must live until it completes
/// strip{}.write(leds) | async::start_detached();
/// @endcode
#include <hal/display.hpp>
#include <hal/error.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <span>

namespace erworks::hal {
/// @addtogroup led
/// @{

/// A strip: `write(colours)`, first LED first; the strip latches at the
/// end.
/// @tparam T the strip type.
template <typename T>
concept led_strip = requires(T const &s, std::span<rgb888 const> leds) {
  { s.write(leds) } -> async::sender_of<async::set_value_t()>;
};

/// @}
} // namespace erworks::hal
