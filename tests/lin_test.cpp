// LIN's identifier parity and checksum, against values from the LIN 2.x
// specification.
#include <hal/lin.hpp>

#include <boost/ut.hpp>

#include <array>
#include <cstdint>

using boost::ut::expect;
using boost::ut::operator""_test;
using namespace erworks::hal;

auto main() -> int {
  "protected identifiers"_test = [] {
    expect(lin_protected_id(0x00) == 0x80);
    expect(lin_protected_id(0x01) == 0xC1);
    expect(lin_protected_id(0x02) == 0x42);
    expect(lin_protected_id(0x20) == 0x20);
    expect(lin_protected_id(0x3C) == 0x3C);
    expect(lin_protected_id(0x3D) == 0x7D);
  };

  "checksum: the specification's example, carries, the identifier"_test = [] {
    constexpr std::array<std::uint8_t, 4> data{0x4A, 0x55, 0x93, 0xE5};
    expect(lin_checksum(0x01, data, true) == 0xE6);
    expect(lin_checksum(0x3C, data) == 0xE6); // diagnostic: always classic
    // 0xC1 more: 0x19 + 0xC1 = 0xDA.
    expect(lin_checksum(0x01, data) == 0x25);
    constexpr std::array<std::uint8_t, 2> full{0xFF, 0xFF};
    expect(lin_checksum(0x01, full, true) == 0x00);
  };
}
