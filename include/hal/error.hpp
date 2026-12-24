#pragma once

/// @defgroup error Errors
/// Error codes and the result type.
#include <cstdint>
#include <expected>

namespace erworks::hal {
/// @addtogroup error
/// @{

/// What a failed operation reports, on a sender's error channel or in a result.
enum class Error : std::uint8_t {
  timeout,     ///< The operation took too long.
  nack,        ///< The addressed device did not acknowledge.
  bus,         ///< Misplaced start or stop, framing, parity or noise.
  overrun,     ///< Data arrived before earlier data was read.
  arbitration, ///< Lost the bus to another controller.
  denied,      ///< Refused: write-protected, locked, or a busy resource.
  crc,         ///< A checksum or CRC did not match.
  absent,      ///< Nothing there: no presence pulse, no card, no link.
};

/// A value, or nothing for `result<>`, or an Error.
template <typename T = void>
using result = std::expected<T, Error>;

/// @}
} // namespace erworks::hal
