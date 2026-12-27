/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 */

#include "harness.h"
#include "uci_codec.h"

static const char native[] = {
    '_', '\\', '{', '}', '~', '|', '`', '\n', '\r',
    'A', 'a', '0', '@', '[', ']', '\0'
};
static const uint8_t ascii[] = {
    0x5F, 0x5C, 0x7B, 0x7D, 0x7E, 0x7C, 0x60, 0x0A, 0x0D,
    0x41, 0x61, 0x30, 0x40, 0x5B, 0x5D, 0x00
};
static const uint8_t upper[] = {
    0x5F, 0x5C, 0x7B, 0x7D, 0x7E, 0x7C, 0x60, 0x0A, 0x0D,
    0x41, 0x41, 0x30, 0x40, 0x5B, 0x5D
};
static const uint8_t screen[] = {
    0x64, 0x7F, 0x73, 0x6B, 0x71, 0x5D, 0x6D, 0x0D, 0x0A,
    0x41, 0x01, 0x30, 0x00, 0x1B, 0x1D
};
static const uint8_t screen_upper[] = {
    0x64, 0x7F, 0x73, 0x6B, 0x71, 0x5D, 0x6D, 0x0D, 0x0A,
    0x01, 0x01, 0x30, 0x00, 0x1B, 0x1D
};
static const char display[] = {
    '_', '\\', '{', '}', '~', '|', '`', '\n', '\r',
    'A', 'A', '0', '@', '[', ']'
};
#define COUNT sizeof(upper)

static char out[sizeof(native)];
static uci_file_info_t info;

int main(void) {
    char path[16], fname[20];
    uint8_t _res;
    uint8_t i;

    TEST("CODEC");

    for (i = 0; i < COUNT; i++) {
        CHECK_EQ(uci_c_a(native[i]), ascii[i]);
        CHECK_EQ(uci_c_au(native[i]), upper[i]);
        CHECK_EQ(uci_c_s(native[i]), screen[i]);
        CHECK_EQ(uci_c_su(native[i]), screen_upper[i]);
        CHECK_EQ(uci_c_p((char)ascii[i]), native[i]);
        CHECK_EQ(uci_c_d((char)ascii[i]), display[i]);
    }

    uci_s_a(out, native);
    CHECK(memcmp(out, ascii, COUNT) == 0, "S A");
    uci_s_au(out, native);
    CHECK(memcmp(out, upper, COUNT) == 0, "S AU");
    uci_s_s(out, native);
    CHECK(memcmp(out, screen, COUNT) == 0, "S S");
    uci_s_su(out, native);
    CHECK(memcmp(out, screen_upper, COUNT) == 0, "S SU");
    uci_s_p(out, (const char *)ascii);
    CHECK(memcmp(out, native, COUNT) == 0, "S P");
    uci_s_d(out, (const char *)ascii);
    CHECK(memcmp(out, display, COUNT) == 0, "S D");

    uci_m_a(out, native, COUNT);
    CHECK(memcmp(out, ascii, COUNT) == 0, "M A");
    uci_m_au(out, native, COUNT);
    CHECK(memcmp(out, upper, COUNT) == 0, "M AU");
    uci_m_s(out, native, COUNT);
    CHECK(memcmp(out, screen, COUNT) == 0, "M S");
    uci_m_su(out, native, COUNT);
    CHECK(memcmp(out, screen_upper, COUNT) == 0, "M SU");
    uci_m_p(out, (const char *)ascii, COUNT);
    CHECK(memcmp(out, native, COUNT) == 0, "M P");
    uci_m_d(out, (const char *)ascii, COUNT);
    CHECK(memcmp(out, display, COUNT) == 0, "M D");

    printf("  CHECK FILE NAME...\n");
    uci_dos_change_dir(uci_s_au(path, "/TEMP"));
    _res = uci_dos_open(UCI_FA_WRITE | UCI_FA_CREATE_ALWAYS,
                        uci_s_au(fname, "CODEC_TEST.DAT"));
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ(uci_dos_close(), UCI_SUCCESS);
    memset(&info, 0xFF, sizeof(info));
    _res = uci_dos_file_stat(fname, &info);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_EQ((uint8_t)info.filename[5], 0x5F);
    uci_dos_delete(fname);

    PASS();
}
