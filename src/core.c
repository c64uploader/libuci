/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 *
 * core.c - Communication layer for Ultimate Command Interface library.
 *
 * This file handles detecting the Ultimate hardware, initializing
 * the connection, sending commands to the firmware, and receiving
 * back responses.  All other files in this library build on top
 * of the functions defined here.
 */

#include "internal.h"
#include <stddef.h>

/* Global state */

uint16_t uci_base;

bool     uci_error_flag;
char     uci_last_status_buf[64];
bool     uci_dir_stream_active;

/* Helpers */

static bool probe_uci_base(uint16_t base) {
    volatile uint8_t *cmd_reg = (volatile uint8_t *)(base + 1);
    uint8_t val = *cmd_reg;
    return (val == 0xC9 || val == 0x49);
}

static uint8_t uci_parse_text_status_code(const char *status) {
    if (!status) return 255;
    if (status[0] < '0' || status[0] > '9') return 255;
    if (status[1] < '0' || status[1] > '9') return 255;
    if (status[2] != ',') return 255;
    return (uint8_t)((status[0] - '0') * 10 + (status[1] - '0'));
}

/* CIA1 Time-Of-Day wall-clock timer (IRQ-free, turbo-safe) */

#define CIA1_TOD_10TH (*(volatile uint8_t *)0xDC08)
#define CIA1_TOD_SEC  (*(volatile uint8_t *)0xDC09)
#define CIA1_CRB      (*(volatile uint8_t *)0xDC0F)

static uint8_t bcd_next_sec(uint8_t bcd) {
    if ((bcd & 0x0F) < 9) {
        return (uint8_t)(bcd + 1);
    }
    bcd = (uint8_t)((bcd & 0xF0) + 0x10);
    return (bcd >= 0x60) ? 0x00 : bcd;
}

void uci_timer_start(uci_timer_t *t, uint8_t limit_secs) {
    /* Writing TOD_10TH starts a stopped clock without zeroing a running one.
     * Skip if CRB bit 7 is set (alarm-write mode). */
    if ((CIA1_CRB & 0x80) == 0) {
        CIA1_TOD_10TH = CIA1_TOD_10TH;
    }
    /* Reading TOD_10TH first unlatches TOD_SEC if anything read TOD_HR. */
    (void)CIA1_TOD_10TH;
    t->last_sec = CIA1_TOD_SEC;
    t->elapsed_secs = 0;
    t->limit_secs = limit_secs;
    t->fallback = 0;
}

bool uci_timer_expired(uci_timer_t *t) {
    uint8_t sec;
    (void)CIA1_TOD_10TH;
    sec = CIA1_TOD_SEC;

    if (sec != t->last_sec) {
        uint8_t steps = 0;
        while (t->last_sec != sec && steps < 60) {
            t->last_sec = bcd_next_sec(t->last_sec);
            if (t->elapsed_secs < 255) t->elapsed_secs++;
            steps++;
        }
        t->last_sec = sec;
        t->fallback = 0;
    } else {
        if (++t->fallback >= UCI_POLL_LIMIT) {
            return true;
        }
    }
    return (t->elapsed_secs >= t->limit_secs);
}

static uci_err_t uci_reset_common(void) {
    uci_timer_t timer;
    uint8_t status;
    uci_err_t res = UCI_SUCCESS;

    if (uci_base == 0) return uci_fail(UCI_ERR_NO_INTERFACE);

    *(volatile uint8_t *)(uci_base + 0) = CTL_ABORT;
    uci_timer_start(&timer, UCI_CMD_TIMEOUT_SECS);

    /* The firmware clears the handshake late, which could wipe the next command. */
    for (;;) {
        status = *(volatile uint8_t *)(uci_base + 0);
        if (status == 0xFF) {
            res = UCI_ERR_LATCH;
            break;
        }
        if (!(status & STAT_ABORT_PENDING) &&
            (status & STAT_STATE_BITS) == STAT_STATE_IDLE) {
            break;
        }
        if (uci_timer_expired(&timer)) {
            res = UCI_ERR_TIMEOUT;
            break;
        }
        {
            volatile uint16_t delay_c;
            for (delay_c = 0; delay_c < 250; delay_c++);
        }
    }

    if (res == UCI_SUCCESS && (status & STAT_ERROR)) {
        *(volatile uint8_t *)(uci_base + 0) = CTL_CLR_ERR;
    }

    uci_error_flag = (res != UCI_SUCCESS);
    uci_last_status_buf[0] = '\0';
    uci_dir_stream_active = false;
    return res;
}

