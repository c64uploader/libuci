/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

#define PAYLOAD_LEN 20

static const uint8_t expected[PAYLOAD_LEN] = {
    0x53, 0x49, 0x45, 0x43, 0x5F, 0x4C, 0x4F, 0x41, 0x44, 0x5F,
    0x54, 0x45, 0x53, 0x54, 0x5F, 0x31, 0x32, 0x33, 0x34, 0x35
};
static uint8_t source[PAYLOAD_LEN];
static uint8_t target[PAYLOAD_LEN];

int main(void) {
    uint16_t source_addr = (uint16_t)source;
    uint16_t target_addr = (uint16_t)target;
    uint16_t start_addr, end_addr;
    uint16_t i;
    uint8_t _res;
    char fname[24];

    TEST("SIEC LOAD");

    for (i = 0; i < PAYLOAD_LEN; i++) {
        source[i] = expected[i];
    }
    _res = uci_siec_save(false, 1, source_addr,
                         source_addr + PAYLOAD_LEN,
                         uci_s_au(fname, "UCITESTLOAD"));
    CHECK_EQ(_res, UCI_SUCCESS);

    memset(source, 0, sizeof(source));
    _res = uci_siec_load_su(0, false, 0, 0,
                            uci_s_au(fname, "UCITESTLOAD"),
                            &start_addr);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(start_addr, source_addr);
    _res = uci_siec_load_ex(0, false, &end_addr);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(end_addr, source_addr + PAYLOAD_LEN);
    CHECK(memcmp(source, expected, PAYLOAD_LEN) == 0, "HEADER LOAD");

    memset(target, 0, sizeof(target));
    _res = uci_siec_load_su(0, false, target_addr, 0,
                            uci_s_au(fname, "UCITESTLOAD"),
                            &start_addr);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(start_addr, target_addr);
    _res = uci_siec_load_ex(0, false, &end_addr);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(end_addr, target_addr + PAYLOAD_LEN);
    CHECK(memcmp(target, expected, PAYLOAD_LEN) == 0, "FIXED LOAD");

    _res = uci_siec_load_su(0, false, 0, 0,
                            uci_s_au(fname, "UCITESTMISSING"),
                            &start_addr);
    CHECK(_res != UCI_SUCCESS, "MISSING FILE");

    PASS();
}
