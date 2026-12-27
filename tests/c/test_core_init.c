/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

int main(void) {
    uint8_t _res;
    uint16_t base;

    TEST("CORE INIT");

    /* uci_init() already called in TEST_SETUP and checked for success.
     * Verify base address is non-zero. */
    base = uci_get_base();
    printf("  BASE: $%04X\n", base);
    CHECK(base != 0, "WRONG_BASE");

    _res = uci_init_wait(5);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(uci_get_base() == base, "BASE CHANGED");

    PASS();
}
