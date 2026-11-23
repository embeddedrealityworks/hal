#pragma once

// Classic CAN, the platform-independent part. A platform's
// <hal/platform/can.hpp> provides hal::can<Instance, can_config> satisfying
// can_bus, with init() -> result<>: send completes when the frame is
// acknowledged, receive gives the next frame.
#include <hal/sender.hpp>
#include <hal/units.hpp>

#include <async/concepts.hpp>

#include <array>
#include <cstdint>

namespace erworks::hal {

struct can_frame {
  std::uint32_t               id       = 0; // 11 or 29 bits
  bool                        extended = false;
  bool                        remote   = false;
  std::uint8_t                dlc      = 0; // up to 8
  std::array<std::uint8_t, 8> data{};

  auto operator==(can_frame const &) const -> bool = default;
};

enum class can_mode : std::uint8_t {
  normal,
  loopback,        // frames come back to the receiver, and go out on TX
  silent,          // listen only
  silent_loopback, // self test, nothing on the bus
};

struct can_config {
  hertz_t  bitrate = 50'0000 * mp_units::si::hertz;
  can_mode mode    = can_mode::normal;
};

// What a driver needs from a CAN controller.
template <typename T>
concept can_bus = requires(T const &t, can_frame const &f) {
  { t.send(f) } -> async::sender;
  { t.receive() } -> async::sender;
};

} // namespace erworks::hal
