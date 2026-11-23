#pragma once

// I2C, the platform-independent part. A platform's <hal/platform/i2c.hpp>
// provides hal::i2c<Instance, i2c_config> satisfying i2c_bus, with init().
// Addresses are 7-bit; write(addr, {}) only addresses the device (a probe).
#include <hal/sender.hpp>
#include <hal/units.hpp>

#include <async/concepts.hpp>

#include <cstdint>
#include <span>

namespace erworks::hal {

struct i2c_config {
  hertz_t speed = 10'0000 * mp_units::si::hertz; // up to 400 kHz
};

// What a driver needs from an I2C bus.
template <typename T>
concept i2c_bus = requires(T const                      &t,
                           std::uint8_t                  addr,
                           std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t>       rx) {
  { t.write(addr, tx) } -> async::sender;
  { t.read(addr, rx) } -> async::sender;
  { t.write_read(addr, tx, rx) } -> async::sender;
};

} // namespace erworks::hal
