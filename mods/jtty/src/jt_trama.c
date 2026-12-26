/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (c) 2026 Kris SP2KMO - OpenX6100 (github.com/OpenX6100), x6100_gui, src/jtty: jtty_proto.c, jtty_source.c y jtty_pack.c.
 * EA2OY, 2026: juntos en un archivo, sin stdio ni ctype, y "599 001" tambien en una sola trama (SERIAL, que se lee igual).
 * El formato es el de WSJT-X (lib/jtty/jtty_source_encoding.txt), de Joe Taylor K1JT y colaboradores. */
#include "jt_trama.h"
#include <string.h>

static int isdigit_(int c) { return c >= '0' && c <= '9'; }
static int isupper_(int c) { return c >= 'A' && c <= 'Z'; }
static void copia(char *o, size_t size, const char *s) { strncpy(o, s, size - 1u); o[size - 1u] = 0; }
static char *pon(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *num(char *p, uint32_t v, uint32_t ancho)    /* %0*u */
{
    char b[12];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n < ancho) b[n++] = '0';
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}

/* 4-FSK synchronization sequence at the start of every frame. */
const uint8_t jtty_sync[JTTY_NSYNC] = {0, 2, 2, 3, 0, 0, 3, 2, 1, 3, 1, 2, 0};

static unsigned parity(unsigned v)
{
    v ^= v >> 8;
    v ^= v >> 4;
    v ^= v >> 2;
    v ^= v >> 1;
    return v & 1u;
}

uint16_t jtty_crc12(jtty_payload_t payload)
{
    unsigned crc = 0;

    for (int i = JTTY_PAYLOAD_BITS - 1; i >= 0; i--) {
        crc ^= (unsigned)((payload >> i) & 1u) << (JTTY_CRC_BITS - 1);
        if (crc & (1u << (JTTY_CRC_BITS - 1))) {
            crc = (crc << 1) ^ JTTY_CRC_POLY;
        } else {
            crc <<= 1;
        }
        crc &= (1u << JTTY_CRC_BITS) - 1;
    }
    return (uint16_t)crc;
}

void jtty_info_bits(jtty_payload_t payload, uint8_t info[JTTY_INFO_BITS])
{
    uint16_t crc = jtty_crc12(payload);

    for (int i = 0; i < JTTY_PAYLOAD_BITS; i++) {
        info[i] = (uint8_t)((payload >> (JTTY_PAYLOAD_BITS - 1 - i)) & 1u);
    }
    for (int i = 0; i < JTTY_CRC_BITS; i++) {
        info[JTTY_PAYLOAD_BITS + i] = (uint8_t)((crc >> (JTTY_CRC_BITS - 1 - i)) & 1u);
    }
}

bool jtty_info_payload(const uint8_t info[JTTY_INFO_BITS], jtty_payload_t *payload)
{
    jtty_payload_t p = 0;
    unsigned       crc = 0;

    for (int i = 0; i < JTTY_PAYLOAD_BITS; i++) {
        p = (p << 1) | (info[i] & 1u);
    }
    for (int i = 0; i < JTTY_CRC_BITS; i++) {
        crc = (crc << 1) | (info[JTTY_PAYLOAD_BITS + i] & 1u);
    }
    *payload = p;
    return crc == jtty_crc12(p);
}

uint8_t jtty_branch_tone(unsigned state, unsigned dropped)
{
    static const uint8_t gray[4] = {0, 1, 3, 2};
    unsigned reg = (state & (JTTY_NSTATES - 1)) | ((dropped & 1u) << JTTY_NU);
    unsigned b0 = parity(reg & JTTY_G0);
    unsigned b1 = parity(reg & JTTY_G1);

    return gray[(b0 << 1) | b1];
}

