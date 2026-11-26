#pragma once

#include <cstdint>
#include <expected>

namespace erworks::hal {

// What a failed operation reports: a sender's error channel, or the
// std::unexpected of a blocking call.
enum class Error : std::uint8_t {
  timeout,     // a flag never came
  nack,        // no acknowledge from the addressed device
  bus,         // misplaced start/stop, framing or noise
  overrun,     // data arrived before the last byte was read
  arbitration, // lost to another controller
};

template <typename T = void>
using result = std::expected<T, Error>;

} // namespace erworks::hal
