#pragma once
#ifndef __CRC_H__
#define __CRC_H__

/* ---------- headers */

/* ---------- constants */

/* ---------- definitions */

/* ---------- prototypes */

extern unsigned long crc_new(void);
extern unsigned long crc_checksum_buffer(unsigned long crc, void const * buffer, long size);

/* ---------- globals */

/* ---------- public code */

#endif // __CRC_H__
