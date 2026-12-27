#pragma once

/// @defgroup rtc RTC
/// Real-time clock interface: calendar time kept across resets (and on VBAT),
/// an alarm, and backup registers that survive a reset.
///
/// @code
/// struct rtc {                                            // stm32hal
///   static auto init(hal::milliseconds) -> hal::result<>; // LSE start
///   static auto now() -> hal::date_time;
///   static auto set(hal::date_time const &, hal::milliseconds)
///     -> hal::result<>;
///   static auto alarm(hal::date_time const &, hal::milliseconds)
///     -> hal::result<>;
///   static auto backup(unsigned i) -> std::uint32_t;
///   static void backup(unsigned i, std::uint32_t);
/// };
/// @endcode
///
/// The F1 RTC is a seconds counter: its platform converts to date_time. RTCs
/// with a wakeup timer are a `wakeup_timer` too:
///
/// @code
///   // every period, also in stop and standby; 0 ms: off
///   static auto wakeup(hal::milliseconds period, hal::milliseconds)
///     -> hal::result<>;
///   static auto wakeup_fired() -> bool;
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <nexus/callback.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup rtc
/// @{

/// A calendar date and time of day.
struct date_time {
  std::uint16_t year   = 2000; ///< Full year, e.g. 2026.
  std::uint8_t  month  = 1;    ///< 1 to 12.
  std::uint8_t  day    = 1;    ///< 1 to 31.
  std::uint8_t  hour   = 0;    ///< 0 to 23.
  std::uint8_t  minute = 0;    ///< 0 to 59.
  std::uint8_t  second = 0;    ///< 0 to 59.

  /// Field by field.
  friend constexpr auto operator==(date_time const &, date_time const &)
    -> bool = default;
};

/// A real-time clock: `init(t)`, `now()`, `set(d, t)`, `alarm(d, t)` and
/// backup registers `backup(i)` / `backup(i, v)`.
/// @tparam T the clock type.
template <typename T>
concept real_time_clock = requires(
  T const &r, date_time const &d, milliseconds t, unsigned i, std::uint32_t v) {
  { r.init(t) } -> std::same_as<result<>>;
  { r.now() } -> std::same_as<date_time>;
  { r.set(d, t) } -> std::same_as<result<>>;
  { r.alarm(d, t) } -> std::same_as<result<>>;
  { r.backup(i) } -> std::same_as<std::uint32_t>;
  { r.backup(i, v) } -> std::same_as<void>;
};

/// A timer that runs on through stop and standby and wakes them:
/// `wakeup(period, t)`, 0 ms for off, and `wakeup_fired()`.
/// @tparam T the clock type.
template <typename T>
concept wakeup_timer = requires(T const &r, milliseconds t) {
  { r.wakeup(t, t) } -> std::same_as<result<>>;
  { r.wakeup_fired() } -> std::same_as<bool>;
};

/// The service the wakeup timer's interrupt calls, each period.
/// @tparam Rtc the platform's clock type.
template <typename Rtc>
struct rtc_wakeup : callback::service<> {};

/// @}
} // namespace erworks::hal
