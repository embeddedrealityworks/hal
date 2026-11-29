#pragma once

/// @file
/// USB device interface, as a CDC ACM serial port (a VCP over the chip's own
/// USB): descriptors built at compile time from usb_config.
///
/// @code
/// template <auto G, hal::usb_config C>
/// struct usb_cdc {                                         // stm32hal: USB, OTG_FS
///   static void init();                                    // pull-up on, enumerate
///   static auto connected() -> bool;                       // configured, port open
///   static auto write(std::span<std::uint8_t const>, hal::milliseconds) -> hal::result<>;
///   // What arrived, up to rx.size(); 0 bytes in time: Error::timeout.
///   static auto read(std::span<std::uint8_t>, hal::milliseconds)
///     -> hal::result<std::size_t>;
/// };
/// @endcode
///
/// shortcut: CDC only; other classes (HID, MSC) get their own concept when
/// needed.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace erworks::hal {

/// Device descriptor settings.
struct usb_config {
  std::uint16_t    vid          = 0x0483;    ///< Vendor id; ST's, use your own for products.
  std::uint16_t    pid          = 0x5740;    ///< Product id; ST's VCP.
  std::string_view manufacturer = "erworks"; ///< Manufacturer string.
  std::string_view product      = "hal";     ///< Product string.
};

/// A USB CDC serial device: `init()`, `connected()`, `write(tx, t)` and
/// `read(rx, t)` (the bytes that arrived).
/// @tparam T the device type.
template <typename T>
concept usb_serial = requires(T const &u, std::span<std::uint8_t const> tx,
                              std::span<std::uint8_t> rx, milliseconds t) {
  { u.init() } -> std::same_as<void>;
  { u.connected() } -> std::same_as<bool>;
  { u.write(tx, t) } -> std::same_as<result<>>;
  { u.read(rx, t) } -> std::same_as<result<std::size_t>>;
};

} // namespace erworks::hal