void jtty_frame_tones(jtty_payload_t payload, uint8_t tones[JTTY_NSYM])
{
    uint8_t  info[JTTY_INFO_BITS];
    unsigned state = 0;

    jtty_info_bits(payload, info);

    for (int i = 0; i < JTTY_NSYNC; i++) {
        tones[i] = jtty_sync[i];
    }

    /* Tail-biting: the register starts with the frame's own last NU
     * information bits, so it ends in the state it started in. */
    for (int i = JTTY_INFO_BITS - JTTY_NU; i < JTTY_INFO_BITS; i++) {
        state = ((state << 1) | info[i]) & (JTTY_NSTATES - 1);
    }
    for (int t = 0; t < JTTY_INFO_BITS; t++) {
        unsigned dropped = (state >> (JTTY_NU - 1)) & 1u;

        state = ((state << 1) | info[t]) & (JTTY_NSTATES - 1);
        tones[JTTY_NSYNC + t] = jtty_branch_tone(state, dropped);
    }
}

/* ---- 28-bit standard callsign -------------------------------------------
 *
 * The 77-bit message format's encoding: below NTOKENS are special tokens
 * (DE, QRZ, CQ ...), then MAX22 hashed calls, then standard calls of up
 * to six characters with the call area digit in the third position. */
#define NTOKENS     2063592u
#define MAX22       4194304u

