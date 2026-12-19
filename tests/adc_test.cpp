#include <hal/adc.hpp>

#include <hal/dma.hpp>

#include <boost/ut.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

using boost::ut::expect;
using boost::ut::operator""_test;
namespace hal = erworks::hal;
using mp_units::si::unit_symbols::mV;

namespace {

enum class Channel : std::uint8_t { a, b, broken };
enum class Trigger : std::uint8_t { free_running, timer };

using sample  = std::uint16_t;
using handler = hal::block_handler<sample>;

struct basic_adc : hal::adc {
  using sample_type  = sample;
  using channel_type = Channel;

  int reads = 0;

  auto do_read(Channel channel) -> hal::result<sample> {
    ++reads;
    if (channel == Channel::broken) {
      return std::unexpected{hal::Error::timeout};
    }
    return channel == Channel::a ? sample{0} : sample{4095};
  }

  static constexpr auto full_scale() -> sample {
    return 4095;
  }

  static constexpr auto reference() -> hal::millivolts {
    return 3300 * mV;
  }
};

struct scan_adc : basic_adc {
  using basic_adc::do_read;

  static auto do_read(std::span<const Channel> /*channels*/,
                      std::span<sample> out) -> hal::result<> {
    out[0] = 42;
    return {};
  }
};

struct full_adc : basic_adc {
  using trigger_type = Trigger;

  sample        data = 7;
  hal::result<> start_result;
  hal::result<> stop_result;
  Trigger       trigger   = Trigger::free_running;
  bool          injecting = false;

  auto data_register() -> const volatile sample * {
    return &data;
  }

  auto do_start(std::span<const Channel> /*channels*/, Trigger requested)
    -> hal::result<> {
    trigger = requested;
    return start_result;
  }

  auto do_stop() -> hal::result<> {
    return stop_result;
  }

  auto do_start_injected(std::span<const Channel> channels,
                         Trigger /*trigger*/,
                         handler done) -> hal::result<> {
    injecting = true;
    const std::array<sample, 2> samples{1, 2};
    done(std::span{samples}.first(channels.size()));
    return {};
  }

  auto do_stop_injected() -> hal::result<> {
    injecting = false;
    return {};
  }
};

struct fake_dma : hal::dma {
  using word_type = sample;

  bool                   running = false;
  const volatile sample *source  = nullptr;
  std::span<sample>      buffer;
  handler                on_block;

  auto do_start(const volatile sample *from, std::span<sample> to, handler done)
    -> hal::result<> {
    running  = true;
    source   = from;
    buffer   = to;
    on_block = done;
    return {};
  }

  auto do_stop() -> hal::result<> {
    running = false;
    return {};
  }

  auto do_remaining() const -> std::size_t {
    return buffer.size();
  }

  void fill_half() const {
    const auto half = buffer.first(buffer.size() / 2);
    for (auto &word : half) {
      word = *source;
    }
    on_block(half);
  }
};

static_assert(hal::adc_driver<basic_adc>);
static_assert(!hal::streaming_adc<basic_adc>);
static_assert(!hal::injected_adc<basic_adc>);
static_assert(hal::streaming_adc<full_adc>);
static_assert(hal::injected_adc<full_adc>);
static_assert(hal::dma_driver<fake_dma>);

struct received {
  std::size_t size = 0;
  sample      last = 0;

  auto callback() -> handler {
    return {.function =
              [](void *context, handler::block_type block) {
                auto &self = *static_cast<received *>(context);
                self.size  = block->size();
                self.last  = block->back();
              },
            .context = this};
  }
};

} // namespace

