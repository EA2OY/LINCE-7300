/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (c) 2026 Kris SP2KMO - OpenX6100: de jtty_proto.h, jtty_source.h y jtty_pack.h. EA2OY, 2026: juntos. */
#ifndef JT_TRAMA_H
#define JT_TRAMA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- Waveform ------------------------------------------------------------
 *
 * 4-GFSK, BT 2.0, modulation index 1: the tone spacing equals the symbol
 * rate, 8000 / 256 = 31.25 Hz. A frame is 13 sync symbols and 46 coded
 * symbols, 1.888 s. Frames of one message follow each other without a
 * gap. */
#define JTTY_RATE           8000            /* 12000 en WSJT-X */
#define JTTY_NSPS           256             /* 384 */
#define JTTY_BAUD           (1.0f * JTTY_RATE / JTTY_NSPS)
#define JTTY_TONES          4
#define JTTY_NSYNC          13
#define JTTY_NDATA          46
#define JTTY_NSYM           (JTTY_NSYNC + JTTY_NDATA)
#define JTTY_FRAME_SAMPLES  (JTTY_NSYM * JTTY_NSPS)
#define JTTY_BW_HZ          (JTTY_TONES * JTTY_BAUD)

/* ---- Bits ----------------------------------------------------------------
 *
 * 34 source bits per frame, numbered 1..34 from the left: 1-32 grammar,
 * 33 reserved (zero), 34 end of message. A CRC-12 makes 46 information
 * bits; a rate-1/2 tail-biting code with K = 10 turns each of them into
 * two coded bits, i.e. one 4-FSK symbol. */
#define JTTY_PAYLOAD_BITS   34
#define JTTY_CRC_BITS       12
#define JTTY_INFO_BITS      (JTTY_PAYLOAD_BITS + JTTY_CRC_BITS)

#define JTTY_NU             9
#define JTTY_NSTATES        (1 << JTTY_NU)
#define JTTY_G0             0x277   /* octal 1167 */
#define JTTY_G1             0x365   /* octal 1545 */
#define JTTY_CRC_POLY       0x80F

/* Payload as an integer: bit 1 is the most significant of 34. */
typedef uint64_t jtty_payload_t;

#define JTTY_EOM_BIT        ((jtty_payload_t)1)          /* bit 34 */
#define JTTY_RESERVED_BIT   ((jtty_payload_t)2)          /* bit 33 */
#define JTTY_GRAMMAR(p)     ((uint32_t)((p) >> 2))       /* bits 1-32 */

extern const uint8_t jtty_sync[JTTY_NSYNC];

/* CRC-12 of the 34 payload bits. */
uint16_t jtty_crc12(jtty_payload_t payload);

/* 46 information bits (payload then CRC, most significant first) from a
 * payload, and back: false when the CRC does not match. */
void jtty_info_bits(jtty_payload_t payload, uint8_t info[JTTY_INFO_BITS]);
bool jtty_info_payload(const uint8_t info[JTTY_INFO_BITS], jtty_payload_t *payload);

/* Tone (0-3) emitted on the transition into `state` (the last 9 input
 * bits, newest in bit 0) when `dropped` was the bit that left the
 * register. Gray mapping of the coded bit pair: 00 01 11 10 -> 0 1 2 3. */
uint8_t jtty_branch_tone(unsigned state, unsigned dropped);

/* Channel tones of one frame: sync, then the 46 coded symbols. */
void jtty_frame_tones(jtty_payload_t payload, uint8_t tones[JTTY_NSYM]);

typedef enum {
    JTTY_ATOM_CALL,         /* i2 = 0, 1: call action */
    JTTY_ATOM_STRUCT,       /* i2 = 2: STRUCT30 */
    JTTY_ATOM_TEXT5,        /* i2 = 3: five characters */
} jtty_atom_kind_t;

typedef struct {
    jtty_atom_kind_t kind;
    bool             eom;           /* last atom of the message */
    char             text[32];      /* canonical rendering, no trailing space */
    char             call[12];      /* JTTY_ATOM_CALL: the call itself */
} jtty_atom_t;

/*
 * Checks a payload against the complete version-1 grammar (reserved bit,
 * all-zero sentinel, unassigned types, ranges, zero fields, call round
 * trip) and renders it. Returns false for anything invalid: such an atom
 * must not be shown or used at all.
 */
bool jtty_source_decode(jtty_payload_t payload, jtty_atom_t *atom);

/*
 * Appends an atom to a message being received, as the protocol renders
 * it: a call or STRUCT30 atom plus one implicit space, TEXT5 characters
 * verbatim. At EOM trailing spaces are dropped. The message is kept to
 * 80 characters. `msg` must hold JTTY_MSG_MAX + 1 bytes.
 */
#define JTTY_MSG_MAX 80
void jtty_source_append(char *msg, const jtty_atom_t *atom);

/* 77-bit standard callsign codec (28 bits), standard calls only. */
bool jtty_call28_unpack(uint32_t n28, char *call, size_t size);
bool jtty_call28_pack(const char *call, uint32_t *n28);

/* A standard call as WSJT-X's standard_call() and chkcall() take it: no
 * '/', not starting with Q, a letter in one of the first two places, a
 * digit in the second or third, then one to three letters, and the same
 * back through call28. "599" or "001" are not calls. */
bool jtty_call_standard(const char *call);

#define JTTY_MAX_FRAMES 16

/*
 * The literal source interface: uppercase, unsupported characters become
 * '#', leading, trailing and repeated spaces go, at most 80 characters.
 */
void jtty_pack_normalize(const char *in, char *out, size_t size);

/*
 * Packs ordinary text (Unknown exchange profile) into payloads, the last
 * one with EOM: calls and call actions, CONTROL phrases, generic numbers
 * and locations, grids and Field Day class/section where they fit at
 * token boundaries, TEXT5 for the rest, with the fewest frames. `norm`
 * (may be NULL) receives the normalized text the receiver will show.
 * Returns the number of frames, 0 for empty text.
 */
int jtty_pack_text(const char *text, jtty_payload_t out[JTTY_MAX_FRAMES],
                   char *norm, size_t norm_size);
#endif
