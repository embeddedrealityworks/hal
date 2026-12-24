#pragma once

/// @defgroup crc CRC
/// CRC unit interface: CRC-32 (Ethernet polynomial 0x04C11DB7), fed in
/// pieces.
///
/// @code
/// struct crc {                                              // stm32hal
///   static void reset();                                    // init value
///   static auto feed(std::span<std::byte const>) -> std::uint32_t; // so far
/// };
/// @endcode
///
/// The F1/F4 unit takes 32-bit words, MSB first, no output reflection; its
/// platform documents what it does with a tail of under four bytes.
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup crc
/// @{

/// A CRC unit: `reset()` and `feed(bytes)`, which returns the CRC so far.
/// @tparam T the unit type.
template <typename T>
concept crc_unit = requires(T const &c, std::span<std::byte const> data) {
  { c.reset() } -> std::same_as<void>;
  { c.feed(data) } -> std::same_as<std::uint32_t>;
};

/// CRC in software, as the STM32 CRC unit computes it. Meets hal::crc_unit.
/// feed() takes whole words; a tail under 4 bytes is padded with 0xFF.
struct soft_crc {
  mutable std::uint32_t crc = 0xFFFF'FFFFU; ///< So far.

  /// Back to the init value.
  void reset() const {
    crc = 0xFFFF'FFFFU;
  }

  /// Adds data.
  /// @param data the bytes, as little-endian words.
  /// @return the CRC so far.
  auto feed(std::span<std::byte const> data) const -> std::uint32_t {
    for (std::size_t i = 0; i < data.size(); i += 4) {
      std::uint32_t w = 0;
      for (std::size_t k = 0; k < 4; ++k) {
        auto const b  = i + k < data.size() ? data[i + k] : std::byte{0xFF};
        w            |= std::to_integer<std::uint32_t>(b) << (8 * k);
      }
      crc ^= w;
      for (int bit = 0; bit < 32; ++bit) {
        crc = (crc & 0x8000'0000U) ? (crc << 1) ^ 0x04C1'1DB7U : crc << 1;
      }
    }
    return crc;
  }
};

static_assert(crc_unit<soft_crc>);

/// @}
} // namespace erworks::hal
