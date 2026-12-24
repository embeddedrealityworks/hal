#pragma once

/// @defgroup power Power
/// Low-power modes and the backup domain.
///
/// @code
/// struct power {                                       // stm32hal: PWR
///   static void sleep();                               // WFI, any interrupt wakes
///   static auto stop(hal::wake_source) -> hal::wake_source; // clocks restored after
///   [[noreturn]] static void standby(hal::wake_source);     // wakes through reset
///   static auto woke_from_standby() -> bool;
/// };
/// struct backup_sram {                                 // BKPSRAM (F4, F7, H7)
///   static void enable();                              // kept on VBAT
///   static auto data() -> std::span<std::byte>;
/// };
/// @endcode
///
/// struct tamp {                                       // TAMP backup registers (G0, G4, H5, L5, U5...)
///   static constexpr unsigned count = 32;
///   static void init();                                // access to the backup domain
///   static auto read(unsigned i) -> std::uint32_t;
///   static void write(unsigned i, std::uint32_t v);
/// };
///
/// The RTC's own backup registers (F1-F4) are in rtc.hpp, the reset cause in
/// the platform's reset_cause().
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup power
/// @{

/// What may end stop or standby; a bit set.
enum class wake_source : std::uint8_t {
  none   = 0,      ///< Nothing (for a result).
  pin    = 1U << 0U, ///< A pin interrupt (EXTI) or a wakeup pin (standby).
  rtc    = 1U << 1U, ///< The RTC alarm or wakeup timer.
  lptim  = 1U << 2U, ///< A low-power timer.
  serial = 1U << 3U, ///< A low-power UART receiving.
  usb    = 1U << 4U, ///< USB resume.
};

/// Union of wake sources.
constexpr auto operator|(wake_source a, wake_source b) -> wake_source {
  return static_cast<wake_source>(static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b));
}
/// Intersection of wake sources.
constexpr auto operator&(wake_source a, wake_source b) -> wake_source {
  return static_cast<wake_source>(static_cast<std::uint8_t>(a) & static_cast<std::uint8_t>(b));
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
