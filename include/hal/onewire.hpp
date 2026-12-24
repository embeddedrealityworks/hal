#pragma once

/// @defgroup onewire 1-Wire
/// 1-Wire bus (Maxim/Analog: DS18B20, DS2431): reset with presence, then
/// bits. The platform bus implements the three primitives (a UART in
/// half-duplex at 9600/115200 baud, or a pin with timing) and gets bytes and
/// the CRC from onewire_base.
///
/// @code
/// struct ow : hal::onewire_base {                       // stm32hal, or a pin driver
///   static auto reset(hal::milliseconds) -> hal::result<>; // Error::absent: no presence
///   static void write_bit(bool);
///   static auto read_bit() -> bool;
/// };
/// ow{}.reset(1 * ms); ow{}.write_byte(0xCC);            // skip ROM
/// @endcode
///
/// shortcut: no ROM search (several devices on one wire); add the search
/// algorithm (Maxim AN187) when a board has more than one device.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup onewire
/// @{

/// A bus: `reset(t)` (Error::absent without a presence pulse),
/// `write_bit(b)`, `read_bit()`.
/// @tparam T the bus type.
template <typename T>
concept onewire_bus = requires(T const &b, bool v, milliseconds t) {
  { b.reset(t) } -> std::same_as<result<>>;
  { b.write_bit(v) } -> std::same_as<void>;
  { b.read_bit() } -> std::same_as<bool>;
};

/// Bytes, LSB first, and the Dallas CRC-8, for a bus deriving from it.
struct onewire_base {
  /// Eight bits, LSB first.
  /// @param self the bus (deducing this).
  /// @param v the byte.
  void write_byte(this onewire_bus auto const &self, std::uint8_t v) {
    for (unsigned i = 0; i < 8; ++i) {
      self.write_bit(((v >> i) & 1U) != 0);
    }
  }

  /// Eight bits, LSB first.
  /// @param self the bus (deducing this).
  /// @return the byte.
  auto read_byte(this onewire_bus auto const &self) -> std::uint8_t {
    std::uint8_t v = 0;
    for (unsigned i = 0; i < 8; ++i) {
      v = static_cast<std::uint8_t>(v | (self.read_bit() ? 1U << i : 0U));
    }
    return v;
  }

  /// Dallas/Maxim CRC-8 (x^8 + x^5 + x^4 + 1), as ROM codes and scratchpads use.
  /// @param bytes the data.
  /// @return the CRC; 0 over data that ends with its CRC.
  static constexpr auto crc8(std::span<std::uint8_t const> bytes) -> std::uint8_t {
    std::uint8_t crc = 0;
    for (auto b : bytes) {
      for (unsigned i = 0; i < 8; ++i) {
        bool const mix = ((crc ^ b) & 1U) != 0;
        crc            = static_cast<std::uint8_t>(crc >> 1U);
        if (mix) {
          crc ^= 0x8C;
        }
        b = static_cast<std::uint8_t>(b >> 1U);
      }
    }
    return crc;
  }
};

/// @}
} // namespace erworks::hal
