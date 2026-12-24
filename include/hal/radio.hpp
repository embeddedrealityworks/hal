#pragma once

/// @defgroup radio Radio
/// Packet radios: nRF24L01+, SX1276/SX1262 (LoRa, FSK), CC1101, and the
/// STM32WL's SUBGHZ. Packets in and out; modulation details in the config.
///
/// @code
/// using radio = hal::device::sx1276<hal::spi_controller<mcu::spi1>, cs, reset, dio0>; // devices
/// radio{}.init({.frequency = 868'100'000 * Hz}, 100 * ms);
/// radio{}.send(packet, 1000 * ms);
/// auto n = radio{}.receive(buf, 5000 * ms);           // bytes, or Error::timeout
/// @endcode
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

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
  hertz      frequency = 2'402'000'000U * mp_units::si::hertz; ///< Carrier.
  hertz      bitrate   = 250'000 * mp_units::si::hertz;        ///< Air data rate (LoRa: from SF/BW).
  std::int8_t  power_dbm = 0;                                    ///< Transmit power.
};

/// A radio: `init(config, t)`, `send(packet, t)`, `receive(buffer, t)` (the
/// packet's length; Error::crc for a corrupt one), `rssi()` of the last
/// packet in dBm.
/// @tparam T the radio type.
template <typename T>
concept packet_radio = requires(T const &r, radio_config const &c, std::span<std::byte const> tx,
                                std::span<std::byte> rx, milliseconds t) {
  { r.init(c, t) } -> std::same_as<result<>>;
  { r.send(tx, t) } -> std::same_as<result<>>;
  { r.receive(rx, t) } -> std::same_as<result<std::size_t>>;
  { r.rssi() } -> std::same_as<std::int16_t>;
};

/// @}
} // namespace erworks::hal
