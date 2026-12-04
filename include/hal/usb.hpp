#pragma once

/// @file
/// USB device interfaces: usb_controller, the endpoint-level device
/// controller the middleware `usb` stack runs on, and usb_serial, a CDC ACM
/// serial port (a VCP over the chip's own USB).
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

/// Endpoint transfer type, as in bmAttributes.
enum class usb_ep_type : std::uint8_t { control, iso, bulk, interrupt };

/// What usb_controller::poll() saw. ep is the endpoint address: 0x80 set for
/// IN.
struct usb_event {
  enum kind_t : std::uint8_t {
    none,    ///< Nothing pending.
    reset,   ///< Bus reset: address 0, only EP0 open.
    setup,   ///< A SETUP packet on EP0: read(0, 8 bytes).
    out,     ///< An OUT packet on ep: read() it to take it and re-arm.
    in,      ///< The packet write() gave ep was sent.
    suspend, ///< Bus idle for 3 ms.
    resume,  ///< Bus activity again.
  } kind = none;
  std::uint8_t ep = 0; ///< Endpoint address, for out and in.
};

/// A full-speed USB device controller, polled.
/// - `init()` clocks and powers the peripheral; `connect(on)` the D+ pull-up.
/// - `set_address(a)` right away: call it after SET_ADDRESS's status stage.
/// - `open(ep, type, max_packet)` an endpoint; EP0 is opened on reset.
/// - `stall(ep, on)`; for EP0 both directions, until the next SETUP.
/// - `write(ep, tx)` arms one IN packet (zero length allowed); false while
///   the last one is unsent.
/// - `read(ep, rx)` copies the received packet and re-arms the endpoint; not
///   reading leaves it NAKing (flow control).
/// - `poll()` one event, or none.
/// @tparam T the controller type.
template <typename T>
concept usb_controller = requires(T &u, std::span<std::uint8_t const> tx,
                                  std::span<std::uint8_t> rx, std::uint8_t ep,
                                  std::uint16_t n, bool on) {
  { u.init() } -> std::same_as<void>;
  { u.connect(on) } -> std::same_as<void>;
  { u.set_address(ep) } -> std::same_as<void>;
  { u.open(ep, usb_ep_type::bulk, n) } -> std::same_as<void>;
  { u.stall(ep, on) } -> std::same_as<void>;
  { u.write(ep, tx) } -> std::same_as<bool>;
  { u.read(ep, rx) } -> std::same_as<std::size_t>;
  { u.poll() } -> std::same_as<usb_event>;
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
