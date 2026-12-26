/* SPDX-License-Identifier: GPL-3.0-only
 * Canciones de BLOQUES: que se lean, que cuadren los compases y que BLOQUES.TXT mande sobre las de fabrica.
 *   prueba_canciones [carpeta [musica]]     con carpeta, deja ahi cada cancion en WAV, tal como la saca el sintetizador;
 *   con musica, comprueba los ocho WAV de esa carpeta */
#include <stdio.h>
#include <stdlib.h>
#include "../mods/juegos/src/cancion.c"
#include "../mods/comun/sonido.inc"
volatile uint32_t idioma;
static const char *sd;                                   /* BLOQUES.TXT */
static struct { char n[16]; uint8_t *d; uint32_t l; } wavs[8]; static uint32_t wn, pos; static int abierto = -1, leidos_kb;
int ic_file_open(const char *p, int m) { (void)m; pos = 0; if (abierto >= 0) { puts("FAIL dos archivos abiertos"); exit(1); } if (strstr(p, ".TXT")) return sd ? (abierto = 99) : -5;
    for (uint32_t i = 0; i < wn; i++) if (!strcmp(strrchr(p, '\\') + 1, wavs[i].n)) return abierto = (int)i; return -5; }
int ic_file_read(int h, void *b, uint32_t k) { const uint8_t *d = h == 99 ? (const uint8_t *)sd : wavs[h].d; const uint32_t l = h == 99 ? (uint32_t)strlen(sd) : wavs[h].l, q = pos < l ? l - pos : 0; if (k > q) k = q; if (h == 99 && k > 7) k = 7; memcpy(b, d + pos, k); pos += k; leidos_kb += (int)k; return (int)k; }
int ic_file_close(int h) { if (h != abierto) { puts("FAIL cierra otro"); exit(1); } abierto = -1; return 0; } int ic_file_write(int h, const void *b, uint32_t k) { (void)h; (void)b; return (int)k; }
int ic_file_seek(int h, uint32_t o) { (void)h; pos = o; return (int)o; } int ic_file_delete(const char *p) { (void)p; return 0; }
static uint8_t saco[65536]; static uint32_t saco_n;      /* cada Can_Carga vuelve a empezar */
void *ic_alloc(uint32_t k) { void *q = saco + saco_n; saco_n += (k + 7) & ~7u; if (saco_n > sizeof saco) { puts("FAIL memoria"); exit(1); } memset(q, 0, k); return q; } void ic_sleep_ms(uint32_t k) { (void)k; } uint32_t J_rnd(uint32_t k) { return (uint32_t)rand() % k; }
void ic_log_u32(const char *a, uint32_t b) { (void)a; (void)b; } int ic_module_stopping(void) { return 0; }
int ic_sound_start(const char *p) { (void)p; return 1; } void ic_sound_stop(void) {} int ic_sound_state(void) { return 1; }
static void pon(const char *nom, uint32_t hz, uint32_t can, uint32_t bits, uint32_t ms, double tono, uint32_t miente)
{
    const uint32_t by = bits / 8, n = (uint32_t)((uint64_t)hz * ms / 1000) * can * by; uint8_t *d = calloc(1, 100 + n); uint32_t a = 12;
    memcpy(d, "RIFF....WAVEfmt ", 16); d[16] = 16; d[20] = 1; d[22] = (uint8_t)can; memcpy(d + 24, &hz, 4); d[34] = (uint8_t)bits; a = 36; memcpy(d + a, "LIST", 4); d[a + 4] = 25; a += 8 + 26; memcpy(d + a, "data", 4); const uint32_t dice = n + miente; memcpy(d + a + 4, &dice, 4); a += 8;
    for (uint32_t i = 0; i < n / by; i++) { const double v = .5 * __builtin_sin(6.283185307 * tono * (i / can) / hz); if (bits == 8) d[a + i] = (uint8_t)(128 + 127 * v); else { const int16_t q = (int16_t)(32767 * v); memcpy(d + a + 2 * i, &q, 2); } }
    strcpy(wavs[wn].n, nom); wavs[wn].d = d; wavs[wn++].l = a + n;
}
static double hz_de(const int16_t *s, uint32_t n) { uint32_t c = 0; for (uint32_t i = 1; i < n; i++) c += s[i - 1] < 0 && s[i] >= 0; return 8000.0 * c / n; }
static int16_t bufer[80000]; static uint32_t huecos;
static void oye(uint32_t ms) { huecos = 0; uint32_t z = 0; for (uint32_t i = 0; i < ms * 8; i += 6) { if (i % 80 < 6) { Can_Tick(); Can_Hilo(); } on_play(bufer + i); for (int k = 0; k < 6; k++) { z = bufer[i + (uint32_t)k] ? 0 : z + 1; if (z > huecos) huecos = z; } } }
static int mal; static void debe(int c, const char *t) { printf("%s %s\n", c ? "PASS" : "FAIL", t); if (!c) mal = 1; }
static void graba(const char *d, const char *nom, uint32_t ms)
{
    char r[400]; snprintf(r, sizeof r, "%s/%s.wav", d, nom); FILE *f = fopen(r, "wb"); const uint32_t n = ms * 16u;
    uint32_t c[11] = { 0x46464952, n + 36, 0x45564157, 0x20746D66, 16, 0x00010001, 8000, 16000, 0x00100002, 0x61746164, n }; fwrite(c, 4, 11, f);
    for (uint32_t i = 0; i < ms * 8u / 6u; i++) { int16_t s[6]; on_play(s); fwrite(s, 2, 6, f); } fclose(f);
}
int main(int n, char **v)
{
    static const char *const NOM[6] = { "NIVEL1", "NIVEL2", "NIVEL3-Kalinka", "NIVEL4-Troika", "FASE", "FIN" };
    static Son_Nota o[NOTAS]; son_on = 1; son_vol = 4;
    for (uint32_t i = 0; i < 6; i++) {
        const uint32_t k = busca(i, o, i < 4 ? NOTAS : 31); uint32_t ms = 0, a = 9999, z = 0; double c = 0;
        const char *b = strstr(DE[i], "b="); const double negra = 60000.0 / atoi(b + 2);
        for (uint32_t j = 0; j < k; j++) { ms += o[j].ms; if (o[j].hz) { if (o[j].hz < a) a = o[j].hz; if (o[j].hz > z) z = o[j].hz; } }
        c = ms / negra; printf("%-15s %3u notas, %5.1f s, %6.2f negras, de %u a %u Hz\n", NOM[i], k, ms / 1000.0, c, a, z);
        debe(k > 5 && a > 150 && z < 2000, "se lee"); if (i < 4) debe(c - (int)(c + .3) < .3 && !((int)(c + .3) % 2), "compases enteros");
        if (n > 1) { if (i < 4) { Can_Nivel(i, 0); graba(v[1], NOM[i], ms * 25u / (25u + i) + 400u); } else { Son_Musica(0, 100); if (i == 4) Son_Notas(o, SON_SQ); else Can_Fin(); graba(v[1], NOM[i], ms + 300u); } }
    }
    sd = "# mis canciones\r\nnivel2: d=4,o=5,b=100: a, 8c#6., p, h5\r\nNIVEL3:rota\nNIVEL4:d=4,o=5,b=100:a,z\nFIN:d=0,o=5,b=100:a"; saco_n = 0; Can_Carga();
    debe(busca(1, o, NOTAS) == 4 && o[0].hz == 880 && o[0].ms == 600 && o[1].hz == 1108 && o[1].ms == 450 && !o[2].hz && o[3].hz == 987, "la de la SD manda, y se lee bien");
    debe(busca(0, o, NOTAS) > 50 && busca(2, o, NOTAS) > 50 && busca(3, o, NOTAS) > 50 && busca(5, o, 31) > 5, "la que falta o esta mal: la de fabrica");
    char *g = malloc(20000); strcpy(g, "NIVEL1:d=32,o=8,b=900:"); while (strlen(g) < 19000) strcat(g, "b,"); sd = g; saco_n = 0; Can_Carga(); debe(busca(0, o, NOTAS) == NOTAS - 1, "larguisima: se corta");
    srand(5); for (int i = 0; i < 200000; i++) { char t[64]; int k = rand() % 60; for (int j = 0; j < k; j++) t[j] = "NIVEL1:=dob,#.p8 \n9z"[rand() % 20]; t[k] = 0; char q[80]; snprintf(q, sizeof q, "NIVEL1:%s", t); sd = q; saco_n = 0; Can_Carga(); busca((uint32_t)i % 6u, o, 31); }
    debe(1, "200000 archivos con basura"); sd = 0;
    /* los WAV */
    Can_Calla(); Can_Hilo(); pon("BLOQUES1.WAV", 8000, 1, 8, 1500, 500, 0); pon("BLOQUES2.WAV", 44100, 2, 16, 4000, 700, 0); pon("BLOQFASE.WAV", 8000, 1, 8, 600, 1000, 0); pon("BLOQBAIL.WAV", 22050, 1, 16, 500, 300, 99999); pon("BLOQINI.WAV", 8000, 1, 24, 900, 300, 0);
    if (n > 2) { wn = 0; static const char *const W[8] = { "BLOQUES1", "BLOQUES2", "BLOQUES3", "BLOQUES4", "BLOQINI", "BLOQFASE", "BLOQBAIL", "BLOQFIN" }; for (int i = 0; i < 8; i++) { char r[400]; snprintf(r, sizeof r, "%s/%s.WAV", v[2], W[i]); FILE *f = fopen(r, "rb"); if (!f) { printf("FAIL %s\n", r); return 1; } fseek(f, 0, SEEK_END); wavs[wn].l = (uint32_t)ftell(f); rewind(f); wavs[wn].d = malloc(wavs[wn].l); if (fread(wavs[wn].d, 1, wavs[wn].l, f) != wavs[wn].l) return 1; fclose(f); snprintf(wavs[wn++].n, 16, "%s.WAV", W[i]); } }
    saco_n = 0; Can_Carga(); printf("WAV encontrados: %02x\n", w_hay);
    if (n > 2) { debe(w_hay == 255, "estan los ocho");
        for (uint32_t i = 0; i < 4; i++) { Can_Nivel(i, 0); oye(100); oye(9000); double e = 0; for (int q = 0; q < 72000; q++) e += bufer[q] * (double)bufer[q]; e = __builtin_sqrt(e / 72000); printf("nivel %u: medio %.0f, hueco mayor %u muestras, faltas %u\n", i + 1, e, huecos, w_falta); debe(e > 1000 && !w_falta, "suena, sin faltas"); }
        puts(mal ? "RESULTADO: FAIL" : "RESULTADO: PASS"); return mal; }
    debe(w_hay == (1u << W_N1 | 1u << W_N2 | 1u << W_FASE | 1u << W_BAIL), "se cogen los de 8 y 16 bits, y el de 24 no");
    Can_Nivel(0, 0); oye(100); oye(4000); printf("%.0f Hz, hueco %u\n", hz_de(bufer, 32000), huecos); debe(hz_de(bufer, 32000) > 490 && hz_de(bufer, 32000) < 510 && huecos < 20, "8 bits: tono exacto y vuelve a empezar sin hueco");
    Can_Nivel(1, 0); oye(100); oye(3000); debe(hz_de(bufer, 24000) > 690 && hz_de(bufer, 24000) < 710 && huecos < 20, "44100 en estereo de 16 bits: tono exacto");
    Can_Nivel(1, 1); oye(550); debe(hz_de(bufer + 800, 3200) > 980 && hz_de(bufer + 800, 3200) < 1020, "nivel superado: primero su sintonia"); oye(1000); debe(hz_de(bufer + 4000, 4000) > 680 && hz_de(bufer + 4000, 4000) < 720, "y despues la del nivel");
    Can_Nivel(3, 2); oye(400); debe(hz_de(bufer + 400, 2400) > 280 && hz_de(bufer + 400, 2400) < 320 && !mus, "el baile, aunque la cabecera mienta"); oye(1500); debe(mus != 0, "sin WAV del nivel 4: detras va la de fabrica");
    son_quieto = 1; oye(200); oye(500); debe(huecos > 3900, "en pausa, silencio"); son_quieto = 0; Can_Calla(); oye(100); oye(300); debe(huecos > 2300 && !mus, "se calla");
    for (int i = 0; i < 3000; i++) { const int q = rand() % 6; if (q == 0) Can_Calla(); else if (q == 1) Can_Inicio(); else if (q == 2) Can_Fin(); else Can_Nivel((uint32_t)rand() % 20u, rand() % 3); oye((uint32_t)(rand() % 40) * 3); } Can_Nivel(0, 0); oye(100); oye(1000); debe(huecos < 20, "3000 cambios seguidos y sigue sonando");
    srand(9); for (int i = 0; i < 20000; i++) { wn = 1; const uint32_t l = 60 + (uint32_t)rand() % 3000; memcpy(wavs[1].d, wavs[0].d, l); strcpy(wavs[1].n, "BLOQUES1.WAV"); uint8_t *t = wavs[0].d; wavs[0].d = wavs[1].d; const uint32_t tl = wavs[0].l; wavs[0].l = l; for (int k2 = rand() % 6; k2--;) wavs[0].d[12 + rand() % 70] = (uint8_t)rand(); Can_Nivel(0, 0); oye(30); wavs[0].d = t; wavs[0].l = tl; } debe(1, "20000 WAV rotos");
    puts(mal ? "RESULTADO: FAIL" : "RESULTADO: PASS"); return mal;
}