static const char A1[] = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char A2[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char A3[] = "0123456789";
static const char A4[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ";

static int idx(const char *alphabet, char c)
{
    const char *p = (c != '\0') ? strchr(alphabet, c) : NULL;

    return (p != NULL) ? (int)(p - alphabet) : -1;
}

bool jtty_call28_pack(const char *call, uint32_t *n28)
{
    char   c6[7] = "      ";
    char   tmp[16];
    size_t len = strlen(call);
    int    i[6];

    if (len < 3 || len > 6 + 1) {           /* 3DA0xxx is 7 long */
        return false;
    }
    copia(tmp, sizeof(tmp), call);

    /* Swaps of the standard encoding: 3DA0 -> 3D0, 3X<letter> -> Q */
    if (strncmp(tmp, "3DA0", 4) == 0 && len > 4) {
        memmove(tmp + 2, tmp + 3, strlen(tmp + 3) + 1);
    } else if (strncmp(tmp, "3X", 2) == 0 && isupper_((unsigned char)tmp[2])) {
        memmove(tmp, tmp + 1, strlen(tmp + 1) + 1);
        tmp[0] = 'Q';
    }
    len = strlen(tmp);
    if (len > 6) {
        return false;
    }

    if (len >= 3 && isdigit_((unsigned char)tmp[2])) {
        memcpy(c6, tmp, len);
    } else if (len >= 2 && isdigit_((unsigned char)tmp[1]) && len <= 5) {
        memcpy(c6 + 1, tmp, len);
    } else {
        return false;
    }

    i[0] = idx(A1, c6[0]);
    i[1] = idx(A2, c6[1]);
    i[2] = idx(A3, c6[2]);
    i[3] = idx(A4, c6[3]);
    i[4] = idx(A4, c6[4]);
    i[5] = idx(A4, c6[5]);
    for (int k = 0; k < 6; k++) {
        if (i[k] < 0) {
            return false;
        }
    }
    *n28 = NTOKENS + MAX22 +
           (uint32_t)(((((i[0] * 36 + i[1]) * 10 + i[2]) * 27 + i[3]) * 27 + i[4]) * 27 + i[5]);
    return true;
}

bool jtty_call_standard(const char *call)
{
    size_t   n = strlen(call);
    size_t   d;
    size_t   letters = 0;
    uint32_t n28;
    char     back[16];

    if (n < 3 || n > 6 || call[0] == 'Q') {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        if (!isupper_((unsigned char)call[i]) && !isdigit_((unsigned char)call[i])) {
            return false;
        }
    }
    if (!isupper_((unsigned char)call[0]) && !isupper_((unsigned char)call[1])) {
        return false;
    }
    if (isdigit_((unsigned char)call[2])) {
        d = 2;
    } else if (isdigit_((unsigned char)call[1])) {
        d = 1;
    } else {
        return false;
    }
    for (size_t i = d + 1; i < n; i++) {
        if (!isupper_((unsigned char)call[i])) {
            return false;
        }
        letters++;
    }
    if (letters < 1 || letters > 3) {
        return false;
    }
    return jtty_call28_pack(call, &n28) && jtty_call28_unpack(n28, back, sizeof(back)) &&
           strcmp(back, call) == 0;
}

bool jtty_call28_unpack(uint32_t n28, char *call, size_t size)
{
    char     c6[7];
    char     out[12];
    uint32_t n;
    uint32_t check;
    char    *s;
    size_t   len;

    if (n28 < NTOKENS + MAX22) {
        return false;                       /* token or hashed call */
    }
    n = n28 - NTOKENS - MAX22;
    c6[5] = A4[n % 27]; n /= 27;
    c6[4] = A4[n % 27]; n /= 27;
    c6[3] = A4[n % 27]; n /= 27;
    c6[2] = A3[n % 10]; n /= 10;
    c6[1] = A2[n % 36]; n /= 36;
    if (n >= 37) {
        return false;
    }
    c6[0] = A1[n];
    c6[6] = '\0';

    s = c6;
    while (*s == ' ') {
        s++;
    }
    len = strlen(s);
    while (len > 0 && s[len - 1] == ' ') {
        s[--len] = '\0';
    }
    if (len < 3 || strchr(s, ' ') != NULL) {
        return false;
    }

    if (strncmp(s, "3D0", 3) == 0 && len > 3) {
        pon(pon(out, "3DA0"), s + 3);
    } else if (s[0] == 'Q' && isupper_((unsigned char)s[1])) {
        pon(pon(out, "3X"), s + 1);
    } else {
        pon(out, s);
    }

    /* Only spellings that come back to the same code are valid. */
    if (!jtty_call28_pack(out, &check) || check != n28) {
        return false;
    }
    copia(call, size, out);
    return true;
}

/* ---- Tables ---------------------------------------------------------- */

static const char TEXT5_ALPHABET[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ +-./?!\"#$%,&*()_'=[]{}<>|:;";

static const char *const CONTROL_PHRASES[] = {
    "AGN?", "CALL?", "AGN CALL", "NR?", "AGN NR", "EXCH?", "STATE?",
    "SECTION?", "ZONE?", "GRID?", "RPRT?", "QSL TU", "TU", "QRZ?",
    "QSO B4", "WAIT", "NIL?", "OK?",
};
#define N_CONTROL (sizeof(CONTROL_PHRASES) / sizeof(CONTROL_PHRASES[0]))

/* ARRL/RAC sections, 1-based on the wire (the 77-bit format's table). */
static const char *const SECTIONS[] = {
    "AB",  "AK",  "AL",  "AR",  "AZ",  "BC",  "CO",  "CT",  "DE",  "EB",
    "EMA", "ENY", "EPA", "EWA", "GA",  "GH",  "IA",  "ID",  "IL",  "IN",
    "KS",  "KY",  "LA",  "LAX", "NS",  "MB",  "MDC", "ME",  "MI",  "MN",
    "MO",  "MS",  "MT",  "NC",  "ND",  "NE",  "NFL", "NH",  "NL",  "NLI",
    "NM",  "NNJ", "NNY", "TER", "NTX", "NV",  "OH",  "OK",  "ONE", "ONN",
    "ONS", "OR",  "ORG", "PAC", "PR",  "QC",  "RI",  "SB",  "SC",  "SCV",
    "SD",  "SDG", "SF",  "SFL", "SJV", "SK",  "SNJ", "STX", "SV",  "TN",
    "UT",  "VA",  "VI",  "VT",  "WCF", "WI",  "WMA", "WNY", "WPA", "WTX",
    "WV",  "WWA", "WY",  "DX",  "PE",  "NB",
};
#define N_SECTIONS (sizeof(SECTIONS) / sizeof(SECTIONS[0]))

/* ---- STRUCT30 -------------------------------------------------------- */

/* Takes `n` bits off the top of a 27-bit body read from bit 1 on. */
typedef struct {
    uint32_t body;
    int      left;
} fields_t;

static uint32_t take(fields_t *f, int n)
{
    f->left -= n;
    return (f->body >> f->left) & ((1u << n) - 1u);
}

/* Base-36 token: exactly two characters (length 0) or three without a
 * leading zero (length 1). */
static bool token36(uint32_t length, uint32_t token, char *out)
{
    if (length == 0) {
        if (token >= 36u * 36u) {
            return false;
        }
        out[0] = A2[token / 36];
        out[1] = A2[token % 36];
        out[2] = '\0';
    } else {
        if (token < 36u * 36u || token >= 36u * 36u * 36u) {
            return false;
        }
        out[0] = A2[token / 1296];
        out[1] = A2[(token / 36) % 36];
        out[2] = A2[token % 36];
        out[3] = '\0';
    }
    return true;
}

static bool decode_struct(uint32_t body, unsigned family, char *out)
{
    fields_t f = {body, 27};
    char     tok[4];

    switch (family) {
        case 0: {                                   /* EXCH_NUM */
            uint32_t role = take(&f, 1);
            uint32_t kind = take(&f, 4);
            uint32_t v = take(&f, 17);
            const char *pre = role ? "599 " : "";

            if (take(&f, 5) != 0) {
                return false;
            }
            switch (kind) {
                case 0: num(pon(out, pre), v, 3); break;      /* SERIAL */
                case 1:                                                    /* CQ_ZONE */
                    if (v < 1 || v > 40) return false;
                    num(pon(out, pre), v, 2);
                    break;
                case 2:                                                    /* ITU_ZONE */
                    if (v < 1 || v > 90) return false;
                    num(pon(out, pre), v, 2);
                    break;
                case 3:                                                    /* AGE */
                case 4:                                                    /* POWER */
                case 7:                                                    /* GENERIC */
                    num(pon(out, pre), v, 1);
                    break;
                case 5: num(pon(out, pre), v, 2); break;      /* CHECK */
                case 6:                                                    /* LICENSE YEAR */
                    if (v > 9999) return false;
                    num(pon(out, pre), v, 4);
                    break;
                default:
                    return false;
            }
            return true;
        }

        case 1: {                                   /* EXCH_LOC */
            uint32_t role = take(&f, 1);
            uint32_t kind = take(&f, 4);
            uint32_t length = take(&f, 1);
            uint32_t token = take(&f, 16);

            if (take(&f, 5) != 0 || kind > 4 || !token36(length, token, tok)) {
                return false;
            }
            pon(pon(out, role ? "599 " : ""), tok);
            return true;
        }

        case 2: {                                   /* EXCH_PAIR */
            uint32_t schema = take(&f, 3);

            if (schema == 0) {                      /* ZONE_LOC3 */
                uint32_t zone = take(&f, 6);
                uint32_t length = take(&f, 1);
                uint32_t token = take(&f, 16);

                if (take(&f, 1) != 0 || zone < 1 || zone > 40 || !token36(length, token, tok)) {
                    return false;
                }
                pon(pon(num(pon(out, "599 "), zone, 2), " "), tok);
                return true;
            }
            if (schema == 1) {                      /* CLASS_SECTION */
                uint32_t count = take(&f, 6);
                uint32_t cls = take(&f, 3);
                uint32_t sec = take(&f, 7);

                if (take(&f, 7) != 0 || take(&f, 1) != 0 ||
                    count < 1 || count > 32 || cls > 5 || sec < 1 || sec > N_SECTIONS) {
                    return false;
                }
                { char *q = num(out, count, 1); *q++ = (char)('A' + cls); pon(pon(q, " "), SECTIONS[sec - 1]); }
                return true;
            }
            return false;
        }

        case 3: {                                   /* EXCH_NUM_TIME */
            uint32_t role = take(&f, 1);
            uint32_t serial = take(&f, 14);
            uint32_t minute = take(&f, 11);

            if (take(&f, 1) != 0 || minute > 1439) {
                return false;
            }
            num(num(pon(num(pon(out, role ? "599 " : ""), serial, 3), " "), minute / 60, 2), minute % 60, 2);
            return true;
        }

        case 4: {                                   /* MISC */
            uint32_t subtype = take(&f, 4);

            if (subtype == 0) {                     /* CONTROL */
                uint32_t phrase = take(&f, 7);

                if (take(&f, 16) != 0 || phrase >= N_CONTROL) {
                    return false;
                }
                pon(out, CONTROL_PHRASES[phrase]);
                return true;
            }
            if (subtype == 1) {                     /* GRID4 */
                uint32_t role = take(&f, 1);
                uint32_t code = take(&f, 15);

                if (take(&f, 7) != 0 || code > 32399) {
                    return false;
                }
                { char *q = pon(out, role ? "599 " : ""); *q++ = (char)('A' + (int)(code / 1800)); *q++ = (char)('A' + (int)((code / 100) % 18)); *q++ = (char)('0' + (int)((code / 10) % 10)); *q++ = (char)('0' + (int)(code % 10)); *q = 0; }
                return true;
            }
            return false;
        }

        default:                                    /* 101, 110, 111 */
            return false;
    }
}

/* ---- Atom ------------------------------------------------------------ */

bool jtty_source_decode(jtty_payload_t payload, jtty_atom_t *atom)
{
    uint32_t g = JTTY_GRAMMAR(payload);
    unsigned i2 = g & 3u;

    memset(atom, 0, sizeof(*atom));

    if (payload >> JTTY_PAYLOAD_BITS) {
        return false;
    }
    if ((payload & JTTY_RESERVED_BIT) != 0 || g == 0) {
        return false;
    }
    atom->eom = (payload & JTTY_EOM_BIT) != 0;

    if (i2 == 0 || i2 == 1) {
        unsigned n2 = (g >> 2) & 3u;
        uint32_t n28 = g >> 4;
        const char *a, *b;

        if (i2 == 1 && n2 >= 2) {
            return false;                           /* reserved actions */
        }
        if (!jtty_call28_unpack(n28, atom->call, sizeof(atom->call)) ||
            !jtty_call_standard(atom->call)) {
            return false;               /* WSJT-X discards these too */
        }
        if (i2 == 0) {
            static const char *const f0[4][2] = {{"CQ ", " CQ"}, {"", ""}, {"TU ", " CQ"}, {"", " TU"}};
            a = f0[n2][0]; b = f0[n2][1];
        } else {
            static const char *const f1[2][2] = {{"", " AGN?"}, {"TU NOW ", ""}};
            a = f1[n2][0]; b = f1[n2][1];
        }
        pon(pon(pon(atom->text, a), atom->call), b);
        atom->kind = JTTY_ATOM_CALL;
        return true;
    }

    if (i2 == 2) {
        atom->kind = JTTY_ATOM_STRUCT;
        return decode_struct(g >> 5, (g >> 2) & 7u, atom->text);
    }

    /* i2 == 3: TEXT5, kept with its spaces; padding goes at EOM */
    for (int k = 0; k < 5; k++) {
        atom->text[k] = TEXT5_ALPHABET[(g >> (26 - 6 * k)) & 63u];
    }
    atom->text[5] = '\0';
    atom->kind = JTTY_ATOM_TEXT5;
    return true;
}

void jtty_source_append(char *msg, const jtty_atom_t *atom)
{
    size_t len = strlen(msg);

    if (len < JTTY_MSG_MAX)
        copia(msg + len, JTTY_MSG_MAX + 1 - len, atom->text);
    len = strlen(msg);
    if (atom->kind != JTTY_ATOM_TEXT5 && len < JTTY_MSG_MAX) {
        msg[len] = ' ';
        msg[len + 1] = 0;
    }
    if (atom->eom) {
        len = strlen(msg);
        while (len > 0 && msg[len - 1] == ' ') {
            msg[--len] = '\0';
        }
    }
}

/* ---- Normalization ------------------------------------------------------ */

void jtty_pack_normalize(const char *in, char *out, size_t size)
{
    size_t o = 0;
    size_t n = 0;
    bool   space = false;

    for (; *in != '\0' && n < JTTY_MSG_MAX; in++, n++) {
        char c = *in >= 'a' && *in <= 'z' ? (char)(*in - 32) : *in;

        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            space = (o > 0);
            continue;
        }
        if (c == '\0' || strchr(TEXT5_ALPHABET, c) == NULL) {
            c = '#';
        }
        if (space && o + 1 < size) {
            out[o++] = ' ';
        }
        space = false;
        if (o + 1 < size) {
            out[o++] = c;
        }
    }
    out[o] = '\0';
}

/* ---- Atoms ---------------------------------------------------------------- */

static jtty_payload_t grammar(uint32_t g)
{
    return (jtty_payload_t)g << 2;
}

static jtty_payload_t struct30(uint32_t body27, unsigned family)
{
    return grammar((body27 << 5) | (family << 2) | 2u);
}

static jtty_payload_t call_atom(uint32_t n28, unsigned i2, unsigned n2)
{
    return grammar((n28 << 4) | (n2 << 2) | i2);
}

/* A standard call that comes back the same through the 28-bit codec. */
static bool std_call(const char *tok, uint32_t *n28)
{
    char back[16];

    (void)back;
    return jtty_call_standard(tok) && jtty_call28_pack(tok, n28);
}

/* Canonical unsigned decimal 0..max: no sign, no leading zero but "0". */
static bool decimal(const char *tok, uint32_t max, uint32_t *v)
{
    uint32_t x = 0;
    size_t   n = strlen(tok);

    if (n == 0 || n > 6 || (n > 1 && tok[0] == '0')) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        if (!isdigit_((unsigned char)tok[i])) {
            return false;
        }
        x = x * 10 + (uint32_t)(tok[i] - '0');
    }
    if (x > max) {
        return false;
    }
    *v = x;
    return true;
}

static bool grid4(const char *tok, uint32_t *code)
{
    if (strlen(tok) != 4 || tok[0] < 'A' || tok[0] > 'R' || tok[1] < 'A' || tok[1] > 'R' ||
        !isdigit_((unsigned char)tok[2]) || !isdigit_((unsigned char)tok[3])) {
        return false;
    }
    *code = (uint32_t)((((tok[0] - 'A') * 18 + (tok[1] - 'A')) * 10 + (tok[2] - '0')) * 10 +
                       (tok[3] - '0'));
    return true;
}

/* Base-36 token, two characters, or three without a leading zero, with
 * at least one letter. */
static bool qth_token(const char *tok, uint32_t *length, uint32_t *token)
{
    size_t   n = strlen(tok);
    uint32_t v = 0;
    bool     letter = false;

    if (n < 2 || n > 3 || (n == 3 && tok[0] == '0')) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        char c = tok[i];

        if (isdigit_((unsigned char)c)) {
            v = v * 36 + (uint32_t)(c - '0');
        } else if (c >= 'A' && c <= 'Z') {
            v = v * 36 + (uint32_t)(c - 'A' + 10);
            letter = true;
        } else {
            return false;
        }
    }
    *length = (n == 3);
    *token = v;
    return letter;
}

