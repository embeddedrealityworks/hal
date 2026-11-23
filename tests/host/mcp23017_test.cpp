// MCP23017 register group over a fake I2C bus.
#include "fake_chip.hpp"

#include <drivers/mcp23017.hpp>

#include <boost/ut.hpp>

#include <cstdint>
#include <vector>

using boost::ut::expect;
using boost::ut::operator""_test;
using groov::literals::operator""_f;
using groov::literals::operator""_r;
namespace hal = erworks::hal;

namespace {
constexpr fake::i2c<0x20>                   bus{};
constexpr hal::drivers::mcp23017<bus, 0x20> io{};
constexpr hal::drivers::mcp23017<bus, 0x21> absent{};
using bytes = std::vector<std::vector<std::uint8_t>>;
} // namespace

auto main() -> int {
  "a whole register is one write, no read"_test = [] {
    fake::reset();
    expect(hal::write(io("iodira"_r = std::uint8_t{0x0F})).has_value());
    expect(fake::writes == bytes{
                             {0x00, 0x0F}
    });
    expect(fake::reads == 0);
  };

  "a field is read-modify-write over the bus"_test = [] {
    fake::reset();
    fake::regs[0x14] = 0x01; // OLATA
    expect(hal::write(io("olata.ol3"_f = true)).has_value());
    expect(fake::regs[0x14] == 0x09);
    expect(fake::reads == 1 and fake::writes == bytes{
                                                  {0x14, 0x09}
    });
  };

  "two registers are two writes"_test = [] {
    fake::reset();
    expect(hal::write(io("iodira"_r = std::uint8_t{0x00},
                         "iodirb"_r = std::uint8_t{0xFF}))
             .has_value());
    expect(fake::regs[0x00] == 0x00 and fake::regs[0x01] == 0xFF);
    expect(fake::writes.size() == 2U);
  };

  "read a register and a pin"_test = [] {
    fake::reset();
    fake::regs[0x13] = 0xA5; // GPIOB
    auto const port  = hal::read(io / "gpiob"_r);
    expect(port.has_value());
    expect(std::uint8_t{*port} == 0xA5);
    auto const pin = hal::read(io / "gpiob.gp1"_f);
    expect(pin.has_value() and bool{*pin} == false);
  };

  "IOCON fields, BANK aside"_test = [] {
    fake::reset();
    expect(hal::write(io("iocon.mirror"_f = true, "iocon.odr"_f = true))
             .has_value());
    expect(fake::regs[0x0A] == 0x44);
  };

  "a chip that does not answer gives Error::nack"_test = [] {
    fake::reset();
    expect(hal::write(absent("olatb"_r = std::uint8_t{1})).error() ==
           hal::Error::nack);
    expect(hal::read(absent / "gpioa"_r).error() == hal::Error::nack);
  };
}
