#pragma once

/// @defgroup i2c I2C
/// I2C controller interface.
#include <hal/error.hpp>
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>
#include <async/just.hpp>
#include <async/let_value.hpp>
#include <async/then.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup i2c
/// @{

namespace defaults {
  /// @addtogroup i2c
  /// @{
  inline constexpr hertz i2c_max_speed = 100'000 * mp_units::si::hertz;
  /// @}
} // namespace defaults

/// Bus settings.
struct i2c_config {
  hertz max_speed = defaults::i2c_max_speed; ///< SCL is at most this.
};

/// A platform I2C controller. `transfer_impl(address, tx, rx)` returns a sender
/// that writes tx, then reads rx after a repeated start. Either may be empty;
/// with both empty it only addresses the device. It completes after the stop
/// condition, or fails with an Error: `nack` if the device does not answer.
template <typename T>
concept i2c_driver = requires(T                         &driver,
                              std::uint8_t               address,
                              std::span<const std::byte> tx,
                              std::span<std::byte>       rx) {
  {
    driver.transfer_impl(address, tx, rx)
  } -> async::sender_of<async::set_value_t()>;
};

/// Base of a platform I2C controller. One transfer at a time. Addresses are
/// 7-bit, not shifted. Buffers must stay alive until the sender completes.
struct i2c {
  /// Writes tx to the device.
  [[nodiscard]] auto write(this i2c_driver auto      &self,
                           std::uint8_t               address,
                           std::span<const std::byte> tx) -> async::sender
    auto {
    return self.transfer_impl(address, tx, {});
  }

  /// Fills rx from the device.
  [[nodiscard]] auto read(this i2c_driver auto &self,
                          std::uint8_t          address,
                          std::span<std::byte>  rx) -> async::sender auto {
    return self.transfer_impl(address, {}, rx);
  }

  /// Writes tx, then fills rx after a repeated start.
  [[nodiscard]] auto write_read(this i2c_driver auto      &self,
                                std::uint8_t               address,
                                std::span<const std::byte> tx,
                                std::span<std::byte> rx) -> async::sender auto {
    return self.transfer_impl(address, tx, rx);
  }

  /// Completes if a device answers at the address, else fails with `nack`.
  [[nodiscard]] auto probe(this i2c_driver auto &self, std::uint8_t address)
    -> async::sender auto {
    return self.transfer_impl(address, {}, {});
  }

  /// Reads a one-byte register; completes with its value.
  [[nodiscard]] auto read_register(this i2c_driver auto &self,
                                   std::uint8_t          address,
                                   std::byte reg) -> async::sender auto {
    // let_value keeps both buffers alive during the transfer.
    return async::just(std::array{reg}, std::array<std::byte, 1>{}) |
           async::let_value([&self, address](auto &tx, auto &rx) {
             return self.transfer_impl(address, tx, rx) | async::then([&rx] {
                      return rx.front();
                    });
           });
  }

  /// Writes a one-byte register.
  [[nodiscard]] auto write_register(this i2c_driver auto &self,
                                    std::uint8_t          address,
                                    std::byte             reg,
                                    std::byte value) -> async::sender auto {
    return async::just(std::array{reg, value}) |
           async::let_value([&self, address](auto &tx) {
             return self.transfer_impl(address, tx, {});
           });
  }
};

/// @}
} // namespace erworks::hal
