/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"

static uint8_t guard[3];

#define CHECK_ZERO(call) \
    guard[0] = 0xA5; guard[1] = 0x5A; guard[2] = 0xA5; \
    CHECK_EQ((call), UCI_ERR_PARAM); \
    CHECK_EQ(guard[0], 0xA5); CHECK_EQ(guard[1], 0x5A); CHECK_EQ(guard[2], 0xA5); \
    CHECK(!uci_has_error(), "PARAM CHANGED STATE")

int main(void) {
    char *buf = (char *)&guard[1];

    TEST("CORE PARAMS");

    CHECK_ZERO(uci_dos_identify(buf, 0));
    CHECK_ZERO(uci_dos_get_path(buf, 0));
    CHECK_ZERO(uci_dos_get_time(UCI_TIME_FORMAT_DATETIME, buf, 0));
    CHECK_ZERO(uci_dos_copy_home_path(buf, 0));
    CHECK_ZERO(uci_net_identify(buf, 0));
    CHECK_ZERO(uci_ctrl_identify(buf, 0));
    CHECK_ZERO(uci_ctrl_get_hwinfo(UCI_HWINFO_PRODUCT, buf, 0));
    CHECK_ZERO(uci_siec_identify(buf, 0));

    CHECK_EQ(uci_dos_open_dir(), UCI_SUCCESS);
    CHECK_ZERO(uci_dos_read_dir(NULL, buf, 0));

    PASS();
}
