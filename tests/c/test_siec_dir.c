/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "harness.h"
#include "uci_codec.h"

#define FILE_COUNT 40

static uint8_t payload[4] = { 1, 2, 3, 4 };
static uint8_t seen[FILE_COUNT];
static bool seen_dir;

static void test_name(char *name, uint8_t index) {
    strcpy(name, "UCITEST");
    name[7] = (char)('0' + index / 10);
    name[8] = (char)('0' + index % 10);
    name[9] = '\0';
}

int main(void) {
    uci_dir_entry_t entry;
    char name[16], ascii_name[16], display_name[16];
    char identify[40];
    uint8_t i, count = 0;
    uint8_t _res;

    TEST("SIEC DIR");

    for (i = 0; i < FILE_COUNT; i++) {
        test_name(name, i);
        _res = uci_siec_save(false, UCI_SEC_SAVE, (uint16_t)payload,
                             (uint16_t)payload + sizeof(payload),
                             uci_s_au(ascii_name, name));
        CHECK_EQ(_res, UCI_SUCCESS);
    }

    _res = uci_siec_open_dir(UCI_DRIVE_DEFAULT);
    CHECK_EQ(_res, UCI_SUCCESS);
    for (;;) {
        _res = uci_siec_read_dir(&entry);
        if (_res == UCI_ERR_END_OF_LISTING) break;
        CHECK_EQ(_res, UCI_SUCCESS);
        uci_s_d(display_name, entry.filename);
        if (strncmp(display_name, "UCITEST", 7) != 0) continue;

        if (strcmp(display_name, "UCITESTDIR") == 0) {
            CHECK(entry.is_dir, "NOT DIR");
            CHECK(entry.type[0] == 0x44 && entry.type[1] == 0x49 &&
                  entry.type[2] == 0x52, "BAD TYPE");
            CHECK(!seen_dir, "DUPLICATE DIR");
            seen_dir = true;
            continue;
        }
        CHECK(display_name[7] >= '0' && display_name[7] <= '9',
              "BAD NAME");
        CHECK(display_name[8] >= '0' && display_name[8] <= '9',
              "BAD NAME");
        i = (uint8_t)((display_name[7] - '0') * 10 +
                      display_name[8] - '0');
        CHECK(i < FILE_COUNT, "BAD NAME");
        CHECK(display_name[9] == '\0', "BAD NAME");
        CHECK(!seen[i], "DUPLICATE");
        CHECK_EQ(entry.blocks, 1);
        CHECK(!entry.is_dir, "FILE IS DIR");
        CHECK(entry.type[0] == 0x50 && entry.type[1] == 0x52 &&
              entry.type[2] == 0x47, "BAD TYPE");
        seen[i] = 1;
        count++;
        if (count % 10 == 0) {
            _res = uci_siec_identify(identify, sizeof(identify));
            CHECK_EQ(_res, UCI_SUCCESS);
            CHECK(identify[0] != '\0', "NO IDENTIFY");
        }
    }
    CHECK_EQ(count, FILE_COUNT);
    CHECK(seen_dir, "MISSING DIR");
    for (i = 0; i < FILE_COUNT; i++) {
        CHECK(seen[i], "MISSING FILE");
    }
    CHECK_EQ(uci_siec_close_dir(), UCI_SUCCESS);

    PASS();
}
