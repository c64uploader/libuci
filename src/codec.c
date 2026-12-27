/*
 * Copyright 2026 The libuci Authors
 * SPDX-License-Identifier: Apache-2.0
 * https://github.com/c64uploader/libuci
 *
 * codec.c - Character encoding conversions for C64.
 *
 * Bridges the gap between the compiler's native encoding
 * (PETSCII under cc65, ASCII under oscar64) and the encoding
 * needed for network protocols, screen output, or firmware.
 *
 * See include/uci_codec.h for the public API.
 */

#include "uci_codec.h"

/* cc65 does not support __noinline; define it away. */
#if defined(__CC65__)
#define __noinline
#endif

/* Characters other than letters that cc65 compiles to a byte different from
 * ASCII: _ \ { } ~ | ` \n \r */
static const unsigned char ascii_bytes[] = {
    0x5F, 0x5C, 0x7B, 0x7D, 0x7E, 0x7C, 0x60, 0x0A, 0x0D
};
static const unsigned char petscii_bytes[] = {
    0xA4, 0xBF, 0xB3, 0xAB, 0xB1, 0xDD, 0xAD, 0x0D, 0x0A
};

static unsigned char translate(unsigned char c, const unsigned char *from,
                               const unsigned char *to) {
    uint8_t i;
    for (i = 0; i < sizeof(ascii_bytes); i++) {
        if (c == from[i]) return to[i];
    }
    return c;
}

static unsigned char ascii_to_petscii(unsigned char c) {
    if (c >= 0x41 && c <= 0x5A) return (unsigned char)(c + 0x80);
    if (c >= 0x61 && c <= 0x7A) return (unsigned char)(c - 0x20);
    return translate(c, ascii_bytes, petscii_bytes);
}

static unsigned char petscii_to_screen(unsigned char c) {
    if (c >= 0x40 && c <= 0x5F) return (unsigned char)(c - 0x40);
    if (c >= 0x60 && c <= 0x7F) return (unsigned char)(c - 0x20);
    if (c >= 0xA0 && c <= 0xBF) return (unsigned char)(c - 0x40);
    if (c >= 0xC0 && c <= 0xFE) return (unsigned char)(c - 0x80);
    return c;
}

/* Single-character conversions */

char uci_c_a(char c) {
#if defined(__CC65__)
    unsigned char uc = (unsigned char)c;
    if (uc >= UCI_UC_MIN && uc <= UCI_UC_MAX) return (char)(uc - 0x80);
    if (uc >= UCI_LC_MIN && uc <= UCI_LC_MAX) return (char)(uc + 0x20);
    return (char)translate(uc, petscii_bytes, ascii_bytes);
#else
    return c;
#endif
}

char uci_c_p(char c) {
#if defined(__CC65__)
    return (char)ascii_to_petscii((unsigned char)c);
#else
    /* oscar64 prints ASCII strings as they are. */
    return c;
#endif
}

char uci_c_s(char c) {
#if defined(__CC65__)
    return (char)petscii_to_screen((unsigned char)c);
#else
    return (char)petscii_to_screen(ascii_to_petscii((unsigned char)c));
#endif
}

char uci_c_su(char c) {
    unsigned char uc = (unsigned char)c;
#if !defined(__CC65__)
    uc = ascii_to_petscii(uc);
#endif
    if (uc >= 0xC1 && uc <= 0xDA) return (char)(uc - 0xC0);
    return (char)petscii_to_screen(uc);
}

char uci_c_au(char c) {
    unsigned char uc = (unsigned char)uci_c_a(c);
    if (uc >= 0x61 && uc <= 0x7A) uc -= 0x20;
    return (char)uc;
}

char uci_c_d(char c) {
    unsigned char uc = (unsigned char)c;
#if defined(__CC65__)
    if (uc >= 0x41 && uc <= 0x5A) return (char)(uc + 0x80);
    if (uc >= 0x61 && uc <= 0x7A) return (char)(uc + 0x60);
    return (char)translate(uc, ascii_bytes, petscii_bytes);
#else
    if (uc >= 0x61 && uc <= 0x7A) return (char)(uc - 0x20);
    if (uc >= 0xC1 && uc <= 0xDA) return (char)(uc - 0x80);
    return c;
#endif
}

/* Buffer conversions: NUL-terminated src */

__noinline char *uci_s_a(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_a(*src++);
    *dst = '\0';
    return out;
}

__noinline char *uci_s_au(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_au(*src++);
    *dst = '\0';
    return out;
}

__noinline char *uci_s_p(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_p(*src++);
    *dst = '\0';
    return out;
}

__noinline char *uci_s_s(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_s(*src++);
    *dst = '\0';
    return out;
}

__noinline char *uci_s_su(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_su(*src++);
    *dst = '\0';
    return out;
}

__noinline char *uci_s_d(char *dst, const char *src) {
    char *out = dst;
    while (*src) *dst++ = uci_c_d(*src++);
    *dst = '\0';
    return out;
}

/* Length-bounded conversions (n bytes, no NUL) */

__noinline char *uci_m_a(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_a(*src++);
    return out;
}

__noinline char *uci_m_au(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_au(*src++);
    return out;
}

__noinline char *uci_m_p(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_p(*src++);
    return out;
}

__noinline char *uci_m_s(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_s(*src++);
    return out;
}

__noinline char *uci_m_su(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_su(*src++);
    return out;
}

__noinline char *uci_m_d(char *dst, const char *src, uint16_t n) {
    char *out = dst;
    while (n--) *dst++ = uci_c_d(*src++);
    return out;
}
