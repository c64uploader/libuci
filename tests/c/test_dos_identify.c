/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static char buf[128];

int main(void) {
    uint8_t _res;

    TEST("DOS IDENTIFY");

    printf("  IDENTIFY...\n");
    _res = uci_dos_identify(buf, sizeof(buf));
    printf("  RESULT: %s\n", buf);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();
    CHECK((buf) && (buf)[0], "EMPTY STRING");

    /* Write the identify string to results for debugging */

    PASS();
}
