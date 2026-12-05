/*
 * Project: UnDual-SIM Firmware
 * Version: 0.3
 *
 * Copyright (C) 2026 WN3DL
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Licensed under the GNU GPLv3 only (no warranty; see LICENSE).
 * Additional terms under GPLv3 Sec. 7(b) & 7(c) apply (see NOTICE).
 */

#include <C8051F300.h>

unsigned int ETU_TICKS;
unsigned int HALF_ETU_TICKS;
unsigned char idata buffer[112]; 

sbit IO_Phone  = P0^0;  
sbit RST_Phone = P0^1;  
sbit IO_GSM    = P0^5;  
sbit RST_GSM   = P0^6;  

// ==========================================
// Data Type Definitions
// ==========================================
#define T_DATA 0
#define T_FF   1
#define T_00   2
#define T_6F28 3

typedef struct {
    unsigned char df;         // Parent DF: 0x00 (MF), 0x10 (DF_TELECOM 7F10), 0x20 (DF_GSM 7F20), 0x25 (DF_CDMA 7F25)
    unsigned int fid;         // File Identifier (FID)
    unsigned int size;        // Actual file size in bytes (max 65535)
    unsigned char desc;       // File descriptor (buffer[8]: 0x04, 0x0F, 0x11, 0x14)
    unsigned char record_len; // Record length (0 indicates a transparent EF)
    unsigned char type;       // Data generation / fill type
    unsigned char code *data_ptr;
} SIM_FILE;

