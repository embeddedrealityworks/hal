#pragma once

// Real-time clock interface: calendar time kept across resets (and on VBAT),
// an alarm, and backup registers that survive a reset.
//
//   struct rtc {                                            // stm32hal
//     static auto init(hal::milliseconds) -> hal::result<>; // LSE start
//     static auto now() -> hal::date_time;
//     static auto set(hal::date_time const &, hal::milliseconds) -> hal::result<>;
//     static auto alarm(hal::date_time const &, hal::milliseconds) -> hal::result<>;
//     static auto backup(unsigned i) -> std::uint32_t;
//     static void backup(unsigned i, std::uint32_t);
//   };
//
// The F1 RTC is a seconds counter: its platform converts to date_time.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {

struct date_time {
  std::uint16_t year   = 2000;
  std::uint8_t  month  = 1; // 1 to 12
  std::uint8_t  day    = 1; // 1 to 31
  std::uint8_t  hour   = 0;
  std::uint8_t  minute = 0;
  std::uint8_t  second = 0;

  friend constexpr auto operator==(date_time const &, date_time const &)
    -> bool = default;
};

template <typename T>
concept real_time_clock = requires(T const &r, date_time const &d, milliseconds t,
                                   unsigned i, std::uint32_t v) {
  { r.init(t) } -> std::same_as<result<>>;
  { r.now() } -> std::same_as<date_time>;
  { r.set(d, t) } -> std::same_as<result<>>;
  { r.alarm(d, t) } -> std::same_as<result<>>;
  { r.backup(i) } -> std::same_as<std::uint32_t>;
  { r.backup(i, v) } -> std::same_as<void>;
};

} // namespace erworks::hal
