/* SPDX-License-Identifier: GPL-3.0-only - EA2OY: lo que la app pide a ft8_lib para los mensajes, con los de LQ (lq_msg.c) */
#include <string.h>
#include "ft8/message.h"
#define LQ 1
#include "../../ft8/src/ft8_shared.h"
#include "lq_msg.h"
static void yo(void) { static char visto[12]; if (strcmp(visto, ft8_cfg.mycall)) { strcpy(visto, ft8_cfg.mycall); Lq_Mio(visto); } }
void ftx_message_init(ftx_message_t *m) { memset(m, 0, sizeof *m); }
uint8_t ftx_message_get_i3(const ftx_message_t *m) { (void)m; return 0; }
ftx_message_rc_t ftx_message_encode(ftx_message_t *m, ftx_callsign_hash_interface_t *h, const char *t)
{
    uint8_t p[10];
    (void)h; yo();
    if (!Lq_Cifra(t, p)) return FTX_MESSAGE_RC_ERROR_TYPE;
    memcpy(m->payload, p, 10);
    return FTX_MESSAGE_RC_OK;
}
ftx_message_rc_t ftx_message_decode(const ftx_message_t *m, ftx_callsign_hash_interface_t *h, char *o, ftx_message_offsets_t *f)
{
    char t[LQ_TXT];
    (void)h; (void)f; yo();
    if (!Lq_Lee(m->payload, t)) return FTX_MESSAGE_RC_ERROR_TYPE;
    strncpy(o, t, FTX_MAX_MESSAGE_LENGTH - 1); o[FTX_MAX_MESSAGE_LENGTH - 1] = 0;
    return FTX_MESSAGE_RC_OK;
}
