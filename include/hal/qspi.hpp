#pragma once

/// @defgroup qspi QSPI
/// Quad/octal SPI interface (QUADSPI, OCTOSPI, XSPI): command phases with
/// their own line counts, indirect transfers, and memory-mapped reads of a
/// flash (then a hal::memory_bank at base()).
///
/// @code
/// template <auto G, hal::qspi_config C>
/// struct qspi { // stm32hal
///   static auto init() -> hal::result<>;
///   static auto transfer(hal::qspi_command const &,
///                        std::span<std::uint8_t const> tx,
///                        std::span<std::uint8_t>       rx,
///                        hal::milliseconds) -> hal::result<>;
///   // mapped mode
///   static auto map(hal::qspi_command const &read) -> hal::result<>;
///   static auto base() -> std::byte const *;
/// };
/// @endcode
///
/// shortcut: host-tested only (stm32hal QUADSPI, OCTOSPI/XSPI/HSPI); no
/// board here has the IP to try it on.
#include <hal/error.hpp>
#include <hal/time.hpp>
#include <hal/units.hpp>

#include <async/completion_tags.hpp>
#include <async/concepts.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>

namespace erworks::hal {
/// @addtogroup qspi
/// @{

/// Data lines a command phase uses; none leaves the phase out.
enum class QspiLines : std::uint8_t { none, single, dual, quad, octal };

/// One command: instruction, address, dummy cycles and data phases, each on its
/// own lines.
struct qspi_command {
  std::uint8_t instruction    = 0;                 ///< Instruction byte.
  QspiLines instruction_lines = QspiLines::single; ///< Instruction phase lines.
  std::uint32_t address       = 0;                 ///< Address.
  std::uint8_t  address_bytes = 3;                 ///< Address bytes: 1 to 4.
  QspiLines     address_lines =
    QspiLines::none;             ///< Address phase lines; none: no address.
  std::uint8_t dummy_cycles = 0; ///< Dummy clocks before the data.
  QspiLines data_lines = QspiLines::none; ///< Data phase lines; none: no data.
};

/// Controller settings.
struct qspi_config {
  hertz max_speed =
    50'000'000 * mp_units::si::hertz; ///< The fastest clock at or under this.
  std::uint8_t size_log2 = 24;        ///< Flash bytes, as 2^n.
};

/// A quad/octal SPI controller: `init()`, `transfer(cmd, tx, rx, t)`,
/// `map(cmd)` into memory-mapped mode and `base()`.
/// @tparam T the controller type.
template <typename T>
concept qspi_bus = requires(T const                      &q,
                            qspi_command const           &c,
                            std::span<std::uint8_t const> tx,
                            std::span<std::uint8_t>       rx,
                            milliseconds                  t) {
  { q.init() } -> std::same_as<result<>>;
  { q.transfer(c, tx, rx, t) } -> std::same_as<result<>>;
  { q.map(c) } -> std::same_as<result<>>;
  { q.base() } -> std::same_as<std::byte const *>;
};

/// A qspi_bus whose DMA moves the data: `read(cmd, rx)` and `write(cmd, tx)`
/// are senders; the spans must live until they complete.
/// @tparam T the controller type.
template <typename T>
concept qspi_stream_bus =
  qspi_bus<T> and requires(T const                      &q,
                           qspi_command const           &c,
                           std::span<std::uint8_t const> tx,
                           std::span<std::uint8_t>       rx) {
    { q.read(c, rx) } -> async::sender_of<async::set_value_t()>;
    { q.write(c, tx) } -> async::sender_of<async::set_value_t()>;
  };

/// @}
} // namespace erworks::hal
