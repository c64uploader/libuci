/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static char time_buf[64];

int main(void) {
    uint8_t set_res, get_res, restore_res;
    uint16_t restore_year;

    TEST("DOS SET TIME");

    /* Set time to 2026-01-15 12:30:45 */
    printf("  SET TIME 2026-01-15 12:30:45...\n");
    set_res = uci_dos_set_time(2026, 1, 15, 12, 30, 45);

    /* Read back time to verify */
    printf("  GET TIME...\n");
    get_res = uci_dos_get_time(0, time_buf, sizeof(time_buf));
    printf("  TIME: %s\n", time_buf);

    restore_year = HOST_IN[0];
    restore_year <<= 8;
    restore_year |= HOST_IN[1];
    printf("  RESTORE CLOCK...\n");
    restore_res = uci_dos_set_time(restore_year, HOST_IN[2], HOST_IN[3],
                                   HOST_IN[4], HOST_IN[5], HOST_IN[6]);

    CHECK_EQ(restore_res, UCI_SUCCESS);
    CHECK_EQ(set_res, UCI_SUCCESS);
    CHECK_EQ(get_res, UCI_SUCCESS);
    CHECK(memcmp(time_buf, "2026/01/15", 10) == 0, "DATE MISMATCH");
    CHECK(time_buf[14] == '3' && time_buf[15] == '0', "MINUTE MISMATCH");
    PASS();
}
