/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

static uint8_t attrib;
static char name[48], expected[24], ident[40];

static uci_err_t create_file(const char *filename) {
    uci_err_t res;
    res = uci_dos_open(UCI_FA_WRITE | UCI_FA_CREATE_ALWAYS, filename);
    if (res != UCI_SUCCESS) return res;
    res = uci_dos_write((const uint8_t *)"1", 1);
    if (res != UCI_SUCCESS) return res;
    return uci_dos_close();
}

int main(void) {
    uint8_t _res, found = 0;
    char path[16], file[24], dir[24];

    TEST("DOS DIR STATE");

    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_NO_LISTING);

    uci_dos_change_dir(uci_s_au(path, "/TEMP"));
    _res = uci_dos_create_dir(uci_s_au(dir, "UCITESTDIR"));
    CHECK_EQ(_res, UCI_SUCCESS);
    _res = uci_dos_change_dir(uci_s_au(path, "UCITESTDIR"));
    CHECK_EQ(_res, UCI_SUCCESS);

    _res = uci_dos_open_dir();
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK(uci_last_status_ok(), "EMPTY DIR ERROR");
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_END_OF_LISTING);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_END_OF_LISTING);

    CHECK_EQ(create_file(uci_s_au(file, "UCITESTA.DAT")), UCI_SUCCESS);
    CHECK_EQ(create_file(uci_s_au(file, "UCITESTB.DAT")), UCI_SUCCESS);

    CHECK_EQ(uci_dos_open_dir(), UCI_SUCCESS);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)), UCI_SUCCESS);
    CHECK_EQ(uci_dos_identify(ident, sizeof(ident)), UCI_SUCCESS);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_NO_LISTING);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_NO_LISTING);

    CHECK_EQ(uci_dos_open_dir(), UCI_SUCCESS);
    while ((_res = uci_dos_read_dir(&attrib, name, sizeof(name))) ==
           UCI_SUCCESS) {
        if (strcmp(name, uci_s_au(expected, "UCITESTA.DAT")) == 0 ||
            strcmp(name, uci_s_au(expected, "UCITESTB.DAT")) == 0) {
            found++;
        }
    }
    CHECK_EQ(_res, UCI_ERR_END_OF_LISTING);
    CHECK_EQ(found, 2);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_END_OF_LISTING);
    CHECK_EQ(uci_dos_read_dir(&attrib, name, sizeof(name)),
             UCI_ERR_END_OF_LISTING);

    CHECK_EQ(uci_dos_change_dir(uci_s_au(path, "/TEMP")), UCI_SUCCESS);
    CHECK_EQ(uci_dos_delete(uci_s_au(file, "UCITESTDIR/UCITESTA.DAT")),
             UCI_SUCCESS);
    CHECK_EQ(uci_dos_delete(uci_s_au(file, "UCITESTDIR/UCITESTB.DAT")),
             UCI_SUCCESS);
    CHECK_EQ(uci_dos_delete(uci_s_au(dir, "UCITESTDIR")), UCI_SUCCESS);

    PASS();
}
