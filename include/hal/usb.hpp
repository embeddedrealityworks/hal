#pragma once

/// @defgroup usb USB
/// USB interfaces: usb_controller, the endpoint-level device controller the
/// middleware `usb` stack runs on; usb_host_controller, its host-side
/// counterpart; and usb_serial, a CDC ACM serial port (a VCP over the chip's
/// own USB).
///
/// usb_config holds strings (std::string_view), so it can't be a template
/// argument: it's passed as a value, to init() or to middleware
/// `usb::device`'s constructor.
///
/// @code
/// // middleware usb, on a controller
/// struct usb_cdc {
///   // pull-up on, enumerate
///   void        init(hal::usb_config const &);
///   // configured, port open
///   static auto connected() -> bool;
///   static auto write(std::span<std::uint8_t const>, hal::milliseconds)
///     -> hal::result<>;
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
/// @addtogroup usb
/// @{

/// Device descriptor settings.
struct usb_config {
  std::uint16_t vid = 0x0483; ///< Vendor id; ST's, use your own for products.
  std::uint16_t pid = 0x5740; ///< Product id; ST's VCP.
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

/// A USB device controller, polled; full speed, or see usb_high_speed.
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
concept usb_controller = requires(T                            &u,
                                  std::span<std::uint8_t const> tx,
                                  std::span<std::uint8_t>       rx,
                                  std::uint8_t                  ep,
                                  std::uint16_t                 n,
                                  bool                          on) {
  { u.init() } -> std::same_as<void>;
  { u.connect(on) } -> std::same_as<void>;
  { u.set_address(ep) } -> std::same_as<void>;
  { u.open(ep, usb_ep_type::bulk, n) } -> std::same_as<void>;
  { u.stall(ep, on) } -> std::same_as<void>;
  { u.write(ep, tx) } -> std::same_as<bool>;
  { u.read(ep, rx) } -> std::same_as<std::size_t>;
  { u.poll() } -> std::same_as<usb_event>;
};

/// Bus speed of an attached device.
enum class usb_speed : std::uint8_t {
  low,  ///< 1.5 Mbit/s.
  full, ///< 12 Mbit/s.
  high, ///< 480 Mbit/s.
};

/// A usb_controller that can also run at 480 Mbit/s: `speed()` is what the host
/// settled on, high or full, once it has reset the bus. Bulk endpoints have 512
/// bytes then, else 64.
/// @tparam T the controller type.
template <typename T>
concept usb_high_speed = usb_controller<T> and requires(T const &u) {
  { u.speed() } -> std::same_as<usb_speed>;
};

/// A USB host controller, one root port (OTG FS/HS in host mode, MAX3421E):
/// - `init()`, `connected()`: a device on the port.
/// - `reset_port(t)`: bus reset, gives the device's speed.
/// - `open(ep, max_packet)`: an endpoint's packet size, from its descriptor,
///   and DATA0 again; after SET_CONFIGURATION and after clearing a halt. EP0
///   has 8 bytes from reset_port() on, open(0, n) when the device says more.
/// - `control(addr, setup, data, t)`: a control transfer, data stage in
///   the direction setup[0] bit 7 says; bytes moved.
/// - `transfer(addr, ep, type, data, t)`: bulk/interrupt/iso, direction from
///   ep's bit 7; bytes moved; Error::nack while the device NAKs past t.
/// Both: Error::denied when the device stalls.
/// shortcut: one device, no hub; hubs need split routing per port.
/// @tparam T the controller type.
template <typename T>
concept usb_host_controller = requires(T                               &h,
                                       std::uint8_t                     a,
                                       std::span<std::uint8_t const, 8> s,
                                       std::span<std::uint8_t>          d,
                                       milliseconds                     t) {
  { h.init() } -> std::same_as<void>;
  { h.connected() } -> std::same_as<bool>;
  { h.reset_port(t) } -> std::same_as<result<usb_speed>>;
  { h.open(a, std::uint16_t{}) } -> std::same_as<void>;
  { h.control(a, s, d, t) } -> std::same_as<result<std::size_t>>;
  {
    h.transfer(a, a, usb_ep_type::bulk, d, t)
  } -> std::same_as<result<std::size_t>>;
};

/// A USB CDC serial device: `init(config)`, `connected()`, `write(tx, t)` and
/// `read(rx, t)` (the bytes that arrived).
/// @tparam T the device type.
template <typename T>
concept usb_serial = requires(T                            &u,
                              usb_config const             &c,
                              std::span<std::uint8_t const> tx,
                              std::span<std::uint8_t>       rx,
                              milliseconds                  t) {
  { u.init(c) } -> std::same_as<void>;
  { u.connected() } -> std::same_as<bool>;
  { u.write(tx, t) } -> std::same_as<result<>>;
  { u.read(rx, t) } -> std::same_as<result<std::size_t>>;
};

/// @}
} // namespace erworks::hal