/* Core API */

uci_err_t uci_init(void) {
    uci_error_flag = false;
    uci_last_status_buf[0] = '\0';
    uci_dir_stream_active = false;

    if (probe_uci_base(0xDF1C)) {
        uci_base = 0xDF1C;
    } else if (probe_uci_base(0xDE1C)) {
        uci_base = 0xDE1C;
    } else if (probe_uci_base(0xDFFC)) {
        uci_base = 0xDFFC;
    } else {
        uci_base = 0;
        return uci_fail(UCI_ERR_NO_INTERFACE);
    }

    return uci_reset_common();
}

uci_err_t uci_init_wait(uint8_t timeout_secs) {
    uci_timer_t timer;
    uci_err_t res;

    uci_timer_start(&timer, timeout_secs);
    for (;;) {
        res = uci_init();
        if (res != UCI_ERR_NO_INTERFACE || uci_timer_expired(&timer)) return res;

        /* Ask the firmware to switch the interface on. */
        *(volatile uint8_t *)0xD038 = 0xAB;
        *(volatile uint8_t *)0xD036 = 0xCD;
    }
}

uint16_t uci_get_base(void) {
    return uci_base;
}

void uci_reset(void) {
    (void)uci_reset_common();
}

bool uci_has_error(void) {
    return uci_error_flag;
}

const char *uci_last_status(void) {
    return uci_last_status_buf;
}

uint8_t uci_last_status_code(void) {
    return uci_parse_text_status_code(uci_last_status_buf);
}

bool uci_last_status_ok(void) {
    return !uci_error_flag;
}

uci_err_t uci_fail(uci_err_t err) {
    uci_error_flag = true;
    return err;
}

/* Low-level handshake */

uci_err_t uci_start_cmd(uci_target_id_t target, uint8_t cmd) {
    uint8_t status;
    uci_timer_t timer;
    bool abort_sent = false;

    if (uci_base == 0) return uci_fail(UCI_ERR_NO_INTERFACE);

    if (uci_dir_stream_active) {
        uci_reset();
    }

    /* Recover to Idle before pushing a new command: clear any latched
     * hardware error, accept stale LAST data, or abort an abandoned
     * multi-block MORE stream. */
    uci_timer_start(&timer, UCI_CMD_TIMEOUT_SECS);
    for (;;) {
        status = *(volatile uint8_t *)(uci_base + 0);
        if (status == 0xFF) return uci_fail(UCI_ERR_LATCH);
        if (status & STAT_ERROR) {
            *(volatile uint8_t *)(uci_base + 0) = CTL_CLR_ERR;
        }
        if (status & STAT_ABORT_PENDING) {
            /* Accepting data now would discard what the abort keeps. */
        } else if ((status & STAT_STATE_BITS) == STAT_STATE_IDLE) {
            break;
        } else if ((status & STAT_STATE_BITS) == STAT_STATE_LAST) {
            *(volatile uint8_t *)(uci_base + 0) = CTL_DATA_ACC;
        } else if ((status & STAT_STATE_BITS) == STAT_STATE_MORE && !abort_sent) {
            *(volatile uint8_t *)(uci_base + 0) = CTL_ABORT;
            abort_sent = true;
        }
        if (uci_timer_expired(&timer)) return uci_fail(UCI_ERR_TIMEOUT);
        {
            volatile uint16_t delay_c;
            for (delay_c = 0; delay_c < 250; delay_c++);
        }
    }

    uci_error_flag = false;
    uci_last_status_buf[0] = '\0';

    *(volatile uint8_t *)(uci_base + 1) = (uint8_t)target;
    *(volatile uint8_t *)(uci_base + 1) = cmd;

    return UCI_SUCCESS;
}

