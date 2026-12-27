/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "uci.h"

int main(void) {
    uint8_t buf[8];
    uint16_t bytes_read;
    uint8_t res;

    res = (uint8_t)uci_init();
    if (res == UCI_SUCCESS) {
        res = (uint8_t)uci_dos_open(UCI_FA_READ, "FILE");
    }
    if (res == UCI_SUCCESS) {
        res = (uint8_t)uci_dos_read(buf, sizeof(buf), &bytes_read);
    }
    uci_dos_close();
    return res == UCI_SUCCESS ? 0 : 1;
}
