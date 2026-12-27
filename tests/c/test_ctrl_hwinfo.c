/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"

static char buf[128];
static uci_sid_info_t sid_info;

int main(void) {
    uint8_t _res;
    uint8_t i;

    TEST("CTRL HWINFO");

    /* Device 0: product string */
    printf("  HWINFO DEVICE 0 (PRODUCT)...\n");
    _res = uci_ctrl_get_hwinfo(UCI_HWINFO_PRODUCT, buf, sizeof(buf));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();
    CHECK((buf) && (buf)[0], "EMPTY STRING");
    printf("  PRODUCT: %s\n", buf);

    /* Device 1: SID configuration via typed struct */
    printf("  HWINFO DEVICE 1 (SID INFO)...\n");
    _res = uci_ctrl_get_sid_info(&sid_info);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();
    printf("  SID COUNT: %d\n", sid_info.count);
    CHECK(sid_info.count > 0, "NO SIDS");
    for (i = 0; i < sid_info.count; i++) {
        printf("  SID $%04X HW=%d\n",
               sid_info.sids[i].base_addr, sid_info.sids[i].is_hardware);
        CHECK(sid_info.sids[i].base_addr >= 0xD400 &&
              sid_info.sids[i].base_addr <= 0xDFFF,
              "SID ADDRESS");
        CHECK(sid_info.sids[i].enabled, "SID DISABLED");
        CHECK_EQ(sid_info.sids[i].model, UCI_SID_MODEL_UNKNOWN);
    }

    PASS();
}
