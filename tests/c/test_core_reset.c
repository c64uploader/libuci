/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static const char *status;

#define RESET_ROUNDS 500

int main(void) {
    uint16_t i;
    uint8_t res;
    char name[48];

    TEST("CORE RESET");

    /* Trigger a reset */
    printf("  RESET...\n");
    uci_reset();

    /* After reset, error flag should be clear */
    if (uci_has_error()) {
        FAIL("UNEXPECTED_ERRFLAG");
    }
    printf("  ERR FLAG: CLEAR\n");

    /* After reset, status should be empty */
    status = uci_last_status();
    printf("  STATUS: '%s'\n", status);
    if (status[0] != '\0') {
        FAIL("UNEXPECTED_STATUS");
    }

    printf("  RESET/IDENTIFY LOOP...\n");
    for (i = 0; i < RESET_ROUNDS; i++) {
        uci_reset();
        res = uci_dos_identify(name, sizeof(name));
        if (res != UCI_SUCCESS || name[0] == '\0') {
            printf("  ROUND %d RES %d\n", i, res);
            FAIL("EMPTY_REPLY");
        }
    }

    PASS();
}
