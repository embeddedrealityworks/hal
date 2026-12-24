#pragma once

/// @defgroup display Displays
/// Displays: pixel panels on SPI/I2C/parallel, character modules, LCD-TFT
/// controllers with a frame buffer in RAM, segment LCD glass, 2D blitters,
/// and touch panels.
///
/// @code
/// struct st7789 {                                // devices
///   using pixel = hal::rgb565;
///   static constexpr std::uint16_t width = 240, height = 320;
///   static auto init() -> async::sender auto;
///   static auto fill(hal::rect, pixel) -> async::sender auto;
///   static auto blit(hal::rect, std::span<pixel const>) -> async::sender auto;
///   static auto flush() -> async::sender auto;   // no-op: drawn at once
/// };
/// @endcode
///
/// Panels with a RAM copy in the MCU (SSD1306, e-paper) draw into it and send
/// it on flush(). Pixels, text and buffers must live until the sender
/// completes. Text, fonts and widgets are middleware, on top of fill and blit.
#include <hal/error.hpp>
#include <hal/time.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace erworks::hal {
/// @addtogroup display
/// @{

/// A position in pixels, from the top left.
struct point {
  std::int16_t x = 0; ///< Column.
  std::int16_t y = 0; ///< Row.

  /// Field by field.
  friend constexpr auto operator==(point const &, point const &)
    -> bool = default;
};

/// A rectangle in pixels.
struct rect {
  std::int16_t  x      = 0; ///< Left column.
  std::int16_t  y      = 0; ///< Top row.
  std::uint16_t width  = 0; ///< Columns.
  std::uint16_t height = 0; ///< Rows.

  /// Field by field.
  friend constexpr auto operator==(rect const &, rect const &)
    -> bool = default;
};

/// 16-bit colour, 5-6-5.
struct rgb565 {
  std::uint16_t v = 0; ///< RRRRRGGGGGGBBBBB.

  /// From 8-bit components.
  static constexpr auto from(std::uint8_t r, std::uint8_t g, std::uint8_t b)
    -> rgb565 {
    return {static_cast<std::uint16_t>(((r & 0xF8U) << 8U) |
                                       ((g & 0xFCU) << 3U) | (b >> 3U))};
  }

  /// Value by value.
  friend constexpr auto operator==(rgb565, rgb565) -> bool = default;
};

/// 24-bit colour.
struct rgb888 {
  std::uint8_t r = 0; ///< Red.
  std::uint8_t g = 0; ///< Green.
  std::uint8_t b = 0; ///< Blue.

  /// Field by field.
  friend constexpr auto operator==(rgb888, rgb888) -> bool = default;
};

/// One bit per pixel: on or off.
struct mono {
  bool on = false; ///< Lit.

  /// Value by value.
  friend constexpr auto operator==(mono, mono) -> bool = default;
};

/// A pixel panel: static `width`, `height`, a `pixel` type, and `init`,
/// `fill(rect, colour)`, `blit(rect, pixels)` (row by row), `flush`.
/// @tparam T the panel type.
template <typename T>
concept pixel_display = requires(T const                           &d,
                                 rect                               r,
                                 typename T::pixel                  p,
                                 std::span<typename T::pixel const> px) {
  { T::width } -> std::convertible_to<std::uint16_t>;
  { T::height } -> std::convertible_to<std::uint16_t>;
  { d.init() } -> async::sender_of<async::set_value_t()>;
  { d.fill(r, p) } -> async::sender_of<async::set_value_t()>;
  { d.blit(r, px) } -> async::sender_of<async::set_value_t()>;
  { d.flush() } -> async::sender_of<async::set_value_t()>;
};

/// A character display: static `columns`, `rows`, and `init`, `clear`,
/// `cursor(column, row)`, `write(text)`.
/// @tparam T the display type.
template <typename T>
concept text_display =
  requires(T const &d, std::uint8_t col, std::uint8_t row, std::string_view s) {
    { T::columns } -> std::convertible_to<std::uint8_t>;
    { T::rows } -> std::convertible_to<std::uint8_t>;
    { d.init() } -> async::sender_of<async::set_value_t()>;
    { d.clear() } -> async::sender_of<async::set_value_t()>;
    { d.cursor(col, row) } -> async::sender_of<async::set_value_t()>;
    { d.write(s) } -> async::sender_of<async::set_value_t()>;
  };

/// Segment LCD glass (LCD controller): static `coms`, `segments`, and
/// `init`, `set(com, segment bits)` into a RAM copy, `update` showing it at
/// the next frame.
/// @tparam T the display type.
template <typename T>
concept segment_display =
  requires(T const &d, unsigned com, std::uint64_t bits, milliseconds t) {
    { T::coms } -> std::convertible_to<unsigned>;
    { T::segments } -> std::convertible_to<unsigned>;
    { d.init(t) } -> std::same_as<result<>>;
    { d.set(com, bits) } -> std::same_as<void>;
    { d.update(t) } -> std::same_as<result<>>;
  };

/// An LCD-TFT controller (LTDC): `init()`, `show(frame buffer)` takes effect
/// at the next vertical blank, `vsync(t)` waits for it.
/// @tparam T the controller type, with a `pixel` type and `width`, `height`.
template <typename T>
concept framebuffer_display =
  requires(T const &d, std::span<typename T::pixel const> fb, milliseconds t) {
    { T::width } -> std::convertible_to<std::uint16_t>;
    { T::height } -> std::convertible_to<std::uint16_t>;
    { d.init() } -> std::same_as<void>;
    { d.show(fb) } -> std::same_as<void>;
    { d.vsync(t) } -> std::same_as<result<>>;
  };

/// A pixel buffer in RAM with its row stride (pixels).
/// @tparam P the pixel type.
template <typename P>
struct surface {
  P            *data   = nullptr; ///< Top-left pixel.
  std::uint16_t stride = 0;       ///< Pixels from one row to the next.
  std::uint16_t width  = 0;       ///< Columns.
  std::uint16_t height = 0;       ///< Rows.
};

/// A 2D engine (DMA2D, GPU2D): `fill(dst, rect, colour)`,
/// `copy(src, rect, dst, at)`, `blend(src, rect, dst, at, alpha)`.
/// @tparam T the engine type, with a `pixel` type.
template <typename T>
concept blitter = requires(T const                   &b,
                           surface<typename T::pixel> s,
                           rect                       r,
                           typename T::pixel          p,
                           point                      at,
                           std::uint8_t               alpha,
                           milliseconds               t) {
  { b.fill(s, r, p, t) } -> std::same_as<result<>>;
  { b.copy(s, r, s, at, t) } -> std::same_as<result<>>;
  { b.blend(s, r, s, at, alpha, t) } -> std::same_as<result<>>;
};

/// A touch panel: `init`, `touch()`, which completes with the point touched
/// or none.
/// @tparam T the panel type.
template <typename T>
concept touch_panel = requires(T const &p) {
  { p.init() } -> async::sender_of<async::set_value_t()>;
  { p.touch() } -> async::sender_of<async::set_value_t(std::optional<point>)>;
};

/// @}
} // namespace erworks::hal
