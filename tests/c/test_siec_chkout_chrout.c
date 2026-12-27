/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

#define DATA_LEN 1100

static uint8_t test_data[DATA_LEN];
static uint8_t read_buf[512];
static const uint16_t read_sizes[] = { 17, 32, 100, 512 };

int main(void) {
    uint16_t i;
    uint16_t bytes_read;
    uint16_t total_read;
    uint8_t run;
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

    for (run = 0; run < 4; run++) {
        total_read = 0;
        _res = uci_siec_open(2, uci_s_au(fname, "UCITESTOUT"));
        CHECK_EQ(_res, UCI_SUCCESS);
        do {
            _res = uci_siec_chkin(2, read_buf, read_sizes[run], &bytes_read);
            CHECK_EQ(_res, UCI_SUCCESS);
            CHECK(memcmp(read_buf, test_data + total_read, bytes_read) == 0,
                  "DATA MISMATCH");
            total_read += bytes_read;
        } while (bytes_read != 0);
        CHECK_EQ(total_read, DATA_LEN);
        CHECK_EQ(uci_siec_close(2), UCI_SUCCESS);
    }

    PASS();
}