/* ---- Candidates at one position ------------------------------------------- */

typedef struct {
    int            len;         /* characters of rendering consumed */
    jtty_payload_t payload;
} cand_t;

#define MAX_CAND 16

/* Copies the k-th space-separated token from s (k = 0 first), "" past
 * the end. */
static void token_at(const char *s, int k, char *tok, size_t size)
{
    while (k-- > 0) {
        const char *sp = strchr(s, ' ');

        if (sp == NULL) {
            tok[0] = '\0';
            return;
        }
        s = sp + 1;
    }
    {
        const char *sp = strchr(s, ' ');
        size_t      n = sp ? (size_t)(sp - s) : strlen(s);

        if (n >= size) {
            n = size - 1;
        }
        memcpy(tok, s, n);
        tok[n] = '\0';
    }
}

/* Length of the first `k` tokens, with the spaces between them. */
static int span(const char *s, int k)
{
    int len = 0;

    for (int i = 0; i < k; i++) {
        char tok[32];

        token_at(s, i, tok, sizeof(tok));
        len += (int)strlen(tok) + (i ? 1 : 0);
    }
    return len;
}

static int candidates(const char *s, cand_t *c)
{
    char     t[4][32];
    int      n = 0;
    uint32_t n28;
    uint32_t v;

    for (int k = 0; k < 4; k++) {
        token_at(s, k, t[k], sizeof(t[k]));
    }

    /* call actions */
    if (!strcmp(t[0], "CQ") && !strcmp(t[2], "CQ") && std_call(t[1], &n28)) {
        c[n++] = (cand_t){span(s, 3), call_atom(n28, 0, 0)};
    }
    if (!strcmp(t[0], "TU") && !strcmp(t[2], "CQ") && std_call(t[1], &n28)) {
        c[n++] = (cand_t){span(s, 3), call_atom(n28, 0, 2)};
    }
    if (!strcmp(t[0], "TU") && !strcmp(t[1], "NOW") && std_call(t[2], &n28)) {
        c[n++] = (cand_t){span(s, 3), call_atom(n28, 1, 1)};
    }
    if (std_call(t[0], &n28)) {
        c[n++] = (cand_t){span(s, 1), call_atom(n28, 0, 1)};
        if (!strcmp(t[1], "TU")) {
            c[n++] = (cand_t){span(s, 2), call_atom(n28, 0, 3)};
        }
        if (!strcmp(t[1], "AGN?")) {
            c[n++] = (cand_t){span(s, 2), call_atom(n28, 1, 0)};
        }
    }

    /* CONTROL phrases, one or two words */
    for (int p = 0; p < (int)N_CONTROL; p++) {
        size_t len = strlen(CONTROL_PHRASES[p]);

        if (strncmp(s, CONTROL_PHRASES[p], len) == 0 && (s[len] == '\0' || s[len] == ' ')) {
            c[n++] = (cand_t){(int)len, struct30((uint32_t)p << 16, 4)};
        }
    }

    /* "599 <number>": GENERIC_NUMERIC, full role; a bare number field-only */
    if (!strcmp(t[0], "599") && decimal(t[1], 131071, &v)) {
        c[n++] = (cand_t){span(s, 2), struct30((1u << 26) | (7u << 22) | (v << 5), 0)};
    }
    /* EA2OY: "599 001", "599 023": SERIAL lo pinta igual, con tres cifras */
    if (!strcmp(t[0], "599") && strlen(t[1]) == 3u && t[1][0] == '0' && isdigit_(t[1][1]) && isdigit_(t[1][2])) {
        v = (uint32_t)(t[1][1] - '0') * 10u + (uint32_t)(t[1][2] - '0');
        c[n++] = (cand_t){7, struct30((1u << 26) | (v << 5), 0)};
    }
    if (decimal(t[0], 131071, &v)) {
        c[n++] = (cand_t){span(s, 1), struct30((7u << 22) | (v << 5), 0)};
    }

    /* "599 <token>": GENERIC_QTH, full role only */
    {
        uint32_t length;
        uint32_t token;

        if (!strcmp(t[0], "599") && qth_token(t[1], &length, &token)) {
            c[n++] = (cand_t){span(s, 2),
                              struct30((1u << 26) | (3u << 22) | (length << 21) | (token << 5), 1)};
        }
    }

    /* GRID4, full with "599 " or field-only */
    if (!strcmp(t[0], "599") && grid4(t[1], &v)) {
        c[n++] = (cand_t){span(s, 2), struct30((1u << 23) | (1u << 22) | (v << 7), 4)};
    }
    if (grid4(t[0], &v)) {
        c[n++] = (cand_t){span(s, 1), struct30((1u << 23) | (v << 7), 4)};
    }

    /* CLASS_SECTION "<count><class> <section>" */
    {
        size_t   len = strlen(t[0]);
        uint32_t count;
        char     num[4];

        if (len >= 2 && len <= 3 && t[0][len - 1] >= 'A' && t[0][len - 1] <= 'F') {
            memcpy(num, t[0], len - 1);
            num[len - 1] = '\0';
            if (decimal(num, 32, &count) && count >= 1) {
                for (int sec = 0; sec < (int)N_SECTIONS; sec++) {
                    if (!strcmp(t[1], SECTIONS[sec])) {
                        uint32_t cls = (uint32_t)(t[0][len - 1] - 'A');

                        c[n++] = (cand_t){span(s, 2),
                                          struct30((1u << 24) | (count << 18) | (cls << 15) |
                                                       ((uint32_t)(sec + 1) << 8), 2)};
                        break;
                    }
                }
            }
        }
    }
    return n;
}

