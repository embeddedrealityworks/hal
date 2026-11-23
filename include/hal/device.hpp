#pragma once

// One chip on a bus, the shape chip drivers take: write(tx) and
// write_read(tx, rx) (a command or register address, then the reply).
//   hal::i2c_device<i2c1, 0x76>   chip at a 7-bit address
//   hal::spi_device<spi1, cs_pin> chip select low for each call
//   hal::device_for<bus, sel>     either, by the bus: an address or a pin
#include <hal/error.hpp>
#include <hal/gpio.hpp>
#include <hal/i2c.hpp>
#include <hal/sender.hpp>
#include <hal/spi.hpp>

#include <async/concepts.hpp>
#include <async/just.hpp>
#include <async/let_error.hpp>
#include <async/let_value.hpp>
#include <async/then.hpp>

#include <cstdint>
#include <span>
#include <utility>

namespace erworks::hal {

template <typename T>
concept device = requires(
  T const &t, std::span<std::uint8_t const> tx, std::span<std::uint8_t> rx) {
  { t.write(tx) } -> async::sender;
  { t.write_read(tx, rx) } -> async::sender;
};

template <auto Bus, std::uint8_t Addr>
requires i2c_bus<decltype(Bus)>
struct i2c_device : blocking {
  static_assert(Addr < 0x80, "hal: I2C addresses are 7-bit");
  static constexpr bool is_spi = false;

  [[nodiscard]] auto write(std::span<std::uint8_t const> tx) const {
    return Bus.write(Addr, tx);
  }

  [[nodiscard]] auto write_read(std::span<std::uint8_t const> tx,
                                std::span<std::uint8_t>       rx) const {
    return Bus.write_read(Addr, tx, rx);
  }
};

// Cs is a hal::pin set up as an output and idle high (cs.output();
// cs.write(true)) before the first call.
template <auto Bus, auto Cs>
requires(spi_bus<decltype(Bus)> and output_pin<decltype(Cs)>)
struct spi_device : blocking {
  static constexpr bool is_spi = true;

  [[nodiscard]] auto write(std::span<std::uint8_t const> tx) const {
    return selected([tx] {
      return Bus.write(tx);
    });
  }

  [[nodiscard]] auto write_read(std::span<std::uint8_t const> tx,
                                std::span<std::uint8_t>       rx) const {
    return selected([tx, rx] {
      return Bus.write(tx) | async::let_value([rx] {
               return Bus.read(rx);
             });
    });
  }

private:
  // Chip select low around the sender make() returns, high again on error.
  static auto selected(auto make) {
    return async::just() | async::then([] {
             Cs.write(false);
           }) |
           async::let_value(std::move(make)) | async::then([] {
             Cs.write(true);
           }) |
           async::let_error([](Error e) {
             Cs.write(true);
             return async::just_error(e);
           });
  }
};

// The device for a chip on Bus: Sel is the 7-bit address on an I2C bus, the
// chip select pin on an SPI bus. Drivers take <Bus, Sel> through this, so
// mcp23017<i2c1, 0x20> and bme280<spi1, cs> read alike.
template <auto Bus, auto Sel>
constexpr auto device_for = [] {
  if constexpr (i2c_bus<decltype(Bus)>) {
    return i2c_device<Bus, static_cast<std::uint8_t>(Sel)>{};
  } else {
    static_assert(spi_bus<decltype(Bus)>, "hal: Bus is neither I2C nor SPI");
    return spi_device<Bus, Sel>{};
  }
}();

} // namespace erworks::hal
