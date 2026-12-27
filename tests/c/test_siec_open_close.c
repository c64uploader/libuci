/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

static const uint8_t test_data[] = "SIEC_OPEN_TEST";

int main(void) {
    uint8_t _res;
    char fname[24];

    TEST("SIEC OPEN CLOSE");

    _res = uci_siec_save(false, 1, (uint16_t)test_data,
                         (uint16_t)test_data + sizeof(test_data) - 1,
                         uci_s_au(fname, "UCITESTOPEN"));
    CHECK_EQ(_res, UCI_SUCCESS);

    _res = uci_siec_open(2, uci_s_au(fname, "UCITESTOPEN"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_siec_close(2);
    CHECK_EQ(_res, UCI_SUCCESS);

    PASS();
}
