#pragma once

/// @file
/// Error codes and the result type every blocking call returns.
#include <cstdint>
#include <expected>

namespace erworks::hal {

/// What a failed operation reports: a sender's error channel, or the
/// std::unexpected of a blocking call.
enum class Error : std::uint8_t {
  timeout,     ///< A flag never came in time.
  nack,        ///< No acknowledge from the addressed device.
  bus,         ///< Misplaced start/stop, framing or noise.
  overrun,     ///< Data arrived before the last byte was read.
  arbitration, ///< Lost to another controller.
  denied,      ///< Refused: write-protected, locked, or a busy resource.
  crc,         ///< A checksum or CRC did not match.
  absent,      ///< Nothing there: no presence pulse, no card, no link.
};

/// The outcome of a blocking call: a value (or nothing, for `result<>`) or an Error.
/// @tparam T the value on success; `void` for none.
template <typename T = void>
using result = std::expected<T, Error>;

} // namespace erworks::hal
