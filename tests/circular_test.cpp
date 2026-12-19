#include <hal/circular.hpp>

#include <hal/dma.hpp>

#include <boost/ut.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

// The ARM bare-metal toolchain has no std::thread.
#if defined(__unix__) || defined(__APPLE__)
#define HAL_TEST_THREADS
#include <thread>
#endif

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;

namespace {

using word = std::uint16_t;
using ring = hal::Circular<word>;

/// Circular DMA writing 1, 2, 3, ... into its buffer.
struct fake_dma : hal::dma {
  using word_type = word;

  std::span<word> buffer;
  std::size_t     position = 0;
  word            next     = 1;

  auto do_start(const volatile word * /*source*/,
                std::span<word> into,
                hal::block_handler<word> /*handler*/) -> hal::result<> {
    buffer   = into;
    position = 0;
    return {};
  }

  static auto do_stop() -> hal::result<> {
    return {};
  }

  auto do_remaining() const -> std::size_t {
    return buffer.size() - position;
  }

  void transfer(std::size_t count) {
    for (; count > 0; --count) {
      buffer[position] = next++;
      position         = (position + 1) % buffer.size();
    }
  }
};

template <std::size_t N>
struct dma_fixture {
  std::array<word, N> memory{};
  ring                buffer{memory};
  fake_dma            dma;

  dma_fixture() {
    const word source = 0;
    expect(dma
             .start(&source, memory,
                    {.function = [](void *, auto) {}, .context = nullptr})
             .has_value());
  }

  auto receive(std::size_t count) -> hal::result<> {
    dma.transfer(count);
    return buffer.track(dma.remaining());
  }
};

const auto invalid = hal::result<>{std::unexpected{hal::Error::invalid}};
const auto overrun = hal::result<>{std::unexpected{hal::Error::overrun}};

template <std::size_t N>
void keeps_order() {
  std::array<word, N> memory{};
  ring                buffer{memory};
  word                in  = 0;
  word                out = 0;
  for (std::size_t round = 0; round < 10 * N; ++round) {
    const std::size_t count = 1 + (round % N);
    for (std::size_t i = 0; i < count; ++i) {
      expect(buffer.push(in++).has_value());
    }
    expect(buffer.size() == count);
    expect(buffer.full() == (count == N));
    for (std::size_t i = 0; i < count; ++i) {
      expect(buffer.pop() == hal::result<word>{out++});
    }
    expect(buffer.empty());
  }
}

} // namespace

