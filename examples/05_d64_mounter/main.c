/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 *
 * examples/05_d64_mounter/main.c - Disk Image Explorer
 *
 * Concept Primer:
 *   D64 files are standard 170 KB 1541 floppy disk images containing 35 tracks of CBM IEC sector data.
 *   The Ultimate can mount an image in a virtual drive, and its DOS target can also open the image
 *   like a directory. This example mounts a D64 disk image into drive 8 and lists the files in it.
 *
 * Demonstrates:
 *   - Drive discovery (uci_ctrl_get_drvinfo)
 *   - Disk image mounting (uci_dos_mount_disk)
 *   - DOS directory listing (uci_dos_change_dir, uci_dos_open_dir, uci_dos_read_dir)
 */

#include <stdio.h>
#include <stdint.h>
#include "uci.h"
#include "uci_codec.h"

/* Disk image to mount - must exist on the Ultimate's storage */
#define D64_PATH "/temp/demo.d64"

/* FAT attribute of the disk name, which is listed before the files */
#define ATTR_VOLUME 0x08

int main(void) {
    uint8_t res;
    uint8_t drv_count = 0;
    uci_drive_entry_t drives[4];
    uint8_t attrib = 0;
    char name[32];
    char path[32];

    printf("*** DISK IMAGE EXPLORER ***\n\n");

    if (uci_init() != UCI_SUCCESS) {
        printf("UCI HARDWARE NOT FOUND!\n");
        return 1;
    }

    /* Step 1: Query available virtual drive units */
    if (uci_ctrl_get_drvinfo(false, drives, 4, &drv_count) == UCI_SUCCESS) {
        printf("VIRTUAL DRIVES DETECTED: %d\n", drv_count);
    }

    /* Step 2: Mount the D64 image to virtual drive 8. */
    printf("MOUNTING: %s\n", D64_PATH);
    uci_s_au(path, D64_PATH);
    res = uci_dos_mount_disk(UCI_DRIVE_8, path);
    if (res != UCI_SUCCESS) {
        printf("MOUNT FAILED: %s\n", uci_last_status());
        return 1;
    }
    printf("MOUNTED ON DRIVE 8\n\n");

    /* Step 3: Enter the image and list its files. */
    res = uci_dos_change_dir(path);
    if (res == UCI_SUCCESS) res = uci_dos_open_dir();
    if (res == UCI_SUCCESS) {
        printf("FILES:\n");
        while ((res = uci_dos_read_dir(&attrib, name, sizeof(name))) == UCI_SUCCESS) {
            if (!(attrib & ATTR_VOLUME)) printf("  %s\n", uci_s_d(name, name));
        }
    }
    if (res != UCI_ERR_END_OF_LISTING) {
        printf("LISTING FAILED: %s\n", uci_last_status());
    }

    /* Clean up */
    uci_dos_unmount_disk(UCI_DRIVE_8);
    if (res != UCI_ERR_END_OF_LISTING) return 1;

    printf("\nDISK EXPLORER COMPLETE!\n");
    return 0;
}
