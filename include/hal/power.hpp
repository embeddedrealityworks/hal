#pragma once

/// @defgroup power Power
/// Low-power modes and the backup domain.
///
/// @code
/// struct power { // stm32hal: PWR
///   // WFI, any interrupt wakes
///   static void              sleep();
///   // clocks restored after
///   static auto              stop(hal::wake_source) -> hal::wake_source;
///   // wakes through reset
///   [[noreturn]] static void standby(hal::wake_source);
///   static auto              woke_from_standby() -> bool;
/// };
///
/// struct backup_sram {    // BKPSRAM (F2, F4, F7, H5, H7, U5)
///   static void enable(); // kept on VBAT
///   static auto data() -> std::span<std::byte>;
/// };
///
/// // TAMP backup registers (G0, G4, H5, L5, U5...)
/// struct tamp {
///   static constexpr unsigned count = 32;
///   // access to the backup domain
///   static void               init();
///   static auto               read(unsigned i) -> std::uint32_t;
///   static void               write(unsigned i, std::uint32_t v);
/// };
///
/// struct pvd { // watches the supply voltage
///   static void enable();
///   static auto low() -> bool;
/// };
/// @endcode
///
/// The RTC's own backup registers (F1-F4) are in rtc.hpp, the reset cause in
/// the platform's reset_cause().
#include <nexus/callback.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup power
/// @{

/// What may end stop or standby; a bit set.
enum class wake_source : std::uint8_t {
  none   = 0,        ///< Nothing (for a result).
  pin    = 1U << 0U, ///< A pin interrupt (EXTI) or a wakeup pin (standby).
  rtc    = 1U << 1U, ///< The RTC alarm or wakeup timer.
  lptim  = 1U << 2U, ///< A low-power timer.
  serial = 1U << 3U, ///< A low-power UART receiving.
  usb    = 1U << 4U, ///< USB resume.
};

/// Union of wake sources.
constexpr auto operator|(wake_source a, wake_source b) -> wake_source {
  return static_cast<wake_source>(static_cast<std::uint8_t>(a) |
                                  static_cast<std::uint8_t>(b));
}

/// Intersection of wake sources.
constexpr auto operator&(wake_source a, wake_source b) -> wake_source {
  return static_cast<wake_source>(static_cast<std::uint8_t>(a) &
                                  static_cast<std::uint8_t>(b));
}

/// Power modes: `sleep()`, `stop(sources)` returning what woke it,
/// `standby(sources)` (never returns: wakes through reset), and
/// `woke_from_standby()` after that reset.
/// @tparam T the power type.
template <typename T>
concept power_control = requires(T const &p, wake_source w) {
  { p.sleep() } -> std::same_as<void>;
  { p.stop(w) } -> std::same_as<wake_source>;
  { p.standby(w) } -> std::same_as<void>;
  { p.woke_from_standby() } -> std::same_as<bool>;
};

/// A watch on the supply voltage: `enable()`, `disable()`, and `low()` while
/// it is under the level the platform type sets.
/// @tparam T the monitor type.
template <typename T>
concept supply_monitor = requires(T const &m) {
  { m.enable() } -> std::same_as<void>;
  { m.disable() } -> std::same_as<void>;
  { m.low() } -> std::same_as<bool>;
};

/// The service a supply monitor calls, in interrupt context, when the supply
/// falls under its level.
struct supply_low : callback::service<> {};

/// A pin that shows a device was opened: `enable()`, `disable()`, and `take()`,
/// whether it was since the last call, also while off. Unless the platform type
/// keeps them, that erased the backup registers.
/// @tparam T the pin's type.
template <typename T>
concept tamper_input = requires(T const &p) {
  { p.enable() } -> std::same_as<void>;
  { p.disable() } -> std::same_as<void>;
  { p.take() } -> std::same_as<bool>;
};

/// The service a tamper pin's interrupt calls.
/// @tparam N the pin's number, from 1.
template <unsigned N>
struct tamper_detected : callback::service<> {};

/// RAM kept on VBAT: `enable()`, then `data()`.
/// @tparam T the memory type.
template <typename T>
concept backup_memory = requires(T const &m) {
  { m.enable() } -> std::same_as<void>;
  { m.data() } -> std::same_as<std::span<std::byte>>;
};

/// Registers kept on VBAT: `init()`, `count`, `read(i)`, `write(i, v)`; i
/// past count reads 0 and writes nothing.
/// @tparam T the registers type.
template <typename T>
concept backup_registers = requires(T const &b, unsigned i, std::uint32_t v) {
  { T::count } -> std::convertible_to<unsigned>;
  { b.init() } -> std::same_as<void>;
  { b.read(i) } -> std::same_as<std::uint32_t>;
  { b.write(i, v) } -> std::same_as<void>;
};

/// @}
} // namespace erworks::hal
