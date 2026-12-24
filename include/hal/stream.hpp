#pragma once

/// @defgroup stream Streams
/// Streams: continuous transfers through a circular DMA buffer, each half
/// handed to app code from the DMA interrupt while the other half moves.
/// Audio, DAC waveforms, ADC scans and camera frames are streams. The app's
/// handler is a type, wired at compile time like a cib component:
///
/// @code
/// struct synth {                                         // a stream_source
///   static void render(std::span<hal::frame<std::int32_t, 2>> half);
/// };
/// using out = hal::audio_out<mcu::spi2, {.rate = 48000 * Hz}, synth,
///                            hal::dma<mcu::dma1, 4, 0>>;  // stm32hal, F4
/// out::start();                       // render() every half, from the irq
/// @endcode
///
/// The handler runs in interrupt context: it must finish within half a
/// buffer and not block. One-shot transfers stay senders (serial
/// async_write).
#include <array>
#include <concepts>
#include <cstddef>
#include <span>

namespace erworks::hal {
/// @addtogroup stream
/// @{

/// One sample per channel: a stereo audio frame, one ADC scan.
/// @tparam S the sample type.
/// @tparam N channels.
template <typename S, std::size_t N>
struct frame {
  std::array<S, N> ch{}; ///< The samples, channel 0 first.

  /// Sample by sample.
  friend constexpr auto operator==(frame const &, frame const &)
    -> bool = default;
};

/// A handler that fills outgoing halves: `H::render(span<F>)`.
/// @tparam H the handler type.
/// @tparam F the frame type.
template <typename H, typename F>
concept stream_source = requires(std::span<F> half) {
  { H::render(half) } -> std::same_as<void>;
};

/// A handler that takes incoming halves: `H::consume(span<F const>)`.
/// @tparam H the handler type.
/// @tparam F the frame type.
template <typename H, typename F>
concept stream_sink = requires(std::span<F const> half) {
  { H::consume(half) } -> std::same_as<void>;
};

/// A running transfer: `start()`, `stop()`, `running()`, and its
/// `frame_type`. Direction comes from the handler it was built with.
/// @tparam T the stream type.
template <typename T>
concept stream = requires(T const &s) {
  typename T::frame_type;
  { s.start() } -> std::same_as<void>;
  { s.stop() } -> std::same_as<void>;
  { s.running() } -> std::same_as<bool>;
};

/// @}
} // namespace erworks::hal
