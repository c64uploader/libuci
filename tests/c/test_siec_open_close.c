/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"
#include "uci_codec.h"

static const uint8_t test_data[] = "SIEC_OPEN_TEST";

int main(void) {
    uint8_t _res;
    uint16_t i;
    char path[16], fname[16];

    TEST("SIEC OPEN CLOSE");

    /* Change to /temp where the Go harness creates the D64 */
    printf("  CHDIR /TEMP...\n");
    uci_dos_change_dir(uci_s_au(path, "/TEMP"));

    /* Mount the D64 created by the Go harness */
    printf("  MOUNT DISK ON DRIVE 8...\n");
    _res = uci_dos_mount_disk(8, uci_s_au(fname, "UCITEST.D64"));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    for (i = 0; i < sizeof(test_data); i++) {
        HOST_IN[i] = test_data[i];
    }
    printf("  SIEC SAVE 'UCITEST.PRG'...\n");
    _res = uci_siec_save(false, 1, 0xC008,
                         0xC008 + sizeof(test_data),
                         uci_s_au(fname, "@UCITEST.PRG"));
    CHECK_EQ(_res, UCI_SUCCESS);

    printf("  SIEC OPEN SEC-ADDR=2 'UCITEST.PRG'...\n");
    _res = uci_siec_open(2, uci_s_au(fname, "UCITEST.PRG"));
    CHECK_EQ(_res, UCI_SUCCESS);

    /* Close the channel */
    printf("  SIEC CLOSE SEC-ADDR=2...\n");
    _res = uci_siec_close(2);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    /* Cleanup */
    uci_dos_unmount_disk(8);

    PASS();
}
