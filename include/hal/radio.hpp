#pragma once

/// @defgroup radio Radio
/// Packet radios: nRF24L01+, SX1276/SX1262 (LoRa, FSK), CC1101, and the
/// STM32WL's SUBGHZ. Packets in and out; modulation details in the config.
///
/// @code
/// // devices
/// using radio =
///   hal::device::sx1276<hal::spi_controller<mcu::spi1>, cs, reset, dio0>;
/// radio{}.init({.frequency = 868'100'000 * Hz}) |
///   async::seq(radio{}.send(packet));
/// // completes with the length
/// radio{}.receive(buffer) | hal::timeout_after(5000 * ms);
/// @endcode
#include <hal/error.hpp>
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup radio
/// @{

/// Radio settings common to the chips; each driver adds its own
/// (spreading factor, address width...) as template parameters.
struct radio_config {
  hertz frequency = 2'402'000'000U * mp_units::si::hertz; ///< Carrier.
  hertz bitrate =
    250'000 * mp_units::si::hertz; ///< Air data rate (LoRa: from SF/BW).
  std::int8_t power_dbm = 0;       ///< Transmit power.
};

/// A radio: `init(config)`, `send(packet)`, `receive(buffer)` (waits for a
/// packet and completes with its length; Error::crc for a corrupt one),
/// `rssi()` of the last packet in dBm.
/// @tparam T the radio type.
template <typename T>
concept packet_radio = requires(T const                   &r,
                                radio_config const        &c,
                                std::span<std::byte const> tx,
                                std::span<std::byte>       rx) {
  { r.init(c) } -> async::sender_of<async::set_value_t()>;
  { r.send(tx) } -> async::sender_of<async::set_value_t()>;
  { r.receive(rx) } -> async::sender_of<async::set_value_t(std::size_t)>;
  { r.rssi() } -> std::same_as<std::int16_t>;
};

/// @}
} // namespace erworks::hal
