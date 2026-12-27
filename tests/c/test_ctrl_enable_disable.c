/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static bool powered;

int main(void) {
    uint8_t _res;

    TEST("CTRL ENABLE DISABLE");

    /* Enable drive A */
    printf("  ENABLE A...\n");
    _res = uci_ctrl_enable_disk_a();
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    /* Check power state reflects enabled */
    _res = uci_ctrl_disk_a_power(&powered);
    printf("  A POWER: %d\n", powered);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(powered, "A NOT ON");

    /* Disable drive A */
    printf("  DISABLE A...\n");
    _res = uci_ctrl_disable_disk_a();
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    /* Check power state */
    _res = uci_ctrl_disk_a_power(&powered);
    printf("  A POWER: %d\n", powered);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(!powered, "A NOT OFF");

    /* Enable drive B */
    printf("  ENABLE B...\n");
    _res = uci_ctrl_enable_disk_b();
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    _res = uci_ctrl_disk_b_power(&powered);
    printf("  B POWER: %d\n", powered);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(powered, "B NOT ON");

    /* Disable drive B */
    printf("  DISABLE B...\n");
    _res = uci_ctrl_disable_disk_b();
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    _res = uci_ctrl_disk_b_power(&powered);
    printf("  B POWER: %d\n", powered);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(!powered, "B NOT OFF");

    /* Restore drive A to enabled state */
    uci_ctrl_enable_disk_a();

    PASS();
}
