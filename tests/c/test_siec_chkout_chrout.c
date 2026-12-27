/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

#define DATA_LEN 1100

static uint8_t test_data[DATA_LEN];
static uint8_t read_buf[DATA_LEN];

int main(void) {
    uint16_t i;
    uint16_t bytes_read;
    uint8_t _res;
    char fname[24];

    TEST("SIEC CHKOUT CHROUT");

    for (i = 0; i < DATA_LEN; i++) {
        test_data[i] = (uint8_t)(i + (i >> 8));
    }

    _res = uci_siec_open(1, uci_s_au(fname, "UCITESTOUT,S,W"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_siec_chkout(1, test_data, sizeof(test_data));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(uci_siec_close(1), UCI_SUCCESS);

    _res = uci_siec_open(2, uci_s_au(fname, "UCITESTOUT"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_siec_chkin(2, read_buf, sizeof(read_buf), &bytes_read);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(bytes_read, DATA_LEN);
    CHECK(memcmp(read_buf, test_data, DATA_LEN) == 0, "DATA MISMATCH");
    CHECK_EQ(uci_siec_close(2), UCI_SUCCESS);

    PASS();
}
