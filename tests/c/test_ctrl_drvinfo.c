/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static uci_drive_entry_t entries[4];

int main(void) {
    uint8_t _res;
    uint8_t count = 0;
    uint8_t i;

    TEST("CTRL DRVINFO");

    printf("  CURRENT ADDRESSES...\n");
    memset(entries, 0xFF, sizeof(entries));
    _res = uci_ctrl_get_drvinfo(false, entries, 4, &count);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    printf("  DRIVE-COUNT=%d\n", count);
    CHECK(count > 0, "NO ENTRIES");
    CHECK(count <= 4, "TOO MANY");
    for (i = 0; i < count; i++) {
        printf("  DRIVE %d TYPE=%d ID=%d POWER=%d\n",
               i, entries[i].type, entries[i].iec_addr, entries[i].power);
        CHECK(entries[i].power <= 1, "BAD POWER");
    }

    printf("  EFFECTIVE ADDRESSES...\n");
    _res = uci_ctrl_get_drvinfo(true, entries, 4, &count);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(count > 0, "NO ENTRIES");

    memset(entries, 0xFF, sizeof(entries));
    _res = uci_ctrl_get_drvinfo(false, entries, 1, &count);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(count, 1);
    CHECK(entries[1].power == 0xFF, "SECOND TOUCHED");

    CHECK_EQ(uci_ctrl_get_drvinfo(false, NULL, 1, &count), UCI_ERR_PARAM);
    CHECK_EQ(uci_ctrl_get_drvinfo(false, entries, 1, NULL), UCI_ERR_PARAM);

    PASS();
}
