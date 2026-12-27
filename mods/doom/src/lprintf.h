/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef LPRINTF_H
#define LPRINTF_H
#include <stdarg.h>
#define lprintf(...) ((void)0)
int lsnprintf(char *buf, unsigned int size, const char *fmt, ...);      /* %s %.Ns %d %.Nd %% */
void I_Error(const char *error, ...) __attribute__((noreturn));         /* sale del motor y lo cuenta en la pantalla */
#endif
