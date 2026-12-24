#pragma once

/// @defgroup camera Camera
/// Camera port (DCMI, PSSI): frames from a parallel sensor into RAM, as a
/// stream whose frame_type is one row of pixels; the handler gets halves of
/// the frame buffer. Sensor setup (OV7670, OV2640) is a device on I2C
/// (SCCB).
///
/// @code
/// template <auto G, hal::camera_config C, typename Handler>
/// struct camera {                                // stm32hal: DCMI
///   using frame_type = hal::frame<std::uint16_t, C.width>;  // one RGB565 row
///   static void start(); static void stop(); static auto running() -> bool;
/// };
/// @endcode
#include <hal/stream.hpp>

#include <concepts>
#include <cstdint>

namespace erworks::hal {
/// @addtogroup camera
/// @{

/// Capture settings.
struct camera_config {
  std::uint16_t width  = 320;   ///< Pixels per row.
  std::uint16_t height = 240;   ///< Rows per frame.
  bool          jpeg   = false; ///< Compressed stream (length varies).
  bool pclk_rising = true;  ///< Data sampled on the pixel clock's rising edge.
  bool hsync_high  = false; ///< HSYNC's level during line blanking (DCMI HSPOL;
                            ///< PSSI: DE is valid at the other).
  bool vsync_high =
    false; ///< VSYNC's level during frame blanking (DCMI VSPOL).
};

/// A camera port: a stream with a static `settings` (`config` is its cib
/// configuration).
/// @tparam T the port type.
template <typename T>
concept camera_port = stream<T> && requires {
  { T::settings } -> std::convertible_to<camera_config>;
};

/// @}
} // namespace erworks::hal
