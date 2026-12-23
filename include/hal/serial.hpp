#pragma once

/// @defgroup serial Serial
/// Serial port (UART) interface.
#include <hal/error.hpp>
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>
#include <nexus/callback.hpp>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace erworks::hal {
/// @addtogroup serial
/// @{

enum class Parity : std::uint8_t { none, even, odd };

enum class StopBits : std::uint8_t { one, two };

namespace defaults {
  /// @addtogroup serial
  /// @{
  inline constexpr hertz        serial_baud = 115'200 * mp_units::si::hertz;
  inline constexpr std::uint8_t serial_data_bits = 8;
  /// @}
} // namespace defaults

/// Line settings. The default is 115200 baud, 8N1.
struct serial_config {
  hertz        baud      = defaults::serial_baud;
  std::uint8_t data_bits = defaults::serial_data_bits; ///< Not counting parity.
  Parity       parity    = Parity::none;
  StopBits     stop_bits = StopBits::one;
};

/// A platform serial port. `write_impl(data)` returns a sender that completes
/// when the last stop bit has left, or fails with an Error.
template <typename T>
concept serial_driver = requires(T &driver, std::span<const std::byte> data) {
  { driver.write_impl(data) } -> async::sender_of<async::set_value_t()>;
};

/// The service a port calls, in interrupt context, with received bytes or a
/// line error. Bytes are never empty, and are valid only during the call.
/// @tparam Port the platform port type.
template <typename Port>
struct serial_received :
  callback::service<result<std::span<const std::byte>>> {};

/// Base of a platform serial port. One write at a time.
struct serial {
  /// Sends bytes.
  /// @param data must stay alive until the sender completes.
  [[nodiscard]] auto write(this serial_driver auto   &self,
                           std::span<const std::byte> data) -> async::sender
    auto {
    return self.write_impl(data);
  }

  /// Sends text.
  /// @param text must stay alive until the sender completes.
  [[nodiscard]] auto write(this serial_driver auto &self, std::string_view text)
    -> async::sender auto {
    return self.write(std::as_bytes(std::span{text}));
  }
};

/// @}
} // namespace erworks::hal
