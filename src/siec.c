/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 *
 * siec.c - Virtual IEC serial bus (SoftIEC).
 *
 * Lets the C64 load programs from and save programs to the
 * Ultimate device's storage the same way it would use a real
 * floppy drive.  Supports LOAD, SAVE, OPEN, CLOSE, CHKIN, and
 * CHKOUT operations.
 */

#include "uci.h"
#include "internal.h"
#include <string.h>

/* SoftIEC command IDs */
#define SIEC_CMD_IDENTIFY      0x01
#define SIEC_CMD_LOAD_SU       0x10
#define SIEC_CMD_LOAD_EX       0x11
#define SIEC_CMD_SAVE          0x12
#define SIEC_CMD_OPEN          0x13
#define SIEC_CMD_CLOSE         0x14
#define SIEC_CMD_CHKIN         0x15
#define SIEC_CMD_CHKOUT        0x16

uci_err_t uci_siec_identify(char *buf, uint16_t max_len) {
    return uci_execute_text_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_IDENTIFY,
                                buf, max_len);
}

uci_err_t uci_siec_load_su(uci_sec_addr_t sec_addr, bool verify, uint16_t load_addr,
                          uint16_t end_addr, const char *filename,
                          uint16_t *start_addr) {
    uint8_t reply[2];
    uint16_t reply_len;
    uci_err_t res;
    bool use_header;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_LOAD_SU);
    if (res != UCI_SUCCESS) return res;
    use_header = (sec_addr != 0 || load_addr == 0);
    uci_write_cmd_byte(use_header ? 1 : 0);
    uci_write_cmd_byte(verify ? 1 : 0);
    uci_write_cmd_byte(load_addr & 0xFF);
    uci_write_cmd_byte((load_addr >> 8) & 0xFF);
    uci_write_cmd_byte(end_addr & 0xFF);
    uci_write_cmd_byte((end_addr >> 8) & 0xFF);
    uci_write_cstr(filename);

    res = uci_execute_cmd_raw(reply, sizeof(reply), &reply_len);
    if (res != UCI_SUCCESS) return res;
    /* Firmware 1.1.0 follows the address with an empty block and another status. */
    if (reply_len < 2) {
        return uci_fail(uci_last_status_buf[0] != '\0'
                        ? UCI_ERR_STATUS : UCI_ERR_HARDWARE);
    }
    if (start_addr) {
        *start_addr = use_header
            ? ((uint16_t)reply[0] | ((uint16_t)reply[1] << 8))
            : load_addr;
    }
    return UCI_SUCCESS;
}

uci_err_t uci_siec_load_ex(uci_sec_addr_t sec_addr, bool verify, uint16_t *end_addr) {
    uci_err_t res;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_LOAD_EX);
    if (res != UCI_SUCCESS) return res;
    uci_write_cmd_byte((uint8_t)sec_addr);
    uci_write_cmd_byte(verify ? 1 : 0);

    res = uci_execute_cmd(NULL, 0, NULL);
    if (res != UCI_SUCCESS) return res;
    if (!verify && end_addr) {
        *end_addr = (uint16_t)(uint8_t)uci_last_status_buf[1] |
                    ((uint16_t)(uint8_t)uci_last_status_buf[2] << 8);
    }
    return UCI_SUCCESS;
}

/* Save a memory block via the SoftIEC interface.
 *
 * NOTE: SoftIEC commands operate directly on the host FAT partition (e.g. /usb0/)
 * rather than mounted D64 images on drive 8, unless the SoftIEC path has been
 * explicitly CD'd into the D64 image using the command channel (secondary address 15)
 * by sending "CD:<path_to_d64>".
 *
 * Saving over an existing file fails with binary status 0x02 unless
 * the name starts with "@:", the Commodore DOS replace syntax.  Firmware 1.1.0
 * accepts that prefix only when the file exists.
 */
uci_err_t uci_siec_save(bool verify, uci_sec_addr_t sec_addr,
                       uint16_t start_addr, uint16_t end_addr,
                       const char *filename) {
    uci_err_t res;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_SAVE);
    if (res != UCI_SUCCESS) return res;
    uci_write_cmd_byte(verify ? 1 : 0);
    uci_write_cmd_byte((uint8_t)sec_addr);
    uci_write_cmd_byte(start_addr & 0xFF);
    uci_write_cmd_byte((start_addr >> 8) & 0xFF);
    uci_write_cmd_byte(end_addr & 0xFF);
    uci_write_cmd_byte((end_addr >> 8) & 0xFF);
    uci_write_cstr(filename);

    return uci_execute_cmd(NULL, 0, NULL);
}

