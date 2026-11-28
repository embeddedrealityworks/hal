#pragma once

// CAN controller interface: classic frames (11- or 29-bit id, up to 8
// bytes), blocking with timeouts. The platform controller implements:
//
//   template <auto G, hal::can_config C>
//   struct can {                                    // stm32hal
//     static auto init() -> hal::result<>;          // bit timing, mode, filters
//     // Done when the frame is acknowledged; none in time: aborted,
//     // Error::timeout.
//     static auto send(hal::can_frame const &, hal::milliseconds) -> hal::result<>;
//     // The next received frame; none in time: Error::timeout (0 ms polls once).
//     static auto receive(hal::milliseconds) -> hal::result<hal::can_frame>;
//   };
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <array>
#include <concepts>
#include <cstdint>

namespace erworks::hal {

struct can_frame {
  std::uint32_t                id       = 0;
  bool                         extended = false; // 29-bit id
  bool                         remote   = false; // RTR: no data, dlc asked for
  std::uint8_t                 dlc      = 0;     // 0 to 8
  std::array<std::uint8_t, 8>  data{};

  friend constexpr auto operator==(can_frame const &, can_frame const &)
    -> bool = default;
};

// Loopback: frames come back to the receiver as well as going out; silent:
// the controller only listens (no ACK, no frames); both: a self-test that
// needs no bus.
enum class CanMode : std::uint8_t { normal, loopback, silent, silent_loopback };

struct can_config {
  hertz_t bitrate = 500'000 * mp_units::si::hertz;
  CanMode mode    = CanMode::normal;
};

template <typename T>
concept can_bus = requires(T const &b, can_frame const &f, milliseconds t) {
  { b.init() } -> std::same_as<result<>>;
  { b.send(f, t) } -> std::same_as<result<>>;
  { b.receive(t) } -> std::same_as<result<can_frame>>;
};

// CAN FD (FDCAN): up to 64 data bytes, the data phase optionally faster
// (bit rate switch). Its own frame, so classic controllers keep 8 bytes.
struct canfd_frame {
  std::uint32_t                id       = 0;
  bool                         extended = false;
  bool                         fd       = true;  // false: a classic frame
  bool                         brs      = false; // data phase at data_bitrate
  std::uint8_t                 len      = 0;     // 0-8, 12, 16, 20, 24, 32, 48, 64
  std::array<std::uint8_t, 64> data{};

  friend constexpr auto operator==(canfd_frame const &, canfd_frame const &)
    -> bool = default;
};

struct canfd_config {
  hertz_t bitrate      = 500'000 * mp_units::si::hertz;   // arbitration phase
  hertz_t data_bitrate = 2'000'000 * mp_units::si::hertz; // with brs
  CanMode mode         = CanMode::normal;
};

// shortcut: guessed, no FDCAN implementation yet (G4/H7 boards).
template <typename T>
concept canfd_bus = requires(T const &b, canfd_frame const &f, milliseconds t) {
  { b.init() } -> std::same_as<result<>>;
  { b.send(f, t) } -> std::same_as<result<>>;
  { b.receive(t) } -> std::same_as<result<canfd_frame>>;
};

} // namespace erworks::hal
