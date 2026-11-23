#pragma once

// GPIO, the platform-independent part. A platform's <hal/platform/gpio.hpp>
// provides hal::pin<Port, N> with output(Drive, Speed), input(Pull),
// alternate(function, Drive, Speed, Pull), analog(), write(bool) and read().
// These are single register writes, so plain calls, not senders.
#include <concepts>
#include <cstdint>

namespace erworks::hal {

enum class Pull : std::uint8_t { none, up, down };
enum class Drive : std::uint8_t { push_pull, open_drain };
// Slew rate, slowest to fastest the part offers.
enum class Speed : std::uint8_t { low, medium, high };

// What a driver needs from a pin it drives, e.g. a chip select.
template <typename T>
concept output_pin = requires(T const &p) {
  { p.write(true) } -> std::same_as<void>;
};

} // namespace erworks::hal