/* ---- Packing ---------------------------------------------------------------- */

static jtty_payload_t text5(const char *s, int len)
{
    uint32_t g = 0;

    for (int k = 0; k < 5; k++) {
        char        ch = (k < len) ? s[k] : ' ';
        const char *p = strchr(TEXT5_ALPHABET, ch);

        g = (g << 6) | (uint32_t)(p ? p - TEXT5_ALPHABET : 35);
    }
    return grammar((g << 2) | 3u);
}

static bool renders_as(const jtty_payload_t *p, int n, const char *want)
{
    char msg[JTTY_MSG_MAX + 1] = "";

    for (int i = 0; i < n; i++) {
        jtty_atom_t atom;

        if (!jtty_source_decode(p[i], &atom)) {
            return false;
        }
        jtty_source_append(msg, &atom);
    }
    return strcmp(msg, want) == 0;
}

static int pack_text5_only(const char *s, jtty_payload_t *out)
{
    int len = (int)strlen(s);
    int n = 0;

    for (int i = 0; i < len && n < JTTY_MAX_FRAMES; i += 5) {
        out[n++] = text5(s + i, len - i < 5 ? len - i : 5);
    }
    if (n > 0) {
        out[n - 1] |= JTTY_EOM_BIT;
    }
    return n;
}