uci_err_t uci_siec_open(uci_sec_addr_t sec_addr, const char *filename) {
    uci_err_t res;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_OPEN);
    if (res != UCI_SUCCESS) return res;
    uci_write_cmd_byte((uint8_t)sec_addr);
    uci_write_cmd_byte(0x00); /* unused */
    uci_write_cstr(filename);
    return uci_execute_cmd(NULL, 0, NULL);
}

uci_err_t uci_siec_close(uci_sec_addr_t sec_addr) {
    uci_err_t res;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_CLOSE);
    if (res != UCI_SUCCESS) return res;
    uci_write_cmd_byte((uint8_t)sec_addr);
    uci_write_cmd_byte(0x00); /* unused */
    return uci_execute_cmd(NULL, 0, NULL);
}

uci_err_t uci_siec_chkin(uci_sec_addr_t sec_addr, uint8_t *prefetch,
                        uint16_t prefetch_max, uint16_t *prefetch_len) {
    uint16_t reply_len;
    uci_err_t res;

    if (prefetch_len) *prefetch_len = 0;
    if (prefetch_max == 0) return UCI_ERR_PARAM;

    res = uci_start_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_CHKIN);
    if (res != UCI_SUCCESS) return res;
    uci_write_cmd_byte((uint8_t)sec_addr);
    uci_write_cmd_byte(0x00); /* unused */

    res = uci_execute_cmd_limit(prefetch, prefetch_max, &reply_len);
    if (res != UCI_SUCCESS) return res;
    if (prefetch_len) *prefetch_len = reply_len;
    return UCI_SUCCESS;
}

uci_err_t uci_siec_chkout(uci_sec_addr_t sec_addr, const uint8_t *data, uint16_t len) {
    return uci_write_data_cmd(UCI_TARGET_SOFTIEC, SIEC_CMD_CHKOUT,
                              (uint8_t)sec_addr, 0x00, data, len);
}

/* High-level SoftIEC Directory Listing */

uci_err_t uci_siec_open_dir(uci_drive_t drive_id) {
    uint8_t title[32];
    uint16_t len;
    uci_err_t res;
    (void)drive_id;

    res = uci_siec_open(UCI_SEC_DIR, "$");
    if (res != UCI_SUCCESS) return res;

    res = uci_siec_chkin(UCI_SEC_DIR, title, sizeof(title), &len);
    if (res == UCI_SUCCESS && len != sizeof(title)) res = UCI_ERR_HARDWARE;
    if (res != UCI_SUCCESS) {
        uci_siec_close(UCI_SEC_DIR);
        return uci_fail(res);
    }
    return UCI_SUCCESS;
}

uci_err_t uci_siec_read_dir(uci_dir_entry_t *entry) {
    uint8_t raw[32];
    uint16_t len;
    uint8_t start, end, i;
    uci_err_t res;

    if (!entry) return UCI_ERR_PARAM;

    res = uci_siec_chkin(UCI_SEC_DIR, raw, sizeof(raw), &len);
    if (res != UCI_SUCCESS) return res;
    if (len == 0) return UCI_ERR_END_OF_LISTING;
    if (len != sizeof(raw)) return uci_fail(UCI_ERR_HARDWARE);

    start = 0;
    while (start < sizeof(raw) && raw[start] != '"') start++;
    if (start == sizeof(raw)) return UCI_ERR_END_OF_LISTING;
    start++;
    end = start;
    while (end < sizeof(raw) && raw[end] != '"') end++;
    if (end == sizeof(raw)) return uci_fail(UCI_ERR_HARDWARE);

    entry->blocks = (uint16_t)raw[2] | ((uint16_t)raw[3] << 8);
    memcpy(entry->filename, raw + start, end - start);
    entry->filename[end - start] = '\0';

    i = (uint8_t)(end + 1);
    while (i < sizeof(raw) &&
           (raw[i] == ' ' || raw[i] == '*')) i++;
    if (i + 3 > sizeof(raw)) return uci_fail(UCI_ERR_HARDWARE);
    memcpy(entry->type, raw + i, 3);
    entry->type[3] = '\0';
    entry->is_dir = (entry->type[0] == 0x44 &&
                     entry->type[1] == 0x49 &&
                     entry->type[2] == 0x52);
    return UCI_SUCCESS;
}

uci_err_t uci_siec_close_dir(void) {
    return uci_siec_close(UCI_SEC_DIR);
}