auto main() -> int {
  "single read"_test = [] {
    basic_adc adc;
    expect(adc.read(Channel::b) == hal::result<sample>{sample{4095}});
    expect(adc.read(Channel::broken).error() == hal::Error::timeout);
  };

  "sequence read"_test = [] {
    basic_adc             adc;
    const std::array      channels{Channel::b, Channel::a};
    std::array<sample, 2> out{1, 1};
    expect(adc.read(channels, out).has_value());
    expect(out == std::array<sample, 2>{4095, 0});
  };

  "sequence read rejects a size mismatch"_test = [] {
    basic_adc             adc;
    const std::array      channels{Channel::a, Channel::b};
    std::array<sample, 1> out{};
    expect(adc.read(channels, out).error() == hal::Error::invalid);
    expect(adc.reads == 0);
  };

  "sequence read stops at the first error"_test = [] {
    basic_adc             adc;
    const std::array      channels{Channel::a, Channel::broken, Channel::b};
    std::array<sample, 3> out{};
    expect(adc.read(channels, out).error() == hal::Error::timeout);
    expect(adc.reads == 2);
  };

  "sequence read prefers the scan hook"_test = [] {
    scan_adc              adc;
    const std::array      channels{Channel::a};
    std::array<sample, 1> out{};
    expect(adc.read(channels, out).has_value());
    expect(out[0] == 42);
    expect(adc.reads == 0);
  };

  "voltage"_test = [] {
    basic_adc adc;
    expect(adc.read_voltage(Channel::a).value() == 0 * mV);
    expect(adc.read_voltage(Channel::b).value() == 3300 * mV);
    expect(adc.to_voltage(2048) == 1650 * mV);
    expect(adc.read_voltage(Channel::broken).error() == hal::Error::timeout);
  };

  "stream"_test = [] {
    full_adc              adc;
    fake_dma              dma;
    received              got;
    const std::array      channels{Channel::a, Channel::b};
    std::array<sample, 8> buffer{};
    expect(adc.start(dma, channels, Trigger::timer, buffer, got.callback())
             .has_value());
    expect(dma.running);
    expect(adc.trigger == Trigger::timer);
    dma.fill_half();
    expect(got.size == 4);
    expect(got.last == 7);
    expect(adc.stop(dma).has_value());
    expect(!dma.running);
  };

  "stream rejects bad arguments"_test = [] {
    full_adc              adc;
    fake_dma              dma;
    received              got;
    const std::array      channels{Channel::a, Channel::b};
    std::array<sample, 6> buffer{};
    const auto            start = [&](std::span<const Channel> scan,
                                      std::span<sample> into, handler done) {
      return adc.start(dma, scan, Trigger::timer, into, done);
    };
    const auto invalid = hal::result<>{std::unexpected{hal::Error::invalid}};
    expect(start(channels, buffer, got.callback()) == invalid);
    expect(start({}, buffer, got.callback()) == invalid);
    expect(start(channels, {}, got.callback()) == invalid);
    expect(start(channels, std::span{buffer}.first(4), {}) == invalid);
    expect(!dma.running);
  };

  "stream stops the DMA when the ADC fails"_test = [] {
    full_adc              adc;
    fake_dma              dma;
    received              got;
    const std::array      channels{Channel::a};
    std::array<sample, 2> buffer{};
    adc.start_result = std::unexpected{hal::Error::timeout};
    expect(adc.start(dma, channels, Trigger::timer, buffer, got.callback())
             .error() == hal::Error::timeout);
    expect(dma.source == &adc.data);
    expect(!dma.running);

    adc.start_result = {};
    adc.stop_result  = std::unexpected{hal::Error::timeout};
    expect(adc.start(dma, channels, Trigger::timer, buffer, got.callback())
             .has_value());
    expect(adc.stop(dma).error() == hal::Error::timeout);
    expect(!dma.running);
  };

  "injected"_test = [] {
    full_adc         adc;
    received         got;
    const std::array channels{Channel::a, Channel::b};
    expect(adc.start_injected(channels, Trigger::timer, {}).error() ==
           hal::Error::invalid);
    expect(adc.start_injected({}, Trigger::timer, got.callback()).error() ==
           hal::Error::invalid);
    expect(!adc.injecting);
    expect(
      adc.start_injected(channels, Trigger::timer, got.callback()).has_value());
    expect(adc.injecting);
    expect(got.size == 2);
    expect(got.last == 2);
    expect(adc.stop_injected().has_value());
    expect(!adc.injecting);
  };
}
