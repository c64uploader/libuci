/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"
#include "uci_codec.h"

static const char *status;
static uint8_t code;
static uint8_t data[4] = { 1, 2, 3, 4 };
static uint8_t read_buf[4];
static uint16_t bytes_read;

int main(void) {
    uint8_t _res;
    char name[48], fname[24];
    uint16_t start_addr;

    TEST("CORE ERROR STATE");

    /* Deliberately trigger a failing command: open a non-existent file for read */
    printf("  OPEN BAD FILE...\n");
    _res = uci_dos_open(UCI_FA_READ, "NONEXISTENT_FILE_12345.TXT");
    printf("  OPEN: RES=%d\n", _res);

    /* The command should fail (either returned error or set error flag) */
    if (!uci_has_error()) {
        FAIL("UNEXPECTED_ERRFLAG");
    }
    printf("  ERR FLAG: SET\n");

    /* Status should contain an error string */
    status = uci_last_status();
    printf("  STATUS: %s\n", status);
    if (status[0] == '\0') {
        FAIL("UNEXPECTED_STATUS");
    }

    /* Status code should be non-zero */
    code = uci_last_status_code();
    printf("  CODE: %d\n", code);
    if (code == 0) {
        FAIL("WRONG_STATUS_CODE");
    }

    /* uci_last_status_ok() should be false */
    if (uci_last_status_ok()) {
        FAIL("UNEXPECTED_OK");
    }

    _res = uci_dos_identify(name, sizeof(name));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(!uci_has_error(), "ERROR AFTER SUCCESS");
    CHECK(uci_last_status_ok(), "STATUS AFTER SUCCESS");

    uci_dos_change_dir(uci_s_au(fname, "/TEMP"));
    _res = uci_dos_open(UCI_FA_WRITE | UCI_FA_CREATE_ALWAYS,
                        uci_s_au(fname, "UCITESTERR.DAT"));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(uci_dos_write(data, sizeof(data)), UCI_SUCCESS);
    CHECK_EQ(uci_dos_close(), UCI_SUCCESS);
    _res = uci_dos_open(UCI_FA_READ,
                        uci_s_au(fname, "UCITESTERR.DAT"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_dos_read(read_buf, sizeof(read_buf), &bytes_read);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(bytes_read, sizeof(read_buf));
    CHECK(!uci_has_error(), "ERROR AFTER READ");
    CHECK(uci_last_status_ok(), "STATUS AFTER READ");
    CHECK_EQ(uci_dos_close(), UCI_SUCCESS);
    uci_dos_delete(uci_s_au(fname, "UCITESTERR.DAT"));

    _res = uci_siec_load_su(0, false, 0, 0,
                            uci_s_au(fname, "UCITESTMISSING"),
                            &start_addr);
    CHECK(_res != UCI_SUCCESS, "MISSING LOAD OK");
    CHECK(uci_has_error(), "NO SOFTIEC ERROR");
    CHECK(!uci_last_status_ok(), "SOFTIEC STATUS OK");

    PASS();
}
