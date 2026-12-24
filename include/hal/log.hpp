#pragma once

/// @defgroup log Logging
/// cib logging backend for targets without an OS. cib's log_fmt stamps each
/// line with std::chrono::steady_clock, which bare metal does not have; this
/// one writes "LEVEL [module]: message\n" into output iterators the
/// platform gives (stm32hal: hal::swo<>::iterator), with fmt only for runtime
/// arguments (cib formats the rest at compile time). The application selects it
/// once, seen by every TU that logs:
///
/// @code
/// template <> inline auto logging::config<> = hal::log::config{sink};
/// template <> inline auto stdx::panic_handler<> = hal::log::trap{};
/// @endcode
#include <log/level.hpp>
#include <log/log.hpp>
#include <log/module.hpp>

#include <stdx/ct_string.hpp>
#include <stdx/tuple.hpp>
#include <stdx/tuple_algorithms.hpp>
#include <stdx/utility.hpp>

#include <fmt/compile.h>
#include <fmt/format.h>

#include <array>
#include <string_view>
#include <type_traits>
#include <utility>

namespace erworks::hal::log {
/// @addtogroup log
/// @{

namespace detail {
  using namespace std::string_view_literals;
  inline constexpr std::array level_text{"MAX"sv,   "FATAL"sv, "ERROR"sv,
                                         "WARN"sv,  "INFO"sv,  "USER1"sv,
                                         "USER2"sv, "TRACE"sv};

  /// fmt has no formatter for enums: log their value.
  template <typename T>
  auto loggable(T const &t) -> decltype(auto) {
    if constexpr (std::is_enum_v<T>) {
      return stdx::to_underlying(t);
    } else {
      return (t);
    }
  }
} // namespace detail

/// The logging::config the application selects: each line goes to every sink.
/// @tparam Sinks output iterators of char (stm32hal: hal::swo<>::iterator).
template <typename... Sinks>
struct config {
  /// Writes one line per call into each sink.
  struct handler {
    /// The output iterators.
    stdx::tuple<Sinks...> sinks;

    /// Writes "LEVEL [module]: message\n"; called by cib's log macros.
    /// @param msg the message, its compile-time text and runtime arguments.
    template <typename Env, typename File, typename Line, typename Msg>
    auto log(File /*file*/, Line /*line*/, Msg const &msg) -> void {
      constexpr auto level =
        detail::level_text[stdx::to_underlying(logging::get_level(Env{}))];
      static constexpr auto module_name =
        stdx::expand(logging::get_module(Env{}));
      constexpr auto        module = std::string_view{module_name};
      static constexpr auto text   = std::string_view{decltype(msg.str)::value};
      constexpr bool        runtime_args = msg.args.size() != 0;
      stdx::for_each(
        [&](auto &out) {
          // Compile-time text is copied: fmt only formats runtime arguments.
          auto const put = [&](std::string_view s) {
            for (char const c : s) {
              *out++ = c;
            }
          };
          put(level);
          put(" [");
          put(module);
          put("]: ");
          if constexpr (runtime_args) {
            msg.args.apply([&](auto const &...args) {
              out = ::fmt::format_to(out, FMT_COMPILE(text),
                                     detail::loggable(args)...);
            });
          } else {
            put(text);
          }
          *out++ = '\n';
        },
        sinks);
    }
  } logger; ///< The handler cib calls.

  /// @param sinks the output iterators.
  constexpr explicit config(Sinks... sinks) : logger{{std::move(sinks)...}} {}
};

/// stdx::panic_handler for CIB_FATAL and CIB_ASSERT: the message is already
/// logged, so stop where a debugger shows it.
struct trap {
  /// Stops: CIB_FATAL, CIB_ASSERT.
  template <typename... Args>
  [[noreturn]] static auto panic(Args &&...) noexcept -> void {
    __builtin_trap();
  }

  /// Stops: the compile-time message form.
  template <stdx::ct_string, typename... Args>
  [[noreturn]] static auto panic(Args &&...) noexcept -> void {
    __builtin_trap();
  }
};

/// @}
} // namespace erworks::hal::log
