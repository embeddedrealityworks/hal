#pragma once

// Asynchronous serial, the platform-independent part. A platform's
// <hal/platform/usart.hpp> provides hal::usart<Instance, usart_config>
// satisfying serial, with init(): 8N1, write completes when the line is idle.
#include <hal/sender.hpp>
#include <hal/units.hpp>

#include <async/concepts.hpp>

#include <cstdint>
#include <span>

namespace erworks::hal {

struct usart_config {
  hertz_t baud = 11'5200 * mp_units::si::hertz;
};

// What a driver needs from a serial port.
template <typename T>
concept serial = requires(
  T const &t, std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx) {
  { t.write(tx) } -> async::sender;
  { t.read(rx) } -> async::sender;
};

} // namespace erworks::hal
