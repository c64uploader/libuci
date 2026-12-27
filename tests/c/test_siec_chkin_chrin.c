/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

static const uint8_t test_payload[] = "SIEC_CHKIN_TEST_789";
static uint8_t prefetch[64];

int main(void) {
    uint16_t prefetch_len = 0;
    uint8_t _res;
    char fname[24];

    TEST("SIEC CHKIN CHRIN");

    _res = uci_siec_save(false, 1, (uint16_t)test_payload,
                         (uint16_t)test_payload + sizeof(test_payload) - 1,
                         uci_s_au(fname, "UCITESTCHKIN"));
    CHECK_EQ(_res, UCI_SUCCESS);

    _res = uci_siec_open(2, uci_s_au(fname, "UCITESTCHKIN"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_siec_chkin(2, prefetch, sizeof(prefetch), &prefetch_len);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(prefetch_len, sizeof(test_payload) + 1);
    CHECK_EQ(prefetch[0], (uint8_t)(uint16_t)test_payload);
    CHECK_EQ(prefetch[1], (uint8_t)((uint16_t)test_payload >> 8));
    CHECK(memcmp(prefetch + 2, test_payload, sizeof(test_payload) - 1) == 0,
          "DATA MISMATCH");
    CHECK_EQ(uci_siec_close(2), UCI_SUCCESS);

    PASS();
}
