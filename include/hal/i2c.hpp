#pragma once

// I2C controller interface. The platform bus implements one primitive and
// gets the rest from i2c_base:
//
//   template <auto G, hal::i2c_config C>
//   struct i2c : hal::i2c_base {           // stm32hal
//     // tx, then a repeated start and rx; either may be empty, both empty
//     // only addresses the device.
//     auto transfer(std::uint8_t addr, std::span<std::uint8_t const> tx,
//                   std::span<std::uint8_t> rx, hal::milliseconds timeout) const
//       -> hal::result<>;
//   };
//   auto id = bus.read_reg(0x48, 0x0F, 10 * ms);   // hal::result<std::uint8_t>
//
// Addresses are 7-bit. A NACK is Error::nack, a lost bus Error::arbitration.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <array>
#include <concepts>
#include <cstdint>
#include <span>

namespace erworks::hal {

struct i2c_config {
  hertz_t speed = 100'000 * mp_units::si::hertz; // up to 400 kHz
};

template <typename T>
concept i2c_bus = requires(T const &b, std::uint8_t addr,
                           std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t> rx, milliseconds t) {
  { b.transfer(addr, tx, rx, t) } -> std::same_as<result<>>;
};

struct i2c_base {
  auto write(this i2c_bus auto const &self, std::uint8_t addr,
             std::span<std::uint8_t const> tx, milliseconds timeout)
    -> result<> {
    return self.transfer(addr, tx, {}, timeout);
  }

  auto read(this i2c_bus auto const &self, std::uint8_t addr,
            std::span<std::uint8_t> rx, milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, rx, timeout);
  }

  auto write_read(this i2c_bus auto const &self, std::uint8_t addr,
                  std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx,
                  milliseconds timeout) -> result<> {
    return self.transfer(addr, tx, rx, timeout);
  }

  // Whether a device answers (ACKs) at addr.
  auto probe(this i2c_bus auto const &self, std::uint8_t addr,
             milliseconds timeout) -> result<> {
    return self.transfer(addr, {}, {}, timeout);
  }

  // One-byte register address, one-byte value: most sensors and expanders.
  auto read_reg(this i2c_bus auto const &self, std::uint8_t addr,
                std::uint8_t reg, milliseconds timeout)
    -> result<std::uint8_t> {
    std::array<std::uint8_t, 1> const tx{reg};
    std::array<std::uint8_t, 1>       rx{};
    if (auto r = self.transfer(addr, tx, rx, timeout); not r) {
      return std::unexpected(r.error());
    }
    return rx[0];
  }

  auto write_reg(this i2c_bus auto const &self, std::uint8_t addr,
                 std::uint8_t reg, std::uint8_t value, milliseconds timeout)
    -> result<> {
    std::array<std::uint8_t, 2> const tx{reg, value};
    return self.transfer(addr, tx, {}, timeout);
  }
};

} // namespace erworks::hal
