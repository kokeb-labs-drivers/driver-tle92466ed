// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file test_documented.cpp
 * @brief The documented figures and limits: configuration defaults and the last accepted value of
 * each range (configuration.md, the register widths), and the reply decoder at run time.
 */
#include <cstdint>

#include "test_harness.hpp"
#include "tle92466ed.hpp"

using tle92466ed::Config;
using tle92466ed::Error;
using tle92466ed::detail::Width;
namespace reg = tle92466ed::reg;
namespace detail = tle92466ed::detail;

namespace {

/// `Config{}` with CH0 in current control, changed by `change`.
bool Accepts(void (*change)(Config&)) {
  Config c{};
  c.channels[0] = tle92466ed::CurrentControlChannel();
  change(c);
  return tle92466ed::Validate(c) == Error::Ok;
}

Error Decoded(uint32_t miso, Width width, bool write) {
  return detail::DecodeReply(miso, 0U, width, write).error;
}

} // namespace

TEST_CASE("documented: the configuration defaults are those of configuration.md") {
  const Config c{};
  CHECK(c.vio == tle92466ed::VioLevel::V5V0);
  CHECK(c.crc_check && c.clock_watchdog && !c.spi_watchdog);
  CHECK_EQ(c.watchdog_reload, 1U);
  CHECK(c.clock == tle92466ed::ClockSource::Internal);
  CHECK_EQ(c.external_clock_khz, 0U);
  CHECK_EQ(c.vbat_uv_code, 0x19U); // 4.05 V
  CHECK_EQ(c.vbat_ov_code, 0xFFU); // 41.3 V
  CHECK_EQ(c.init_timeout_us, 10'000U);
  CHECK_EQ(c.max_retries, 2U);
  CHECK(!c.parallel[0] && !c.parallel[1] && !c.parallel[2]);
}

TEST_CASE("documented: every fault source drives FAULTN by default, EN low does not") {
  const tle92466ed::FaultPinMask m{};
  CHECK_EQ(m.channel_errors, 0x3FU);
  CHECK_EQ(m.channel_warnings, 0x3FU);
  CHECK(!m.en_pin);
  CHECK(m.supply_internal && m.supply_external && m.central_ot_warning && m.central_ot_error);
  CHECK(m.clock_too_slow && m.data_error && m.spi_watchdog);
}

TEST_CASE("documented: a new channel is off and unloaded with the diagnosis defaults") {
  const tle92466ed::ChannelConfig c{};
  CHECK(!c.loaded);
  CHECK(c.mode == tle92466ed::ChannelMode::Off);
  CHECK_EQ(c.on_time_mant, 0U);
  CHECK_EQ(c.icc.min_int_thresh, 0);
  CHECK_EQ(c.icc.period_mant, 0U);
  CHECK_EQ(c.icc.limit, 1023U);
  CHECK_EQ(c.icc.auto_limit, 16U);
  CHECK_EQ(c.icc.int_thresh, 3U);
  CHECK_EQ(c.dither.steps, 0U);
  CHECK_EQ(c.dither.step_size, 0U);
  CHECK(c.diag.current == tle92466ed::DiagCurrent::Ua80);
  CHECK(c.diag.off_state == tle92466ed::OffStateDiag::Enabled);
  CHECK(c.diag.olsg_warning);
  CHECK_EQ(c.diag.olsg_warn_window, 3U);
  CHECK_EQ(c.diag.olsg_timeout, 0U);
}

TEST_CASE("documented: each channel field accepts its largest value and no more") {
  CHECK(Accepts([](Config& c) { c.channels[0].on_time_mant = 1023; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].on_time_mant = 1024; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.ki = 15; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].icc.ki = 16; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.limit = 1023; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].icc.limit = 1024; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.auto_limit = 31; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].icc.auto_limit = 32; }));
  CHECK(Accepts([](Config& c) { c.channels[0].icc.int_thresh = 511; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].icc.int_thresh = 512; }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.mant = 1023; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].dither.mant = 1024; }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.exp = 15; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].dither.exp = 16; }));
  CHECK(Accepts([](Config& c) { c.channels[0].dither.step_size = 4095; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].dither.step_size = 4096; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.ol_relative_eighths = 7; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].diag.ol_relative_eighths = 8; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.ol_fixed = 63; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].diag.ol_fixed = 64; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.olsg_warn_window = 31; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].diag.olsg_warn_window = 32; }));
  CHECK(Accepts([](Config& c) { c.channels[0].diag.olsg_timeout = 63; }));
  CHECK(!Accepts([](Config& c) { c.channels[0].diag.olsg_timeout = 64; }));
}

TEST_CASE("documented: each driver and watchdog range includes its ends") {
  CHECK(Accepts([](Config& c) { c.watchdog_reload = 2047; }));
  CHECK(!Accepts([](Config& c) { c.watchdog_reload = 2048; }));
  CHECK(Accepts([](Config& c) { c.init_timeout_us = 100; }));
  CHECK(!Accepts([](Config& c) { c.init_timeout_us = 99; }));
  CHECK(Accepts([](Config& c) { c.init_timeout_us = 100'000; }));
  CHECK(!Accepts([](Config& c) { c.init_timeout_us = 100'001; }));
  CHECK(Accepts([](Config& c) { c.max_retries = 3; }));
  CHECK(!Accepts([](Config& c) { c.max_retries = 4; }));
}

TEST_CASE("documented: each reason a reply is refused") {
  const uint32_t read = detail::Reply16(0x1234U, false, 0U);
  CHECK_EQ(Decoded(read, Width::Bits16, false), Error::Ok);
  CHECK_EQ(detail::DecodeReply(read, 0U, Width::Bits16, false).data, 0x1234U);
  CHECK_EQ(Decoded(0U, Width::Bits16, false), Error::NoDevice);
  CHECK_EQ(Decoded(0xFFFF'FFFFU, Width::Bits16, false), Error::NoDevice);
  CHECK_EQ(detail::DecodeReply(read, read, Width::Bits16, false).error, Error::NoDevice);
  CHECK_EQ(Decoded(read ^ 0x0100'0000U, Width::Bits16, false), Error::Crc);
  CHECK_EQ(Decoded(read, Width::Bits22, false), Error::ReplyMismatch);
  CHECK_EQ(Decoded(read, Width::Bits16, true), Error::ReplyMismatch);
  const auto critical = detail::DecodeReply(0x0080'00E0U, 0U, Width::Bits16, false);
  CHECK_EQ(critical.error, Error::CriticalFault);
  CHECK_EQ(critical.data, 0xE0U); // the fault flags are kept
}
