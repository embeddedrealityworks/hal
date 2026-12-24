#pragma once

/// @defgroup wait Wait
/// Runs a sender to its end and returns its outcome, for code that is itself
/// blocking: a bootloader, a file system, `main()` before the application
/// starts.
///
/// @code
/// hal::result<> r = hal::wait(flash.erase(address), 1000 * ms);
/// @endcode
#include <hal/error.hpp>
#include <hal/sender.hpp>
#include <hal/time.hpp>

#include <async/concepts.hpp>
#include <async/just.hpp>
#include <async/let_error.hpp>
#include <async/sync_wait.hpp>
#include <stdx/tuple.hpp>

#include <expected>
#include <type_traits>
#include <utility>

namespace erworks::hal {
/// @addtogroup wait
/// @{

/// Starts s and waits until it completes, but not longer than timeout. The CPU
/// does nothing else but interrupts meanwhile, so never call this from one: s
/// would wait for ever.
/// @return the value of s, its Error, or Error::timeout.
template <async::sender S>
[[nodiscard]] auto wait(S s, milliseconds timeout) {
  Error error  = Error::timeout;
  auto  done   = sealed(std::move(s)) | timeout_after(timeout) |
                 async::let_error([&error](Error e) {
                error = e;
                return async::just_stopped();
                 }) |
                 async::sync_wait();
  using values = std::remove_cvref_t<decltype(*done)>;
  if constexpr (stdx::tuple_size_v<values> == 0) {
    return done ? result<>{} : result<>{std::unexpected(error)};
  } else {
    using T = std::remove_cvref_t<decltype(stdx::get<0>(*done))>;
    return done ? result<T>{stdx::get<0>(*std::move(done))}
                : result<T>{std::unexpected(error)};
  }
}

/// @}
} // namespace erworks::hal
