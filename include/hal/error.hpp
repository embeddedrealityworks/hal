#pragma once

#include <cstdint>
#include <expected>

namespace erworks::hal {

// What a transfer sends on a sender's error channel, and what the blocking
// (_now) calls return in std::unexpected.
enum class Error : std::uint8_t {
  nack,        // no acknowledge from the addressed device
  bus,         // misplaced start/stop, framing or noise
  arbitration, // lost to another controller
  overrun,     // data arrived before the last byte was read
  timeout,     // a flag never came
  device,      // a chip answered, but is not the one a driver expects
};

template <typename T = void>
using result = std::expected<T, Error>;

} // namespace erworks::hal
