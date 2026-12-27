/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 *
 * The Go harness serves PAYLOAD_LEN bytes over TCP.  They are read with
 * request sizes around the limits of the reply buffer.
 */

#include "harness.h"

#define PAYLOAD_LEN 6000

static uint8_t recv_buf[2000];
static char host[24];

static uint8_t payload_byte(uint16_t offset) {
    return (uint8_t)(offset + (offset >> 8));
}

int main(void) {
    static const uint16_t request_sizes[] = { 893, 894, 895, 2000 };
    uint8_t _res, socket_id;
    uint8_t request_index = 0;
    uint16_t port, bytes_read, total_read = 0;
    uint16_t j;

    TEST("NET TCP LARGE (6000 BYTES)");

    sprintf(host, "%d.%d.%d.%d", HOST_IN[0], HOST_IN[1], HOST_IN[2], HOST_IN[3]);
    port = HOST_IN[4];
    port = (port << 8) | HOST_IN[5];

    printf("  OPEN TCP %s:%u...\n", host, (unsigned int)port);
    _res = uci_net_open_tcp(host, port, &socket_id);
    CHECK_EQ(_res, UCI_SUCCESS);
    CHECK_STATUS_OK();

    while (total_read < PAYLOAD_LEN) {
        uint16_t request_size = request_sizes[request_index];
        request_index = (request_index + 1) & 3;
        _res = uci_net_read_socket(socket_id, recv_buf, request_size,
                                   &bytes_read);
        CHECK_EQ(_res, UCI_SUCCESS);
        CHECK(bytes_read > 0, "NO DATA");
        for (j = 0; j < bytes_read; j++) {
            CHECK_EQ(recv_buf[j], payload_byte(total_read + j));
        }
        total_read += bytes_read;
    }

    CHECK_EQ(total_read, PAYLOAD_LEN);
    _res = uci_net_close_socket(socket_id);
    CHECK_EQ(_res, UCI_SUCCESS);

    PASS();
}