auto main() -> int {
  "order is kept across wraps"_test = [] {
    keeps_order<1>();
    keeps_order<5>();
    keeps_order<8>();
  };

  "zero capacity"_test = [] {
    ring buffer{std::span<word>{}};
    expect(buffer.empty());
    expect(buffer.full());
    expect(buffer.push(word{1}).error() == hal::Error::full);
    expect(buffer.pop().error() == hal::Error::empty);
    expect(buffer.track(0) == invalid);
  };

  "full rejects and keeps the data"_test = [] {
    std::array<word, 2> memory{};
    ring                buffer{memory};
    expect(buffer.push(word{1}).has_value());
    expect(buffer.push(word{2}).has_value());
    expect(buffer.push(word{3}).error() == hal::Error::full);
    expect(buffer.pop() == hal::result<word>{word{1}});
    expect(buffer.pop() == hal::result<word>{word{2}});
    expect(buffer.pop().error() == hal::Error::empty);
  };

  "bulk is partial and wraps"_test = [] {
    std::array<word, 5>       memory{};
    ring                      buffer{memory};
    std::array<word, 8>       out{};
    const std::array<word, 8> in{1, 2, 3, 4, 5, 6, 7, 8};
    expect(buffer.push(std::span{in}.first(3)) == 3);
    expect(buffer.pop(std::span{out}.first(3)) == hal::result<std::size_t>{3});
    expect(buffer.push(in) == 5);
    expect(buffer.push(in) == 0);
    expect(buffer.pop(out) == hal::result<std::size_t>{5});
    expect(out == std::array<word, 8>{1, 2, 3, 4, 5, 0, 0, 0});
    expect(buffer.pop(out) == hal::result<std::size_t>{0});
  };

  "zero-copy regions wrap"_test = [] {
    std::array<word, 4> memory{};
    ring                buffer{memory};
    expect(buffer.writable().size() == 4);
    expect(buffer.commit(5) == invalid);
    expect(buffer.commit(3).has_value());
    expect(buffer.readable()->size() == 3);
    expect(buffer.consume(4) == invalid);
    expect(buffer.consume(2).has_value());

    expect(buffer.writable().data() == &memory[3]);
    expect(buffer.writable().size() == 1);
    expect(buffer.commit(1).has_value());
    expect(buffer.writable().data() == memory.data());
    expect(buffer.writable().size() == 2);
    expect(buffer.commit(2).has_value());
    expect(buffer.writable().empty());

    expect(buffer.readable()->data() == &memory[2]);
    expect(buffer.readable()->size() == 2);
    expect(buffer.consume(2).has_value());
    expect(buffer.readable()->data() == memory.data());
    expect(buffer.readable()->size() == 2);
  };

  "track follows the DMA"_test = [] {
    dma_fixture<8> fix;
    word           expected = 1;
    for (const std::size_t count : {3, 1, 4, 2, 2, 4, 4}) {
      expect(fix.receive(count).has_value());
      expect(fix.buffer.size() == count);
      for (std::size_t i = 0; i < count; ++i) {
        expect(fix.buffer.pop() == hal::result<word>{expected++});
      }
    }
  };

  "track accepts zero remaining as a completed lap"_test = [] {
    std::array<word, 4> memory{};
    ring                buffer{memory};
    expect(buffer.track(2).has_value());
    expect(buffer.consume(2).has_value());
    expect(buffer.track(0).has_value());
    expect(buffer.size() == 2);
  };

  "track rejects bad arguments"_test = [] {
    std::array<word, 4> memory{};
    ring                even{memory};
    ring                odd{std::span{memory}.first(3)};
    expect(even.track(5) == invalid);
    expect(odd.track(1) == invalid);
    expect(even.empty());
  };

  "overrun is reported once"_test = [] {
    dma_fixture<8> fix;
    expect(fix.receive(4).has_value());
    expect(fix.receive(3).has_value()); // last half plus what came since
    expect(fix.receive(1) == overrun);  // first half unread, about to go
    expect(fix.buffer.pop().error() == hal::Error::overrun);
    expect(fix.buffer.pop().error() == hal::Error::empty);
    expect(fix.receive(2).has_value());
    expect(fix.buffer.pop() == hal::result<word>{word{9}});
    expect(fix.buffer.pop() == hal::result<word>{word{10}});
  };

  "lag limit is exact"_test = [] {
    dma_fixture<8> fix;
    expect(fix.receive(4).has_value());
    expect(fix.buffer.consume(3).has_value());
    expect(fix.receive(4) == overrun); // 5 unread, 4 allowed

    dma_fixture<8> kept;
    expect(kept.receive(4).has_value());
    expect(kept.buffer.consume(4).has_value());
    expect(kept.receive(4).has_value()); // exactly 4 unread
  };

  "overrun while reading is reported by consume"_test = [] {
    dma_fixture<8> fix;
    expect(fix.receive(4).has_value());
    expect(fix.buffer.readable()->size() == 4);
    expect(fix.receive(4) == overrun);
    expect(fix.buffer.consume(4) == overrun);
    expect(fix.buffer.empty());
  };

  "reset"_test = [] {
    dma_fixture<8> fix;
    expect(fix.receive(4).has_value());
    expect(fix.receive(4) == overrun);
    fix.buffer.reset();
    expect(fix.buffer.pop().error() == hal::Error::empty);
    expect(fix.buffer.writable().data() == fix.memory.data());
  };

#ifdef HAL_TEST_THREADS
  "two threads"_test = [] {
    constexpr std::uint32_t      total = 20'0000;
    std::array<std::uint32_t, 7> memory{};
    hal::Circular<std::uint32_t> buffer{memory};
    std::thread                  producer{[&buffer] {
      for (std::uint32_t i = 0; i < total;) {
        if (buffer.push(i)) {
          ++i;
        } else {
          std::this_thread::yield();
        }
      }
    }};
    std::uint32_t                wrong = 0;
    for (std::uint32_t i = 0; i < total;) {
      if (const auto value = buffer.pop()) {
        wrong += *value == i ? 0 : 1;
        ++i;
      } else {
        std::this_thread::yield();
      }
    }
    producer.join();
    expect(wrong == 0);
    expect(buffer.empty());
  };
#endif
}
