// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Kokeb Labs
/**
 * @file gpio_read_wrong_parameters.cpp
 * @brief Must NOT compile: a `GpioRead` hook with the wrong parameters is a mistake, not "no hook"
 * (handbook KB-CPP20-007).
 *
 * EXPECT: GpioRead hook must be
 */
#include <cstddef>
#include <cstdint>

#include "tle92466ed.hpp"

class WrongHookPort : public tle92466ed::SpiInterface<WrongHookPort> {
public:
  bool EnsureInitialized() noexcept {
    return true;
  }
  bool Transfer(const uint8_t* tx, uint8_t* rx, std::size_t len) noexcept {
    (void)tx;
    (void)rx;
    return len > 0U;
  }
  void DelayUs(uint32_t us) noexcept {
    (void)us;
  }
  bool GpioRead(bool& level) noexcept {
    return level;
  }
};

int main() {
  WrongHookPort port;
  tle92466ed::TLE92466ED<WrongHookPort> driver(port);
  return static_cast<int>(driver.EnsureInitialized().error);
}
