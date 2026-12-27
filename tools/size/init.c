/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 */

#include "uci.h"

int main(void) {
    return uci_init() == UCI_SUCCESS ? 0 : 1;
}
