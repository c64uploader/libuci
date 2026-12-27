/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"
#include "uci_codec.h"

static uint8_t test_data[5000];
static uint8_t read_buf[891];
static uint16_t bytes_read;

static uint8_t test_pattern(uint16_t offset) {
    uint16_t value = offset + 1;
    value = value * 251 + (value >> 3);
    return (uint8_t)(value ^ (value >> 8));
}

int main(void) {
    uint8_t _res;
    uint8_t round;
    uint16_t i, size;
    uint16_t offset;
    const uint16_t sizes[] = { 891, 892, 5000 };

    char path[16], fname[20];

    TEST("DOS WRITE");

    /* Ensure we are in a writable directory */

    printf("  CHDIR /TEMP...\n");
    uci_dos_change_dir(uci_s_au(path, "/TEMP"));

    for (i = 0; i < sizeof(test_data); i++) {
        test_data[i] = test_pattern(i);
    }

    for (round = 0; round < 3; round++) {
        size = sizes[round];
        printf("  WRITE %d BYTES...\n", size);
        _res = uci_dos_open(UCI_FA_WRITE | UCI_FA_CREATE_ALWAYS,
                            uci_s_au(fname, "UCITESTWR.DAT"));
        CHECK_EQ(_res, UCI_SUCCESS);
        _res = uci_dos_write(test_data, size);
        CHECK_EQ(_res, UCI_SUCCESS);
        CHECK_STATUS_OK();
        _res = uci_dos_close();
        CHECK_EQ(_res, UCI_SUCCESS);

        _res = uci_dos_open(UCI_FA_READ, uci_s_au(fname, "UCITESTWR.DAT"));
        CHECK_EQ(_res, UCI_SUCCESS);
        offset = 0;
        while (offset < size) {
            uint16_t request = size - offset;
            if (request > sizeof(read_buf)) {
                request = sizeof(read_buf);
            }
            _res = uci_dos_read(read_buf, request, &bytes_read);
            CHECK_EQ(_res, UCI_SUCCESS);
            CHECK_EQ(bytes_read, request);
            CHECK(memcmp(read_buf, test_data + offset, bytes_read) == 0,
                  "DATA MISMATCH");
            offset += bytes_read;
        }
        _res = uci_dos_close();
        CHECK_EQ(_res, UCI_SUCCESS);
        uci_dos_delete(uci_s_au(fname, "UCITESTWR.DAT"));
    }

    PASS();
}
