/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

static const uint8_t test_payload[] = "SIEC_SAVE_TEST_12345";

int main(void) {
    uint8_t _res;
    char fname[24];

    TEST("SIEC SAVE");

    _res = uci_siec_save(false, 1, (uint16_t)test_payload,
                         (uint16_t)test_payload + sizeof(test_payload) - 1,
                         uci_s_au(fname, "UCITESTSAVE"));
    CHECK_EQ(_res, UCI_SUCCESS);

    _res = uci_siec_save(false, 1, (uint16_t)test_payload,
                         (uint16_t)test_payload + sizeof(test_payload) - 1,
                         uci_s_au(fname, "UCITESTSAVE"));
    CHECK_EQ(_res, UCI_ERR_STATUS);

    _res = uci_siec_save(false, 1, (uint16_t)test_payload,
                         (uint16_t)test_payload + sizeof(test_payload) - 1,
                         uci_s_au(fname, "@:UCITESTSAVE"));
    CHECK_EQ(_res, UCI_SUCCESS);

    PASS();
}
