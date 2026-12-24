#pragma once

/// @defgroup cec CEC
/// HDMI-CEC (F0, F100, F373, F4x6, F7, G0, H5, H7): short frames between
/// devices on the HDMI bus, by logical address.
///
/// @code
/// struct cec { // stm32hal: CEC
///   static void init(std::uint8_t own_address);
///   static auto
///     send(std::uint8_t to, std::span<std::byte const>, hal::milliseconds)
///     // Error::nack: no one acked
///     -> hal::result<>;
///   static auto receive(std::span<std::byte>, hal::milliseconds)
///     -> hal::result<hal::cec_frame>;
/// };
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup cec
/// @{

/// A received frame's header.
struct cec_frame {
  std::uint8_t from   = 0; ///< Initiator's logical address.
  std::uint8_t to     = 0; ///< Destination (15: broadcast).
  std::uint8_t length = 0; ///< Data bytes received (opcode first).
};

/// A CEC bus: `init(address)`, `send(to, data, t)`, `receive(buffer, t)`.
/// @tparam T the bus type.
template <typename T>
concept cec_bus = requires(T const                   &c,
                           std::uint8_t               a,
                           std::span<std::byte const> tx,
                           std::span<std::byte>       rx,
                           milliseconds               t) {
  { c.init(a) } -> std::same_as<void>;
  { c.send(a, tx, t) } -> std::same_as<result<>>;
  { c.receive(rx, t) } -> std::same_as<result<cec_frame>>;
};

/// @}
} // namespace erworks::hal
