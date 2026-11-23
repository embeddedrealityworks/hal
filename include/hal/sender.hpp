#pragma once

#include <hal/error.hpp>

#include <async/just.hpp>
#include <async/just_result_of.hpp>
#include <async/let_error.hpp>
#include <async/let_value.hpp>
#include <async/sync_wait.hpp>
#include <async/variant_sender.hpp>

#include <utility>

namespace erworks::hal {

// A sender that runs f when started: f's result<T> completes with T on the
// value channel, or its Error on the error channel. Spans f captures must
// outlive the sender.
template <typename F>
[[nodiscard]] auto lift(F f) -> async::sender auto {
  return async::just_result_of(std::move(f)) | async::let_value([](auto r) {
           if constexpr (std::is_void_v<typename decltype(r)::value_type>) {
             return async::make_variant_sender(
               r.has_value(),
               [] {
                 return async::just();
               },
               [r] {
                 return async::just_error(r.error());
               });
           } else {
             return async::make_variant_sender(
               r.has_value(),
               [r] {
                 return async::just(*r);
               },
               [r] {
                 return async::just_error(r.error());
               });
           }
         });
}

// Runs a HAL sender to completion: its value, or the Error it sent.
template <async::sender S>
[[nodiscard]] auto wait(S &&s) {
  Error err{};
  auto  r      = std::forward<S>(s) | async::let_error([&](Error e) {
             err = e;
             return async::just_error(e);
                 }) |
                 async::sync_wait();
  using values = typename decltype(r)::value_type; // stdx::tuple<Ts...>
  if constexpr (values::size() == 0) {
    return r ? result<>{} : result<>{std::unexpected(err)};
  } else {
    using T = std::remove_cvref_t<decltype(r->operator[](stdx::index<0>))>;
    return r ? result<T>{r->operator[](stdx::index<0>)}
             : result<T>{std::unexpected(err)};
  }
}

// Blocking forms of a peripheral's sender operations, through deducing this:
// a peripheral that derives from these gets write_now() for its write() and
// so on, with no CRTP.
struct blocking {
  template <typename... Args>
  auto write_now(this auto &&self, Args &&...args) {
    return wait(self.write(std::forward<Args>(args)...));
  }

  template <typename... Args>
  auto read_now(this auto &&self, Args &&...args) {
    return wait(self.read(std::forward<Args>(args)...));
  }

  template <typename... Args>
  auto write_read_now(this auto &&self, Args &&...args) {
    return wait(self.write_read(std::forward<Args>(args)...));
  }

  template <typename... Args>
  auto transfer_now(this auto &&self, Args &&...args) {
    return wait(self.transfer(std::forward<Args>(args)...));
  }

  template <typename... Args>
  auto send_now(this auto &&self, Args &&...args) {
    return wait(self.send(std::forward<Args>(args)...));
  }

  auto receive_now(this auto &&self) {
    return wait(self.receive());
  }
};

} // namespace erworks::hal
