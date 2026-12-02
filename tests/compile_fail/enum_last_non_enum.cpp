// SPDX-License-Identifier: MIT
// Copyright (c) 2026 The driver-tle92466ed authors
/**
 * @file enum_last_non_enum.cpp
 * @brief Must NOT compile: `detail::EnumLast` names the last enumerator of an enumeration, so an
 * integer type does not satisfy its constraint (handbook KB-CPP20-005, -026).
 *
 * EXPECT: Enumeration
 */
#include "tle92466ed_detail.hpp"

int main() {
  const tle92466ed::detail::EnumLast<int>* last = nullptr;
  return last == nullptr ? 0 : 1;
}
