#pragma once

// Microchip MCP23017, 16-bit I/O expander on I2C (address 0x20 to 0x27). Its
// registers are a groov group, named as in the datasheet (IOCON.BANK = 0):
//
//   constexpr hal::drivers::mcp23017<i2c1, 0x20> io{};
//   hal::write(io("iodira"_r = std::uint8_t{0x00}));  // port A all outputs
//   hal::write(io("olata.ol3"_f = true));             // GPA3 high
//   auto b = hal::read(io / "gpiob"_r);                // port B pins
//
// Write outputs through OLAT: a read-modify-write of GPIO reads the pins, and
// reading GPIO or INTCAP clears a pending interrupt.
#include <hal/device.hpp>
#include <hal/reg_bus.hpp>

#include <groov/groov.hpp>

#include <cstdint>

namespace erworks::hal::drivers {

namespace mcp23017_detail {
  using u8 = std::uint8_t;

  // IOCON. BANK is read-only here: setting it moves every register.
  template <auto Addr>
  using iocon = groov::reg<"iocon",
                           u8,
                           Addr,
                           groov::w::replace,
                           groov::field<"bank", bool, 7, 7, read_only>,
                           groov::field<"mirror", bool, 6, 6>,
                           groov::field<"seqop", bool, 5, 5>,
                           groov::field<"disslw", bool, 4, 4>,
                           groov::field<"haen", bool, 3, 3>,
                           groov::field<"odr", bool, 2, 2>,
                           groov::field<"intpol", bool, 1, 1>>;

  template <auto Dev>
  using regs = groov::group<"mcp23017",
                            reg_bus<Dev>,
                            bit_reg<"iodira", u8, u8{0x00}, "io">,
                            bit_reg<"iodirb", u8, u8{0x01}, "io">,
                            bit_reg<"ipola", u8, u8{0x02}, "ip">,
                            bit_reg<"ipolb", u8, u8{0x03}, "ip">,
                            bit_reg<"gpintena", u8, u8{0x04}, "gpint">,
                            bit_reg<"gpintenb", u8, u8{0x05}, "gpint">,
                            bit_reg<"defvala", u8, u8{0x06}, "def">,
                            bit_reg<"defvalb", u8, u8{0x07}, "def">,
                            bit_reg<"intcona", u8, u8{0x08}, "ioc">,
                            bit_reg<"intconb", u8, u8{0x09}, "ioc">,
                            iocon<u8{0x0A}>,
                            bit_reg<"gppua", u8, u8{0x0C}, "pu">,
                            bit_reg<"gppub", u8, u8{0x0D}, "pu">,
                            bit_reg<"intfa", u8, u8{0x0E}, "int", read_only>,
                            bit_reg<"intfb", u8, u8{0x0F}, "int", read_only>,
                            bit_reg<"intcapa", u8, u8{0x10}, "icp", read_only>,
                            bit_reg<"intcapb", u8, u8{0x11}, "icp", read_only>,
                            bit_reg<"gpioa", u8, u8{0x12}, "gp">,
                            bit_reg<"gpiob", u8, u8{0x13}, "gp">,
                            bit_reg<"olata", u8, u8{0x14}, "ol">,
                            bit_reg<"olatb", u8, u8{0x15}, "ol">>;
} // namespace mcp23017_detail

template <auto Bus, std::uint8_t Addr>
requires(i2c_bus<decltype(Bus)> and Addr >= 0x20 and Addr <= 0x27)
using mcp23017 = mcp23017_detail::regs<device_for<Bus, Addr>>;

} // namespace erworks::hal::drivers
