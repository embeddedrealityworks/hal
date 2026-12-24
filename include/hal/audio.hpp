#pragma once

/// @defgroup audio Audio
/// Digital audio: I2S/SAI ports as streams, and codec control.
///
/// @code
/// template <auto G, hal::audio_config C, typename Handler, typename Dma>
/// struct audio_out {                       // stm32hal: SPI-I2S (F2, F4, F7), SAI
///   static constexpr hal::audio_config settings = C;
///   using frame_type = hal::audio_frame<C>;
///   static void start();                   // clocks, DMA circular, Handler::render
///   static void stop();
///   static auto running() -> bool;
/// };
/// // audio_in<G, C, Handler, Dma>: the same with Handler::consume
/// // (stm32hal: SPDIFRX; a PDM microphone on DFSDM, MDF, ADF; later I2S/SAI in).
///
/// struct wm8731 {                          // devices: control over I2C
///   static auto init(hal::milliseconds) -> hal::result<>;
///   static auto volume(std::int8_t db, hal::milliseconds) -> hal::result<>;
///   static auto mute(bool, hal::milliseconds) -> hal::result<>;
///   static auto input(hal::audio_input, hal::milliseconds) -> hal::result<>;
///   static auto power(bool, hal::milliseconds) -> hal::result<>;
/// };
/// @endcode
///
/// The rate is checked at compile time against the audio clock (PLLI2S,
/// PLLSAI) the cross file sets; a rate it can't make within 0.1% is an error.
/// Codecs without a control port (PCM5102A, CS4344) need only pins.
#include <hal/error.hpp>
#include <hal/stream.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace erworks::hal {
/// @addtogroup audio
/// @{

/// Frame layout on the wire.
enum class audio_format : std::uint8_t {
  i2s,             ///< Philips I2S: MSB one bit after the word select edge.
  left_justified,  ///< MSB on the word select edge.
  right_justified, ///< LSB on the word select edge (SAI, some I2S).
  pcm_short,       ///< PCM/DSP with a one-bit frame sync.
  pcm_long,        ///< PCM/DSP with a one-slot frame sync.
  tdm,             ///< Several slots per frame (SAI): `channels` slots.
};

/// Who drives the bit and word clocks.
enum class audio_role : std::uint8_t {
  controller, ///< The MCU drives BCLK and WS (and MCLK if enabled).
  target,     ///< The codec drives them.
};

/// Port settings.
struct audio_config {
  hertz      rate     = 48'000 * mp_units::si::hertz; ///< Frames per second.
  std::uint8_t bits     = 24;                           ///< 16, 24 or 32 per sample.
  std::uint8_t channels = 2;                            ///< 1, 2, or TDM slots.
  audio_format format   = audio_format::i2s;            ///< Wire layout.
  audio_role   role     = audio_role::controller;       ///< Clock direction.
  bool         mclk     = true;                         ///< Drive MCLK at 256 x rate.
  std::uint16_t frames  = 128;                          ///< Frames per half buffer.
};

/// The frame a port with config C moves: int16_t samples for 16 bits, int32_t
/// (left-aligned) above.
/// @tparam C the port settings.
template <audio_config C>
using audio_frame =
  frame<std::conditional_t<(C.bits <= 16), std::int16_t, std::int32_t>, C.channels>;

/// A codec's analog input.
enum class audio_input : std::uint8_t {
  none, ///< Inputs off.
  line, ///< Line in.
  mic,  ///< Microphone, with its bias and preamp.
};

/// An audio port: a stream with a static `settings` (`config` is its cib configuration).
/// @tparam T the port type.
template <typename T>
concept audio_port = stream<T> && requires {
  { T::settings } -> std::convertible_to<audio_config>;
};

/// A codec's control side: `init`, `volume(dB)` (0 is full scale, negative
/// attenuates), `mute`, `input`, `power`, each with a timeout (they're bus
/// transfers).
/// @tparam T the codec type.
template <typename T>
concept audio_codec = requires(T const &c, std::int8_t db, bool on, audio_input in,
                               milliseconds t) {
  { c.init(t) } -> std::same_as<result<>>;
  { c.volume(db, t) } -> std::same_as<result<>>;
  { c.mute(on, t) } -> std::same_as<result<>>;
  { c.input(in, t) } -> std::same_as<result<>>;
  { c.power(on, t) } -> std::same_as<result<>>;
};

/// @}
} // namespace erworks::hal