int jtty_pack_text(const char *text, jtty_payload_t out[JTTY_MAX_FRAMES],
                   char *norm, size_t norm_size)
{
    char           s[JTTY_MSG_MAX + 1];
    int            len;
    int            cost[JTTY_MSG_MAX + 2];
    int            next[JTTY_MSG_MAX + 2];
    int            used[JTTY_MSG_MAX + 2];          /* span consumed */
    jtty_payload_t pay[JTTY_MSG_MAX + 2];
    int            n = 0;

    jtty_pack_normalize(text, s, sizeof(s));
    if (norm != NULL) {
        copia(norm, norm_size, s);
    }
    len = (int)strlen(s);
    if (len == 0) {
        return 0;
    }

    /* fewest frames from each offset to the end */
    cost[len] = 0;
    for (int i = len - 1; i >= 0; i--) {
        cand_t c[MAX_CAND];
        int    nc = 0;
        int    best;
        bool   best_struct;

        /* TEXT5: five characters, or the padded last few */
        {
            int take = (len - i < 5) ? len - i : 5;

            best = 1 + cost[i + take];
            next[i] = i + take;
            used[i] = take;
            pay[i] = text5(s + i, take);
            best_struct = false;
        }

        if (s[i] != ' ' && (i == 0 || s[i - 1] == ' ')) {
            nc = candidates(s + i, c);
        }
        for (int k = 0; k < nc; k++) {
            int end = i + c[k].len;
            int nx = (end < len) ? end + 1 : end;   /* the implicit space */
            int cst = 1 + cost[nx];

            if (cst < best || (cst == best && (!best_struct || c[k].len > used[i]))) {
                best = cst;
                next[i] = nx;
                used[i] = c[k].len;
                pay[i] = c[k].payload;
                best_struct = true;
            }
        }
        cost[i] = best;
    }

    for (int i = 0; i < len && n < JTTY_MAX_FRAMES; i = next[i]) {
        out[n++] = pay[i];
    }
    out[n - 1] |= JTTY_EOM_BIT;

    if (!renders_as(out, n, s)) {
        n = pack_text5_only(s, out);
    }
    return n;
}
