#pragma once

// CRC unit interface: CRC-32 (Ethernet polynomial 0x04C11DB7), fed in
// pieces.
//
//   struct crc {                                              // stm32hal
//     static void reset();                                    // init value
//     static auto feed(std::span<std::byte const>) -> std::uint32_t; // so far
//   };
//
// The F1/F4 unit takes 32-bit words, MSB first, no output reflection; its
// platform documents what it does with a tail of under four bytes.
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {

template <typename T>
concept crc_unit = requires(T const &c, std::span<std::byte const> data) {
  { c.reset() } -> std::same_as<void>;
  { c.feed(data) } -> std::same_as<std::uint32_t>;
};

} // namespace erworks::hal
