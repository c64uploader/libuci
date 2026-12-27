/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static char path_buf[128];

int main(void) {
    uint8_t _res;

    TEST("DOS GET PATH");

    /* Get path after init - should be non-empty */
    printf("  GET PATH...\n");
    _res = uci_dos_get_path(path_buf, sizeof(path_buf));
    printf("  PATH: %s\n", path_buf);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();
    CHECK((path_buf) && (path_buf)[0], "EMPTY STRING");

    /* Change to root and verify */
    printf("  CHDIR /...\n");
    _res = uci_dos_change_dir("/");
    CHECK_EQ(_res, UCI_SUCCESS);

    _res = uci_dos_get_path(path_buf, sizeof(path_buf));
    printf("  PATH: %s\n", path_buf);
    CHECK_EQ(_res, UCI_SUCCESS);

    /* Path should start with / */
    if (path_buf[0] != '/') {
        printf("  BAD PREFIX\n");
        FAIL("UNEXPECTED_STATUS");
    }

    PASS();
}