uci_err_t uci_execute_text_cmd(uci_target_id_t target, uint8_t cmd,
                               char *buf, uint16_t max_len) {
    uint16_t reply_len;
    uci_err_t res;

    if (max_len == 0) return UCI_ERR_PARAM;
    res = uci_start_cmd(target, cmd);
    if (res != UCI_SUCCESS) return res;
    res = uci_execute_cmd((uint8_t *)buf, max_len - 1, &reply_len);
    if (res == UCI_SUCCESS) buf[reply_len] = '\0';
    return res;
}

void uci_write_cmd_byte(uint8_t byte) {
    *(volatile uint8_t *)(uci_base + 1) = byte;
}

void uci_write_cmd_bytes(const uint8_t *buf, uint16_t len) {
    uint16_t i;
    for (i = 0; i < len; i++) {
        *(volatile uint8_t *)(uci_base + 1) = buf[i];
    }
}

void uci_write_cstr(const char *str) {
    while (*str) {
        *(volatile uint8_t *)(uci_base + 1) = (uint8_t)*str++;
    }
    *(volatile uint8_t *)(uci_base + 1) = 0;
}

uci_err_t uci_write_data_cmd(uci_target_id_t target, uint8_t cmd,
                             uint8_t param0, uint8_t param1,
                             const uint8_t *buf, uint16_t len) {
    uci_err_t res;
    uint16_t chunk;

    do {
        chunk = (len > UCI_CMD_DATA_MAX) ? UCI_CMD_DATA_MAX : len;
        res = uci_start_cmd(target, cmd);
        if (res != UCI_SUCCESS) return res;
        uci_write_cmd_byte(param0);
        uci_write_cmd_byte(param1);
        uci_write_cmd_bytes(buf, chunk);
        res = uci_execute_cmd(NULL, 0, NULL);
        if (res != UCI_SUCCESS) return res;
        buf += chunk;
        len -= chunk;
    } while (len > 0);

    return UCI_SUCCESS;
}

/* Common protocol engine.  Scatters reply bytes into iovs[0..iov_count-1];
 * each iovec receives up to its cap bytes (buf==NULL discards).  Bytes
 * beyond the last iovec are consumed and discarded.  total_read reports
 * the full number of bytes consumed from the firmware. With limit_read,
 * stop at the first iovec's cap and leave the rest for another command. */