// ==========================================
// Core Static File Data
// ==========================================
const unsigned char code file_2FE2[] = {0x98, 0x18, 0x03, 0x00, 0x02, 0x21, 0x43, 0x65, 0x87, 0xF0}; 
const unsigned char code file_2F05[] = {0x6A, 0x61, 0x65, 0x6E, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}; 
const unsigned char code file_6F22[] = {0x00, 0x0C, 0x00, 0x15, 0x5F, 0x56, 0x3C, 0x80, 0x53, 0x01}; 
const unsigned char code file_6F2A[] = {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const unsigned char code file_6F2B[] = {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const unsigned char code file_6F31_7F25[] = {0x04, 0xDD, 0xCC, 0xBB, 0xAA, 0x00, 0x00, 0x00};
const unsigned char code file_6F32[] = {0x0F, 0x03, 0x0C, 0x03, 0x3F, 0x00, 0x3C, 0x03, 0x00, 0x00};
const unsigned char code file_6F36[] = {0x08, 0x00, 0x00, 0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, 0x05, 0x00, 0x06, 0x00, 0x07, 0x00};
const unsigned char code file_6F3A[] = {0x05, 0x04};
const unsigned char code file_6F44[] = {0x0B, 0x9A, 0x1A, 0x32, 0x54, 0x76, 0xF8, 0xFF, 0xFF, 0x00, 0x00};
const unsigned char code file_6F55[] = {0x2A, 0x09, 0x00};
const unsigned char code file_6F56[] = {0x40, 0x80, 0x80};
const unsigned char code file_6F57[] = {0x11, 0x0F, 0x34, 0x34, 0x30, 0x37, 0x31, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const unsigned char code file_6FE4[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
const unsigned char code file_6FE5[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF};
const unsigned char code file_6FE6[] = {0x6F, 0xE5, 0x6F, 0xE4};
const unsigned char code file_6FED[] = {0x30, 0x00, 0x00, 0x00, 0x00};
const unsigned char code file_6FEF[] = {0x02, 0xAF, 0xC4, 0x59, 0xFF, 0x53, 0x70, 0xD9, 0x4E, 0xC0, 0xAF, 0x47, 0xF0, 0xBC, 0x07, 0xC1, 0xEB, 0x00, 0x00, 0x00, 0x00, 0x00};

const unsigned char code rec_6F28_1[] = {0x30, 0x30, 0xFF, 0xFF, 0x00};
const unsigned char code val_00[] = {0x00};
const unsigned char code val_01[] = {0x01};
const unsigned char code val_02[] = {0x02};
const unsigned char code val_03[] = {0x03};
const unsigned char code val_07[] = {0x07};
const unsigned char code val_11[] = {0x11};

const unsigned char code file_6FE9_0100[256] = {
0xAC, 0x2C, 0x33, 0x37, 0xF3, 0xB5, 0x72, 0x95, 0xF4, 0x3A, 0xAE, 0x2F, 0x3B, 0x39, 0xF2, 0xC4,
0x36, 0xC2, 0xAC, 0x3F, 0xAB, 0x36, 0x61, 0x72, 0xA7, 0xF3, 0x6E, 0xC8, 0xA5, 0x21, 0xF2, 0x68,
0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6,
0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00,
0x8F, 0xCF, 0x72, 0x9F, 0xB4, 0x66, 0xFD, 0x56, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F,
0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84,
0x9B, 0xCA, 0x5E, 0xC8, 0x43, 0x74, 0x9D, 0xC8, 0x19, 0xE8, 0xDE, 0x71, 0x3F, 0xF0, 0x67, 0xE7,
0x33, 0x37, 0xF2, 0xB5, 0x72, 0x95, 0xF4, 0x3A, 0xAE, 0x2F, 0x3B, 0x39, 0xF2, 0xB5, 0x1F, 0xC7,
0xA2, 0x21, 0xFD, 0x62, 0x74, 0x65, 0xA0, 0xAA, 0x2E, 0xC3, 0xEE, 0x65, 0xE8, 0x18, 0x03, 0x00,
0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B
};

const unsigned char code file_6FE9_0200[256] = {
0x74, 0x92, 0xF0, 0x38, 0xA9, 0x29, 0x31, 0x33, 0xF6, 0xB1, 0x76, 0x91, 0xF8, 0x36, 0xA8, 0x58,
0x75, 0x6E, 0xA7, 0xB4, 0x73, 0x88, 0xA2, 0x7D, 0xFD, 0x6F, 0x2D, 0x6E, 0xA7, 0xAA, 0x2A, 0xD6,
0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00,
0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F,
0xD5, 0x53, 0x31, 0x39, 0xB6, 0xED, 0x25, 0xE8, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84,
0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0xD8, 0x6C, 0x5E, 0xF0, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7
};

const unsigned char code file_6FE9_0300[256] = {
0x37, 0x34, 0xF2, 0xB3, 0x71, 0x97, 0xF2, 0x3C, 0xAC, 0x2D, 0x35, 0x37, 0xFA, 0xBD, 0x70, 0xE6,
0xA5, 0x79, 0xA8, 0x2B, 0x2D, 0x65, 0xB8, 0xF3, 0x25, 0xC4, 0xEE, 0x61, 0xFD, 0x36, 0x69, 0x70,
0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F,
0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84,
0x05, 0xFC, 0xB7, 0x6A, 0xFA, 0x28, 0x4E, 0x4C, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6,
0xFB, 0x88, 0xBE, 0x42, 0xD8, 0x7D, 0x51, 0x57, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0xA1, 0xE0, 0x6E, 0xC3, 0xBA, 0x78, 0xFD, 0x7A, 0x2D, 0x6E, 0xA7, 0xAA, 0x2A, 0xD6, 0xC0, 0x0F,
0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0xA8, 0x7B, 0xEC, 0x68, 0x39, 0x2F, 0xED, 0xE9, 0x25, 0xC8, 0xB5, 0x3D, 0xA8, 0x28, 0x37, 0x2E,
0xA7, 0xFE, 0x37, 0xC3, 0xA2, 0x21, 0xF6, 0x7D, 0x2D, 0x6A, 0xB2, 0xAB, 0x23, 0xC1, 0xA9, 0x22,
0xFA, 0x71, 0x6D, 0x2F, 0xB6, 0xEB, 0x30, 0xD6, 0xA1, 0x68, 0xFD, 0x36, 0x60, 0x67, 0xAB, 0x84,
0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59
};

const unsigned char code file_6FE9_0400[256] = {
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x19, 0xF9, 0xD3, 0xBC, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0xA8, 0x2F, 0x33, 0x31, 0xF0, 0xB7, 0x74, 0x93, 0xF6, 0x38, 0xA0, 0x21, 0x33, 0x31, 0xC2, 0x84,
0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6,
0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00,
0xAA, 0xF0, 0x34, 0xD6, 0xFA, 0x20, 0xB7, 0x71, 0x6E, 0x75, 0xB6, 0xE8, 0x6E, 0xC3, 0xBA, 0x78,
0xFD, 0x7A, 0x2D, 0x6E, 0xA7, 0xAA, 0x2A, 0xD6, 0xEF, 0x6C, 0xFF, 0x71, 0x31, 0x30, 0xF2, 0xB5,
0x6F, 0xD3, 0xB4, 0x63, 0xC7, 0x75, 0x66, 0x6E, 0xB7, 0xAA, 0x23, 0xC1, 0xA9, 0x0F, 0x98, 0x18,
0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF
};

/*
 * Encoded 256-byte data block (decoded content begins with
 * "UnDual-SIM_FW-<Version>@WN3DL.2026").
 * Under GPLv3 Sec. 7(b) & 7(c) (see NOTICE), you may freely modify and
 * re-encrypt this block, provided "WN3DL.2026" remains intact and any
 * modifications are marked.
 */
const unsigned char code file_6FE9_0500[256] = {
0x97, 0xEA, 0x04, 0xD3, 0xA1, 0x63, 0xB5, 0x4B, 0x4A, 0x4D, 0x9D, 0xC2, 0x17, 0x8B, 0xF0, 0x21,
0xAB, 0x58, 0x54, 0x4E, 0xF1, 0xC0, 0x0C, 0x88, 0xF2, 0x3F, 0xAA, 0x2E, 0x03, 0x00, 0xC2, 0x84,
0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6,
0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00,
0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F,
0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84,
0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18, 0x03, 0x00, 0xC2, 0x84, 0x40, 0xA6, 0xC0, 0x0F, 0x98, 0x18,
0x03, 0x30, 0xFB, 0xB4, 0x71, 0x94, 0xF3, 0x3B, 0xAD, 0x2E, 0x34, 0x38, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0,
0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B,
0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7,
0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59,
0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF,
0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0, 0x67, 0xE7, 0xFC, 0xFF, 0x3D, 0x7B, 0xBF, 0x59, 0x3F, 0xF0
};

const unsigned char code file_6FE9_0700_32B[32] = {
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x6E, 0xBE, 0x1F, 0x7D, 0x26, 0xA3,
0xA9, 0xDE, 0x7B, 0x6D, 0xF6, 0x33, 0x3E, 0xA6, 0xEC, 0x06, 0xC2, 0x4F, 0x4E, 0x0C, 0x59, 0xA1
};

const unsigned char code file_6FE9_0BF8[1] = {
0xCC
};

// ==========================================
// Virtual au IC Card File System Table
// ==========================================
const SIM_FILE code au_files[] = {
    // MF (0x00)
    {0x00, 0x2FE2, 0x000A, 0x0F, 0x00, T_DATA, file_2FE2},
    {0x00, 0x2F05, 0x000A, 0x01, 0x00, T_DATA, file_2F05},
    // DF_TELECOM 7F10 (0x10)
    {0x10, 0x6F3A, 0x079E, 0x11, 0x27, T_FF,   0},
    {0x10, 0x6F3C, 0x0DC0, 0x11, 0xB0, T_FF,   0},
    {0x10, 0x6F40, 0x0027, 0x11, 0x27, T_FF,   0},
    {0x10, 0x6F42, 0x0035, 0x11, 0x35, T_FF,   0},
    {0x10, 0x6F43, 0x0002, 0x11, 0x00, T_FF,   0},
    {0x10, 0x6F44, 0x0186, 0x11, 0x27, T_FF,   0},
    {0x10, 0x6F47, 0x0258, 0x11, 0x1E, T_FF,   0},
    {0x10, 0x6F49, 0x00C3, 0x14, 0x27, T_FF,   0},
    {0x10, 0x6F4A, 0x0297, 0x11, 0x0D, T_FF,   0},
    {0x10, 0x6F4C, 0x0041, 0x14, 0x0D, T_FF,   0},
    // DF_CDMA 7F25 (0x25)
    {0x25, 0x6F21, 0x0014, 0x11, 0x02, T_00,   0},
    {0x25, 0x6F22, 0x000A, 0x14, 0x00, T_DATA, file_6F22},
    {0x25, 0x6F24, 0x0010, 0x11, 0x00, T_00,   0},
    {0x25, 0x6F25, 0x0002, 0x11, 0x00, T_00,   0},
    {0x25, 0x6F28, 0x0064, 0x11, 0x05, T_6F28, 0},     
    {0x25, 0x6F29, 0x0038, 0x11, 0x08, T_00,   0},
    {0x25, 0x6F2A, 0x0007, 0x11, 0x00, T_DATA, file_6F2A},
    {0x25, 0x6F2B, 0x0008, 0x11, 0x00, T_DATA, file_6F2B},
    {0x25, 0x6F2C, 0x0001, 0x14, 0x00, T_DATA, val_07},
    {0x25, 0x6F2D, 0x0001, 0x11, 0x00, T_DATA, val_07},
    {0x25, 0x6F31, 0x0008, 0x0F, 0x00, T_DATA, file_6F31_7F25},
    {0x25, 0x6F32, 0x000A, 0x14, 0x00, T_DATA, file_6F32},
    {0x25, 0x6F34, 0x0001, 0x14, 0x00, T_DATA, val_11},
    {0x25, 0x6F35, 0x0001, 0x14, 0x00, T_DATA, val_00},
    {0x25, 0x6F36, 0x0011, 0x14, 0x00, T_DATA, file_6F36},
    {0x25, 0x6F39, 0x0001, 0x04, 0x00, T_DATA, val_02},
    {0x25, 0x6F3A, 0x0002, 0x01, 0x00, T_DATA, file_6F3A},
    {0x25, 0x6F42, 0x0001, 0x14, 0x00, T_DATA, val_01},
    {0x25, 0x6F43, 0x0003, 0x04, 0x00, T_00,   0},
    {0x25, 0x6F44, 0x000B, 0x14, 0x0B, T_DATA, file_6F44},
    {0x25, 0x6F46, 0x0001, 0x1F, 0x00, T_DATA, val_00},
    {0x25, 0x6F55, 0x0003, 0x11, 0x00, T_DATA, file_6F55},
    {0x25, 0x6F56, 0x0003, 0x14, 0x00, T_DATA, file_6F56},
    {0x25, 0x6F57, 0x0043, 0x14, 0x00, T_DATA, file_6F57},
    {0x25, 0x6FE4, 0x0014, 0x14, 0x00, T_DATA, file_6FE4},
    {0x25, 0x6FE5, 0x0005, 0x14, 0x00, T_DATA, file_6FE5},
    {0x25, 0x6FE6, 0x0004, 0x14, 0x00, T_DATA, file_6FE6},
    {0x25, 0x6FE7, 0x0002, 0x14, 0x00, T_00,   0},
    {0x25, 0x6FE9, 0x0C00, 0x11, 0x00, T_FF,   0}, 
    {0x25, 0x6FED, 0x0005, 0x14, 0x00, T_DATA, file_6FED},
    {0x25, 0x6FEE, 0x0001, 0x14, 0x00, T_00,   0},
    {0x25, 0x6FEF, 0x0016, 0x04, 0x00, T_DATA, file_6FEF}       // EF 6FEF: Transparent EF with extended response
};
#define NUM_AU_FILES (sizeof(au_files)/sizeof(SIM_FILE))

// ==========================================
// Delay Timing Engine
// ==========================================
void Delay_1us(void) { unsigned char i = 4; while(i--); }

void Delay_Ticks(unsigned int ticks) 
{
    unsigned int reload;
    if (ticks > 45) reload = 65536 - (ticks - 45); else reload = 65536 - 1;
    TR0 = 0; TF0 = 0; TMOD = (TMOD & 0xF0) | 0x01; CKCON |= 0x08;               
    TH0 = reload >> 8; TL0 = reload & 0xFF;
    TR0 = 1; while (!TF0); TR0 = 0;
}

// ==========================================
// Handset (ME) Interface Tx/Rx
// ==========================================
unsigned char Receive_Burst_Phone(void) 
{
    unsigned char len = 0; unsigned int timeout = 0; unsigned char i, data_byte;
    while (IO_Phone == 1) {
        Delay_Ticks(245); timeout++; RST_GSM = RST_Phone;
        if (timeout > 50000) return 0; 
    }
    while(1) {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS); 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; 
        data_byte = 0;
        for (i = 0; i < 8; i++) { if (IO_Phone) data_byte |= (1 << i); while(!TF2H); TF2H = 0; }
        if (len < 110) buffer[len++] = data_byte; 
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0;

        timeout = 0;
        while (IO_Phone == 1) {
            Delay_Ticks(245); timeout++; RST_GSM = RST_Phone;
            if (timeout > 2000) return len; 
        }
    }
}

void Send_Burst_Phone(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0; IO_Phone = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; parity++; } 
            else { IO_Phone = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_Phone = 0; } else { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

void Send_Code_Bytes(unsigned char code *data_ptr, unsigned int len, unsigned char fill_type) 
{
    unsigned int k; // Must use 16-bit int to count up to 256 bytes
    unsigned char i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        if (fill_type == T_FF) data_byte = 0xFF;
        else if (fill_type == T_00) data_byte = 0x00;
        else data_byte = data_ptr[k];
        
        parity = 0; IO_Phone = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; parity++; } 
            else { IO_Phone = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_Phone = 0; } else { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

// ==========================================
// Physical GSM SIM Card Interface Tx/Rx & Pass-Through
// ==========================================
unsigned char Receive_Burst_GSM(void) 
{
    unsigned char len = 0; unsigned int timeout = 0; unsigned char i, data_byte;
    while (IO_GSM == 1) {
        Delay_Ticks(245); timeout++; RST_GSM = RST_Phone; 
        if (timeout > 50000) return 0; 
    }
    while(1) {
        Delay_Ticks(ETU_TICKS + HALF_ETU_TICKS);
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; 
        data_byte = 0;
        for (i = 0; i < 8; i++) { if (IO_GSM) data_byte |= (1 << i); while(!TF2H); TF2H = 0; }
        if (len < 110) buffer[len++] = data_byte;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0;

        timeout = 0;
        while (IO_GSM == 1) {
            Delay_Ticks(245); timeout++; RST_GSM = RST_Phone; 
            if (timeout > 2000) return len; 
        }
    }
}

void Send_Burst_GSM(unsigned char len) 
{
    unsigned char k, i, parity, data_byte;
    if (len == 0) return;
    for(k = 0; k < len; k++) {
        data_byte = buffer[k]; parity = 0; IO_GSM = 0; 
        TMR2L = (65536 - ETU_TICKS) & 0xFF; TMR2H = (65536 - ETU_TICKS) >> 8; TF2H = 0; TR2 = 1; while(!TF2H); TF2H = 0; 
        for (i = 0; i < 8; i++) {
            if (data_byte & (1 << i)) { P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20; parity++; } 
            else { IO_GSM = 0; }
            while(!TF2H); TF2H = 0; 
        }
        if (parity % 2 == 0) { IO_GSM = 0; } else { P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20; }
        while(!TF2H); TF2H = 0; 
        P0MDOUT |= 0x20; IO_GSM = 1; Delay_1us(); P0MDOUT &= ~0x20;
        while(!TF2H); TF2H = 0; while(!TF2H); TF2H = 0; TR2 = 0; 
    }
}

void Proxy_Response_GSM_to_phone(void) 
{
    unsigned int timeout = 0; bit last_state = 1;
    while(IO_GSM == 1) {
        RST_GSM = RST_Phone; if (RST_Phone == 0) return; if (IO_Phone == 0) return;  
    }
    while(1) {
        if (IO_GSM == 0) { IO_Phone = 0; last_state = 0; timeout = 0; } 
        else {
            if (last_state == 0) { P0MDOUT |= 0x01; IO_Phone = 1; Delay_1us(); P0MDOUT &= ~0x01; last_state = 1; }
            if (IO_Phone == 0) return; 
            Delay_1us(); timeout++;
            if (timeout > 15000) return; 
        }
    }
}

// ==========================================
// Virtual File Lookup (Matched by DF + FID)
// ==========================================
unsigned char Find_File(unsigned char df, unsigned int fid) {
    unsigned char i;
    for (i = 0; i < NUM_AU_FILES; i++) {
        if (au_files[i].df == df && au_files[i].fid == fid) return i;
    }
    return 0xFF; 
}

// ==========================================
// Initialization & Clock Frequency Measurement
// ==========================================
void Measure_Clock_And_Init(void) 
{
    unsigned int timer1_val; unsigned long calc_temp;
    PCA0MD &= ~0x40; OSCICN = 0x07;   
    P0MDOUT = 0x60;  
    XBR0 = 0x03; XBR2 = 0x42; P0 = 0xFF;       
    
    TMOD = 0x15; CKCON |= 0x10;   
    TMR2CN = 0x00; CKCON |= 0x60; 

    TH0 = 0; TL0 = 0; TR0 = 1; while (TL0 == 0); TR0 = 0;
    TH0 = 0; TL0 = 0; TH1 = 0; TL1 = 0;
    TR1 = 1; TR0 = 1; while (TH0 == 0); TR1 = 0; TR0 = 0; 
    
    timer1_val = (TH1 << 8) | TL1;
    calc_temp = (unsigned long)timer1_val * 93;
    ETU_TICKS = (unsigned int)(calc_temp / 64);
    HALF_ETU_TICKS = ETU_TICKS / 2;

    TMR2RLL = (65536 - ETU_TICKS) & 0xFF;
    TMR2RLH = (65536 - ETU_TICKS) >> 8;
    XBR0 = 0x00; XBR2 = 0x40;
}

// ==========================================
// Main Program
// ==========================================
void main(void) 
{
    unsigned char len;
    bit is_atr_done = 0;
    unsigned char current_card = 0; 
    unsigned int current_fid = 0x3F00;
    unsigned char current_df = 0x00; // 0x00=MF, 0x10=DF_TELECOM(7F10), 0x20=DF_GSM(7F20), 0x25=DF_CDMA(7F25)
    
    Measure_Clock_And_Init();

    while (1) 
    {
        RST_GSM = RST_Phone;
        
        if (RST_Phone == 0) {
            while (RST_Phone == 0) { RST_GSM = 0; }
            is_atr_done = 0;
            current_card = 0; 
            current_fid = 0x3F00;
            current_df = 0x00;
        }

        if (!is_atr_done) 
        {
            const unsigned char code AU_ATR[] = {0x3B, 0x96, 0x11, 0x80, 0x1F, 0xC3, 0xD0, 0x00, 0x1C, 0x00, 0x0F, 0x00, 0x18};
            Delay_Ticks(50000); Delay_Ticks(50000); 
            Send_Code_Bytes(AU_ATR, 13, T_DATA);
            is_atr_done = 1;
        }
        else 
        {
            if (IO_Phone == 0) 
            {
                unsigned char ins, p1, p2, le, cla;
                len = Receive_Burst_Phone();  
                if (len == 1 && buffer[0] == 0xFF) continue;
                if (len < 5) continue; 
                
                {
                    unsigned char offset = (buffer[0] == 0xFF) ? 1 : 0;
					unsigned char cla = buffer[offset]; // Extract CLA byte
                    ins = buffer[offset + 1]; 
                    p1 = buffer[offset + 2]; 
                    p2 = buffer[offset + 3]; 
                    le = buffer[offset + 4];
                }
				
                // ==========================================
                // Intercept MANAGE CHANNEL APDU: 00 70 00 00 01
                // ==========================================
                if (cla == 0x00 && ins == 0x70) 
                {
                    buffer[0] = ins; 
                    Send_Burst_Phone(1); // 1. Send ACK (0x70) to signal readiness for response data

                    // ------------------------------------------
                    // [Mode 1: Success - Assign Logical Channel 1] (Commented out)
                    // ------------------------------------------
                    // buffer[0] = 0x01;  // Return assigned logical channel number (0x01)
                    // Send_Burst_Phone(1);
                    // buffer[0] = 0x90; buffer[1] = 0x00; 
                    // Send_Burst_Phone(2); // Return SW1/SW2 = 90 00 (Success)

                    // ------------------------------------------
                    // [Mode 2: Failure - Reject Channel Allocation] (Active; uncomment Mode 1 and comment out Mode 2 if needed)
                    // ------------------------------------------
                    // 68 81: Logical channel not supported
                    // 6A 81: Function not supported
                    
                    buffer[0] = 0x68; buffer[1] = 0x81; 
                    Send_Burst_Phone(2); // Send error status words directly with no data payload
                    
                    continue; // Command handled; continue to next APDU
                }
                
                // 1. Intercept SELECT FILE (INS 0xA4)
                if (ins == 0xA4 && le == 0x02) 
                {
                    unsigned char cla = buffer[0];
                    unsigned char fid_h, fid_l;
                    
                    buffer[0] = 0xA4; Send_Burst_Phone(1); 
                    len = Receive_Burst_Phone(); 
                    
                    if (len >= 2) 
                    {
                        unsigned char offset = (buffer[0] == 0xFF) ? 1 : 0;
                        fid_h = buffer[offset]; fid_l = buffer[offset + 1];
                        current_fid = (fid_h << 8) | fid_l;
                        
                        // Dynamic MF/DF directory state machine tracking
                        if (current_fid == 0x3F00) current_df = 0x00;
                        else if (current_fid == 0x7F10) current_df = 0x10;
                        else if (current_fid == 0x7F20) current_df = 0x20;
                        else if (current_fid == 0x7F25) current_df = 0x25;

                        // ==========================================
                        // Route commands based on "current_df":
                        // Within DF_GSM (0x7F20), pass all commands transparently to physical GSM SIM Card
                        // ==========================================
                        if (current_df == 0x20) {
                            current_card = 1; // Lock routing path to the physical GSM SIM Card
                            buffer[0] = cla; buffer[1] = 0xA4; buffer[2] = p1; buffer[3] = p2; buffer[4] = 0x02;
                            Send_Burst_GSM(5);
                            len = Receive_Burst_GSM(); 
                            
                            if (len == 1) {
                                buffer[0] = fid_h; buffer[1] = fid_l; Send_Burst_GSM(2);
                                Proxy_Response_GSM_to_phone();
                            } else if (len > 0) {
                                Send_Burst_Phone(len);
                            }
                        } else {
                            current_card = 0; // Outside DF_GSM, handle all files via the virtual au IC Card
                            if (current_fid == 0x3F00 || current_fid == 0x7F25 || current_fid == 0x7F10) {
                                buffer[0] = 0x9F; buffer[1] = 0x20; Send_Burst_Phone(2); 
                            } else {
                                unsigned char idx = Find_File(current_df, current_fid);
                                if (idx != 0xFF) {
                                    // Strictly set EF response data length to 0x0F (15 bytes)
                                    buffer[0] = 0x9F; buffer[1] = 0x0F; Send_Burst_Phone(2); 
                                } else {
                                    buffer[0] = 0x94; buffer[1] = 0x04; Send_Burst_Phone(2); 
                                }
                            }
                        }
					}
                } 
                // 2. Virtual au IC Card Command Handler
                else if (current_card == 0) 
                {
                    if (ins == 0xC0) 
                    {
                        unsigned char i, idx, rlen; 
                        buffer[0] = ins; Send_Burst_Phone(1); // Send procedure byte ACK

                        for (i = 0; i < le; i++) buffer[i] = 0x00; 
                        
                        if (current_fid == 0x3F00 || current_fid == 0x7F25 || current_fid == 0x7F10 || current_fid == 0x7F20) {
                            buffer[4] = current_fid >> 8; 
                            buffer[5] = current_fid & 0xFF;
                            buffer[6] = (current_fid == 0x3F00) ? 0x01 : 0x02;
                            buffer[12]= 0x13; buffer[13]= 0x93;
                            
                            // DF/MF-specific data length (byte 15)
                            if (current_fid == 0x3F00) buffer[15] = 0x03;
                            else if (current_fid == 0x7F20) buffer[15] = 0x1A;
                            else if (current_fid == 0x7F10) buffer[15] = 0x0A;
                            else buffer[15] = 0x35;

                            buffer[16]= 0x04;
                            buffer[18]= 0x83; buffer[19]= 0x8A; buffer[20]= 0x83; buffer[21]= 0x8A;
                            if (le > 23) buffer[23] = 0x03;
                            
                            for (i = 0; i < le; i++) { buffer[0] = buffer[i]; Send_Burst_Phone(1); }
                        } else {
                            idx = Find_File(current_df, current_fid);
                            if (idx != 0xFF) {
                                rlen = au_files[idx].record_len;
                                
                                buffer[2] = au_files[idx].size >> 8; 
                                buffer[3] = au_files[idx].size & 0xFF;
                                buffer[4] = current_fid >> 8; 
                                buffer[5] = current_fid & 0xFF;
                                buffer[6] = 0x04; 
                                
                                buffer[8] = au_files[idx].desc; 
                                
                                buffer[10]= 0x44; buffer[11]= 0x01; buffer[12]= 0x02;
                                
                                if (rlen > 0) {
                                    buffer[13] = 0x01; 
                                    buffer[14] = rlen;
                                }

                                // ==========================================
                                // Override EF 6F21 under DF 7F25 as a linear fixed file
                                // ==========================================
                                if (current_df == 0x25 && current_fid == 0x6F21) {
                                    buffer[7]  = 0x40; // File status
                                    buffer[8]  = 0x11; // File descriptor
                                    buffer[9]  = 0x10; // Specific length
                                    buffer[13] = 0x03; // Must be 0x03 (Linear Fixed), not 0x01
                                }
                                // ==========================================
                                
                                for (i = 0; i < le; i++) { buffer[0] = buffer[i]; Send_Burst_Phone(1); }
                            }
                        }
                        buffer[0] = 0x90; buffer[1] = 0x00; Send_Burst_Phone(2);
                    }
                    else if (ins == 0xB0 || ins == 0xB2) 
                    {
                        unsigned char idx, type; 
                        unsigned int offset, read_len; 

                        buffer[0] = ins; Send_Burst_Phone(1); // Send procedure byte ACK

                        // Le = 0x00 indicates a request to read 256 bytes
                        read_len = (le == 0) ? 256 : le;

                        idx = Find_File(current_df, current_fid);
                        if (idx != 0xFF) {
                            type = au_files[idx].type;
                            if (type == T_6F28) {
                                if (p1 == 1) Send_Code_Bytes(rec_6F28_1, read_len, T_DATA); 
                                else         Send_Code_Bytes(0, read_len, T_00); 
                            } else if (type == T_DATA) {
                                // Support offsets > 255 (P1 = high byte, P2 = low byte)
                                offset = (ins == 0xB0) ? ((p1 << 8) | p2) : 0;
                                Send_Code_Bytes(au_files[idx].data_ptr + offset, read_len, T_DATA);
                            } else {
                                // ==========================================
                                // Handle segmented READ BINARY requests for oversized EF 6FE9
                                // ==========================================
                                if (current_fid == 0x6FE9 && ins == 0xB0) {
                                    offset = (p1 << 8) | p2;
                                    if (offset == 0x0000) {
                                        buffer[0] = 0x01; Send_Burst_Phone(1);
                                        Send_Code_Bytes(0, read_len - 1, T_FF);
                                    } else if (offset == 0x0100) {
                                        Send_Code_Bytes(file_6FE9_0100, read_len, T_DATA);
                                    } else if (offset == 0x0200) {
                                        Send_Code_Bytes(file_6FE9_0200, read_len, T_DATA);
                                    } else if (offset == 0x0300) {
                                        Send_Code_Bytes(file_6FE9_0300, read_len, T_DATA);
                                    } else if (offset == 0x0400) {
                                        Send_Code_Bytes(file_6FE9_0400, read_len, T_DATA);
                                    } else if (offset == 0x0500) {
                                        Send_Code_Bytes(file_6FE9_0500, read_len, T_DATA);
                                    } else if (offset == 0x0700) {
                                        Send_Code_Bytes(file_6FE9_0700_32B, 32, T_DATA);
                                        Send_Code_Bytes(0, read_len - 32, T_FF);
									} else if (offset == 0x0B00) {
                                        // Send only 1 real byte at offset 0x0BF8; pad remaining bytes with 0xFF
                                        Send_Code_Bytes(0, 248, T_FF);              // Send 248 bytes of 0xFF for 0x0B00 - 0x0BF7
                                        Send_Code_Bytes(file_6FE9_0BF8, 1, T_DATA); // Send 1 byte of actual data at 0x0BF8
                                        Send_Code_Bytes(0, read_len - 249, T_FF);   // Send remaining 7 bytes of 0xFF to complete 256 bytes
                                    } else {
                                        // Return 0xFF for 0x0600 (1536), 0x0800, 0x0900, and all subsequent offsets
                                        Send_Code_Bytes(0, read_len, T_FF);
                                    }
                                }
                                // Patch READ RECORD for 6F3C and 6F47: force first byte to 0x00, pad rest with 0xFF
                                else if ((current_fid == 0x6F3C || current_fid == 0x6F47) && ins == 0xB2) {
                                    buffer[0] = 0x00; Send_Burst_Phone(1);
                                    Send_Code_Bytes(0, read_len - 1, T_FF);
                                }
                                else {
                                    Send_Code_Bytes(0, read_len, type); 
                                }
                            }
                            buffer[0] = 0x90; buffer[1] = 0x00; Send_Burst_Phone(2);
                        } else {
                            buffer[0] = 0x94; buffer[1] = 0x04; Send_Burst_Phone(2);
                        }
                    }
					// ==========================================
                    // Handle INS 0x10 (TERMINAL PROFILE) and 0x20 (VERIFY CHV/PIN)
                    // Treat incoming ME-to-card data commands as dummy/fake writes
                    // ==========================================
                    else if (ins == 0xD6 || ins == 0xDC || ins == 0x10 || ins == 0x20 || ins == 0xDE) 
                    {
                        buffer[0] = ins; Send_Burst_Phone(1);    // 1. Send ACK (INS) to signal readiness for payload
                        Receive_Burst_Phone();                   // 2. Receive and discard payload sent by ME
                        
                        if (ins == 0xDE) 
                        {
                            // For au proprietary command, do not return 90 00 directly;
                            // return SW1/SW2 = 9F 01 to trigger GET RESPONSE from ME
                            buffer[0] = 0x9F; buffer[1] = 0x01; Send_Burst_Phone(2);
                            
                            // Wait for and intercept the subsequent GET RESPONSE (A0 C0 00 00 01)
                            len = Receive_Burst_Phone();
                            if (len == 1 && buffer[0] == 0xFF) {
                                len = Receive_Burst_Phone();     // Consume leading 0xFF idle byte if present
                            }
                            
                            if (len >= 5) {
                                unsigned char offset = (buffer[0] == 0xFF) ? 1 : 0;
                                if (buffer[offset + 1] == 0xC0) {
                                    buffer[0] = 0xC0; Send_Burst_Phone(1);   // Send ACK (0xC0)
                                    buffer[0] = 0x11; Send_Burst_Phone(1);   // Return authentication passed / ready flag (0x11)
                                    buffer[0] = 0x90; buffer[1] = 0x00; Send_Burst_Phone(2); // Return final status SW1/SW2 = 90 00
                                }
                            }
                        } 
                        else 
                        {
                            // 3. Return 90 00 (Success) directly for other standard fake-write commands
                            buffer[0] = 0x90; buffer[1] = 0x00; Send_Burst_Phone(2); 
                        }
                    }
                    else if (ins == 0xF2) 
                    {
                        unsigned char i; 
                        unsigned int status_fid; // Temporary storage for active MF/DF FID

                        buffer[0] = ins; Send_Burst_Phone(1); // Send procedure byte ACK

                        // Derive directory FID from the tracked current_df state
                        if (current_df == 0x00) status_fid = 0x3F00;
                        else if (current_df == 0x10) status_fid = 0x7F10;
                        else if (current_df == 0x20) status_fid = 0x7F20;
                        else if (current_df == 0x25) status_fid = 0x7F25;
                        else status_fid = 0x3F00; // Fallback default (MF)

                        for (i = 0; i < le; i++) buffer[i] = 0x00;
                        
                        // Must return status_fid (active MF/DF), never current_fid (selected EF)
                        buffer[4] = status_fid >> 8; 
                        buffer[5] = status_fid & 0xFF;
                        buffer[6] = (status_fid == 0x3F00) ? 0x01 : 0x02; // File type: 0x01 for MF (3F00), 0x02 for DF
                        buffer[12]= 0x13; buffer[13]= 0x93;
                        
                        // Directory-specific data length (byte 15)
                        if (status_fid == 0x3F00) buffer[15] = 0x03;
                        else if (status_fid == 0x7F20) buffer[15] = 0x1A;
                        else if (status_fid == 0x7F10) buffer[15] = 0x0A;
                        else buffer[15] = 0x35; // DF_CDMA (7F25) specific data length
                        
                        buffer[16]= 0x04;
                        buffer[18]= 0x83; buffer[19]= 0x8A; buffer[20]= 0x83; buffer[21]= 0x8A;
                        
                        for (i = 0; i < le; i++) { buffer[0] = buffer[i]; Send_Burst_Phone(1); }
                        buffer[0] = 0x90; buffer[1] = 0x00; Send_Burst_Phone(2);
                    }
                }
                // 3. Physical GSM SIM Card Proxy Handler
                else 
                {
                    buffer[0] = 0xA0; buffer[1] = ins; buffer[2] = p1; buffer[3] = p2; buffer[4] = le;
                    Send_Burst_GSM(5); // Forward 5-byte APDU header to physical GSM SIM Card
                    
                    // Intercept data-in commands (requests carrying incoming data payload from ME):
                    // D6: UPDATE BINARY, DC: UPDATE RECORD, 20: VERIFY CHV, 24/26/28: CHANGE/DISABLE/ENABLE CHV,
                    // 2C: UNBLOCK CHV, 32: INCREASE, 88: RUN GSM ALGORITHM, A2: SEEK
                    if (ins == 0xD6 || ins == 0xDC || ins == 0x20 || ins == 0x24 || 
                        ins == 0x26 || ins == 0x28 || ins == 0x2C || ins == 0x32 || 
                        ins == 0x88 || ins == 0xA2) 
                    {
                        // 1. Wait for procedure byte from physical GSM SIM Card (e.g., INS ACK or 0x60 NULL)
                        len = Receive_Burst_GSM(); 
                        if (len > 0) {
                            // 2. Forward procedure byte to ME to signal readiness for payload
                            Send_Burst_Phone(len); 
                            
                            // If a 1-byte ACK (or 0x60 NULL procedure byte) is received
                            if (len == 1 || (len == 2 && buffer[0] == 0x60)) { 
                                // 3. Receive payload data from ME (e.g., TMSI, RAND)
                                len = Receive_Burst_Phone(); 
                                if (len > 0) {
                                    // 4. Forward complete payload to physical GSM SIM Card
                                    Send_Burst_GSM(len); 
                                }
                                // 5. Wait for SW1/SW2 from physical GSM SIM Card and proxy back to ME
                                Proxy_Response_GSM_to_phone();
                            }
                        }
                    }
                    else 
                    {
                        // For Case 2 / read commands such as READ BINARY (B0), GET RESPONSE (C0), STATUS (F2)
                        // Use direct bit-level pass-through proxy
                        Proxy_Response_GSM_to_phone();
                    }
                }
            }
        }
    }
}
