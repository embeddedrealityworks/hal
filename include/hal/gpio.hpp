#pragma once

// GPIO interface. The pattern every hal interface follows:
//   - a concept names the primitives a platform implements,
//   - a CRTP base builds the rest from them through deducing this, so the
//     platform type derives from it with no template argument:
//
//     struct pin : hal::pin_base {        // stm32hal, picohal
//       void write(bool high) const;      // drive the pin
//       bool read() const;                // the level it drives
//     };
#include <concepts>

namespace erworks::hal {

template <typename T>
concept output_pin = requires(T const &p, bool high) {
  { p.write(high) } -> std::same_as<void>;
  { p.read() } -> std::same_as<bool>;
};

struct pin_base {
  void toggle(this output_pin auto const &self) { self.write(!self.read()); }
};

} // namespace erworks::hal