static uci_err_t uci_execute_cmd_v_common(uci_iov_t *iovs, uint8_t iov_count,
                                          uint16_t *total_read, bool check_text_status,
                                          bool limit_read) {
    uint8_t status;
    uint8_t state;
    uci_timer_t timer;
    uint8_t cur_iov = 0;
    uint16_t iov_off = 0;
    uint16_t got = 0;

    if (total_read) *total_read = 0;

    *(volatile uint8_t *)(uci_base + 0) = CTL_PUSH_CMD;

    while (1) {
        uci_timer_start(&timer, UCI_CMD_TIMEOUT_SECS);
        do {
            status = *(volatile uint8_t *)(uci_base + 0);
            if (status == 0xFF) return uci_fail(UCI_ERR_LATCH);
            if ((status & STAT_STATE_BITS) == STAT_STATE_BUSY) {
                if (uci_timer_expired(&timer)) {
                    *(volatile uint8_t *)(uci_base + 0) = CTL_ABORT;
                    return uci_fail(UCI_ERR_TIMEOUT);
                }
                {
                    volatile uint16_t delay_c;
                    for (delay_c = 0; delay_c < 250; delay_c++);
                }
            }
        } while ((status & STAT_STATE_BITS) == STAT_STATE_BUSY);

        if (status & STAT_ERROR) {
            uci_error_flag = true;
        }

        if (status & STAT_STAT_AV) {
            uint16_t s_idx = 0;
            while (*(volatile uint8_t *)(uci_base + 0) & STAT_STAT_AV) {
                uint8_t s_byte = *(volatile uint8_t *)(uci_base + 3);
                if (s_idx < sizeof(uci_last_status_buf) - 1) {
                    uci_last_status_buf[s_idx++] = (char)s_byte;
                }
            }
            uci_last_status_buf[s_idx] = '\0';
        }

        state = status & STAT_STATE_BITS;

        if (state == STAT_STATE_MORE || state == STAT_STATE_LAST) {
            uint16_t block_read = 0;
            while (block_read < UCI_REPLY_BUF_MAX &&
                   (*(volatile uint8_t *)(uci_base + 0) & STAT_DATA_AV) &&
                   (!limit_read || got < iovs[0].cap)) {
                uint8_t r_byte = *(volatile uint8_t *)(uci_base + 2);
                block_read++;
                /* Advance past full iovecs */
                while (cur_iov < iov_count && iov_off >= iovs[cur_iov].cap) {
                    cur_iov++;
                    iov_off = 0;
                }
                if (cur_iov < iov_count) {
                    if (iovs[cur_iov].buf)
                        iovs[cur_iov].buf[iov_off] = r_byte;
                    /* else: NULL-buf iov, discard (already read from volatile register) */
                    iov_off++;
                }
                /* else: iovecs exhausted, byte already drained by volatile read above */
                got++;
            }
            if (limit_read && got >= iovs[0].cap &&
                (*(volatile uint8_t *)(uci_base + 0) & STAT_DATA_AV)) {
                *(volatile uint8_t *)(uci_base + 0) = CTL_ABORT;
                break;
            }
            *(volatile uint8_t *)(uci_base + 0) = CTL_DATA_ACC;
            if (state == STAT_STATE_LAST) {
                break;
            }
        } else {
            return uci_fail(UCI_ERR_HARDWARE);
        }
    }

    if (total_read) *total_read = got;

    if (uci_error_flag) return UCI_ERR_HARDWARE;

    if (check_text_status) {
        /* Success is no status, a binary 0 (SoftIEC) or "00,...". */
        if (uci_last_status_buf[0] != '\0' &&
            !(uci_last_status_buf[0] == '0' && uci_last_status_buf[1] == '0' && uci_last_status_buf[2] == ',')) {
            return uci_fail(UCI_ERR_STATUS);
        }
    }

    return UCI_SUCCESS;
}

uci_err_t uci_execute_cmd(uint8_t *reply_buf, uint16_t reply_max, uint16_t *reply_len) {
    uci_iov_t iov;
    uint16_t total;
    uci_err_t res;
    iov.buf = reply_buf;  iov.cap = reply_max;
    res = uci_execute_cmd_v_common(&iov, 1, &total, true, false);
    if (reply_len) {
        uint16_t n = (total <= reply_max) ? total : reply_max;
        *reply_len = n;
    }
    return res;
}

uci_err_t uci_execute_cmd_raw(uint8_t *reply_buf, uint16_t reply_max, uint16_t *reply_len) {
    uci_iov_t iov;
    uint16_t total;
    uci_err_t res;
    iov.buf = reply_buf;  iov.cap = reply_max;
    res = uci_execute_cmd_v_common(&iov, 1, &total, false, false);
    if (reply_len) {
        uint16_t n = (total <= reply_max) ? total : reply_max;
        *reply_len = n;
    }
    return res;
}

uci_err_t uci_execute_cmd_limit(uint8_t *reply_buf, uint16_t reply_max,
                                uint16_t *reply_len) {
    uci_iov_t iov;
    uint16_t total;
    uci_err_t res;
    iov.buf = reply_buf;
    iov.cap = reply_max;
    res = uci_execute_cmd_v_common(&iov, 1, &total, true, true);
    if (reply_len) *reply_len = total;
    return res;
}

uci_err_t uci_execute_cmd_v(uci_iov_t *iovs, uint8_t iov_count, uint16_t *total_read) {
    return uci_execute_cmd_v_common(iovs, iov_count, total_read, true, false);
}

uci_err_t uci_execute_cmd_v_raw(uci_iov_t *iovs, uint8_t iov_count, uint16_t *total_read) {
    return uci_execute_cmd_v_common(iovs, iov_count, total_read, false, false);
}
