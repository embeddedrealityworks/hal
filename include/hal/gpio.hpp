#pragma once

// GPIO interface. The pattern every hal interface follows:
//   - concepts name the primitives a platform implements,
//   - a CRTP base builds the rest from them through deducing this, so the
//     platform type derives from it with no template argument:
//
//     struct pin : hal::pin_base {        // stm32hal, picohal
//       void write(bool high) const;      // drive the pin
//       bool driven() const;              // the level it drives
//       bool read() const;                // the level on the pin
//     };
#include <concepts>
#include <cstdint>

namespace erworks::hal {

// In the order of the STM32 v2 register encodings, which use them as is.
enum class Pull : std::uint8_t { none, up, down };
enum class Drive : std::uint8_t { push_pull, open_drain };
enum class Speed : std::uint8_t { low, medium, high }; // slew rate

template <typename T>
concept input_pin = requires(T const &p) {
  { p.read() } -> std::same_as<bool>;
};

template <typename T>
concept output_pin = requires(T const &p, bool high) {
  { p.write(high) } -> std::same_as<void>;
  { p.driven() } -> std::same_as<bool>;
};

struct pin_base {
  // From driven(), not read(): an open-drain pin held low by another device
  // would otherwise never toggle back.
  void toggle(this output_pin auto const &self) { self.write(!self.driven()); }
};

} // namespace erworks::hal
