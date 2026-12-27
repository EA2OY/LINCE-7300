/* Emacs style mode select   -*- C++ -*-
 *-----------------------------------------------------------------------------
 *
 *
 *  PrBoom: a Doom port merged with LxDoom and LSDLDoom
 *  based on BOOM, a modified and improved DOOM engine
 *  Copyright (C) 1999 by
 *  id Software, Chi Hoang, Lee Killough, Jim Flynn, Rand Phares, Ty Halderman
 *  Copyright (C) 1999-2000 by
 *  Jess Haas, Nicolas Kalkhof, Colin Phipps, Florian Schulze
 *  Copyright 2005, 2006 by
 *  Florian Schulze, Colin Phipps, Neil Stevens, Andrey Budko
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 2
 *  of the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 *  02111-1307, USA.
 *
 * DESCRIPTION:
 *      Status bar code.
 *      Does the face/direction indicator animatin.
 *      Does palette indicators as well (red pain/berserk, bright pickup)
 *
 *-----------------------------------------------------------------------------*/

#include "doomdef.h"
#include "m_random.h"
#include "w_wad.h"
#include "st_stuff.h"
#include "w_wad.h"
#include "v_video.h"
#include "r_main.h"
#include "am_map.h"
#include "global_data.h"
#include "lprintf.h"

//
// STATUS BAR CODE
//


// Respond to keyboard input events,
//  intercept cheats.


static int ST_calcPainOffset(void)
{
    static int lastcalc;
    static int oldhealth = -1;
    int health = _g->player.health > 100 ? 100 : _g->player.health;

    if (health != oldhealth)
    {
        lastcalc = ST_FACESTRIDE * (((100 - health) * ST_NUMPAINFACES) / 101);
        oldhealth = health;
    }
    return lastcalc;
}

//
// This is a not-very-pretty routine which handles
//  the face states and their timing.
// the precedence of expressions is:
//  dead > evil grin > turned head > straight ahead
//

static void ST_updateFaceWidget(void)
{
    int         i;
    angle_t     badguyangle;
    angle_t     diffang;
    static int  lastattackdown = -1;
    static int  priority = 0;
    bool     doevilgrin;

    if (priority < 10)
    {
        // dead
        if (!_g->player.health)
        {
            priority = 9;
            _g->st_faceindex = ST_DEADFACE;
            _g->st_facecount = 1;
        }
    }

    if (priority < 9)
    {
        if (_g->player.bonuscount)
        {
            // picking up bonus
            doevilgrin = false;

            for (i=0;i<NUMWEAPONS;i++)
            {
                if (_g->oldweaponsowned[i] != _g->player.weaponowned[i])
                {
                    doevilgrin = true;
                    _g->oldweaponsowned[i] = _g->player.weaponowned[i];
                }
            }
            if (doevilgrin)
            {
                // evil grin if just picked up weapon
                priority = 8;
                _g->st_facecount = ST_EVILGRINCOUNT;
                _g->st_faceindex = ST_calcPainOffset() + ST_EVILGRINOFFSET;
            }
        }

    }

    //Restore the face looking at enemies direction in this SVN... Cause it's handy! ~Kippykip
    if (priority < 8)
    {
        if (_g->player.damagecount && _g->player.attacker && _g->player.attacker != _g->player.mo)
        {
            // being attacked
            priority = 7;

            // haleyjd 10/12/03: classic DOOM problem of missing OUCH face
            // was due to inversion of this test:
            // if(plyr->health - st_oldhealth > ST_MUCHPAIN)
            if(_g->st_oldhealth - _g->player.health > ST_MUCHPAIN)
            {
                _g->st_facecount = ST_TURNCOUNT;
                _g->st_faceindex = ST_calcPainOffset() + ST_OUCHOFFSET;
            }
            else
            {
                badguyangle = R_PointToAngle2(_g->player.mo->x,
                                              _g->player.mo->y,
                                              _g->player.attacker->x,
                                              _g->player.attacker->y);

                if (badguyangle > _g->player.mo->angle)
                {
                    // whether right or left
                    diffang = badguyangle - _g->player.mo->angle;
                    i = diffang > ANG180;
                }
                else
                {
                    // whether left or right
                    diffang = _g->player.mo->angle - badguyangle;
                    i = diffang <= ANG180;
                } // confusing, aint it?


                _g->st_facecount = ST_TURNCOUNT;
                _g->st_faceindex = ST_calcPainOffset();

                if (diffang < ANG45)
                {
                    // head-on
                    _g->st_faceindex += ST_RAMPAGEOFFSET;
                }
                else if (i)
                {
                    // turn face right
                    _g->st_faceindex += ST_TURNOFFSET;
                }
                else
                {
                    // turn face left
                    _g->st_faceindex += ST_TURNOFFSET+1;
                }
            }
        }
    }

    if (priority < 7)
    {
        if (_g->player.damagecount)
        {
            // haleyjd 10/12/03: classic DOOM problem of missing OUCH face
            // was due to inversion of this test:
            // if(plyr->health - st_oldhealth > ST_MUCHPAIN)
            if(_g->st_oldhealth - _g->player.health > ST_MUCHPAIN)
            {
                priority = 7;
                _g->st_facecount = ST_TURNCOUNT;
                _g->st_faceindex = ST_calcPainOffset() + ST_OUCHOFFSET;
            }
            else
            {
                priority = 6;
                _g->st_facecount = ST_TURNCOUNT;
                _g->st_faceindex = ST_calcPainOffset() + ST_RAMPAGEOFFSET;
            }

        }
    }

    if (priority < 6)
    {
        // rapid firing
        if (_g->player.attackdown)
        {
            if (lastattackdown==-1)
                lastattackdown = ST_RAMPAGEDELAY;
            else if (!--lastattackdown)
            {
                priority = 5;
                _g->st_faceindex = ST_calcPainOffset() + ST_RAMPAGEOFFSET;
                _g->st_facecount = 1;
                lastattackdown = 1;
            }
        }
        else
            lastattackdown = -1;

    }

    if (priority < 5)
    {
        // invulnerability
        if ((_g->player.cheats & CF_GODMODE)
                || _g->player.powers[pw_invulnerability])
        {
            priority = 4;

            _g->st_faceindex = ST_GODFACE;
            _g->st_facecount = 1;

        }

    }

    // look left or look right if the facecount has timed out
    if (!_g->st_facecount)
    {
        _g->st_faceindex = ST_calcPainOffset() + (_g->st_randomnumber % 3);
        _g->st_facecount = ST_STRAIGHTFACECOUNT;
        priority = 0;
    }

    _g->st_facecount--;

}



static void ST_updateWidgets(void)
{
    int         i;


    // update keycard multiple widgets
    for (i=0;i<3;i++)
    {
        _g->keyboxes[i] = _g->player.cards[i] ? i : -1;

        //jff 2/24/98 select double key
        //killough 2/28/98: preserve traditional keys by config option

        if (_g->player.cards[i+3])
            _g->keyboxes[i] = i+3;
    }

    // refresh everything if this is him coming back to life
    ST_updateFaceWidget();
}

void ST_Ticker(void)
{
    _g->st_randomnumber = M_Random();
    ST_updateWidgets();
    _g->st_oldhealth = _g->player.health;
}


static void ST_doPaletteStuff(void)
{
    int         palette;
    int cnt = _g->player.damagecount;

    if (_g->player.powers[pw_strength])
    {
        // slowly fade the berzerk out
        int bzc = 12 - (_g->player.powers[pw_strength]>>6);
        if (bzc > cnt)
            cnt = bzc;
    }

    if (cnt)
    {
        palette = (cnt+7)>>3;
        if (palette >= NUMREDPALS)
            palette = NUMREDPALS-1;

        /* cph 2006/08/06 - if in the menu, reduce the red tint - navigating to
       * load a game can be tricky if the screen is all red */

        palette += STARTREDPALS;
    }
    else
        if (_g->player.bonuscount)
        {
            palette = (_g->player.bonuscount+7)>>3;
            if (palette >= NUMBONUSPALS)
                palette = NUMBONUSPALS-1;
            palette += STARTBONUSPALS;
        }
        else
            if (_g->player.powers[pw_ironfeet] > 4*32 || _g->player.powers[pw_ironfeet] & 8)
                palette = RADIATIONPAL;
            else
                palette = 0;

    if (palette != _g->st_palette) {
        V_SetPalette(_g->st_palette = palette); // CPhipps - use new palette function
    }
}

/* EA2OY: la barra entera, en cada cuadro, en su sitio de siempre (320 x 200) */
static void cifras(int x, int y, const short *c, int v, int max)
{
    if (v < 0) v = 0;
    const int w = V_Ancho(c[0]);
    do { x -= w; V_DrawNumPatch(x, y, 0, c[v % 10]); v /= 10; } while (v && --max);
}
void ST_Drawer(void)
{
    const player_t *const p = &_g->player;
    ST_doPaletteStuff();
    V_DrawNumPatch(0, 168, 0, _g->stbar);
    V_DrawNumPatch(104, 168, 0, _g->starms);
    const int a = weaponinfo[p->readyweapon].ammo;
    if (a != am_noammo) cifras(44, 171, _g->tallnum, p->ammo[a], 3);
    cifras(90, 171, _g->tallnum, p->health, 3);
    cifras(221, 171, _g->tallnum, p->armorpoints, 3);
    static short porciento;
    if (!porciento) porciento = (short)W_GetNumForName("STTPRCNT");
    V_DrawNumPatch(90, 171, 0, porciento); V_DrawNumPatch(221, 171, 0, porciento);
    for (int i = 0; i < 6; i++) V_DrawNumPatch(111 + (i % 3) * 12, 172 + (i / 3) * 10, 0, p->weaponowned[i + 1] || (i == 1 && p->weaponowned[wp_supershotgun]) ? _g->shortnum[i + 2] : _g->grisnum[i + 2]);
    for (int i = 0; i < 3; i++) if (_g->keyboxes[i] >= 0) V_DrawNumPatch(239, 171 + 10 * i, 0, _g->keys[_g->keyboxes[i]]);
    static const byte Y[4] = { 173, 179, 191, 185 };
    for (int i = 0; i < 4; i++) { cifras(288, Y[i], _g->shortnum, p->ammo[i], 3); cifras(314, Y[i], _g->shortnum, p->maxammo[i], 3); }
    V_DrawNumPatch(143, 168, 0, _g->faces[_g->st_faceindex]);
}
static short num(const char *f, int a, int b) { char n[9]; lsnprintf(n, sizeof n, f, a, b); return (short)W_GetNumForName(n); }
void ST_Init(void)
{
    int f = 0;
    for (int i = 0; i < 10; i++) { _g->tallnum[i] = num("STTNUM%d", i, 0); _g->shortnum[i] = num("STYSNUM%d", i, 0); _g->grisnum[i] = i > 1 && i < 8 ? num("STGNUM%d", i, 0) : 0; }
    for (int i = 0; i < NUMCARDS; i++) _g->keys[i] = num("STKEYS%d", i, 0);
    for (int i = 0; i < ST_NUMPAINFACES; i++) {
        for (int j = 0; j < ST_NUMSTRAIGHTFACES; j++) _g->faces[f++] = num("STFST%d%d", i, j);
        _g->faces[f++] = num("STFTR%d0", i, 0); _g->faces[f++] = num("STFTL%d0", i, 0); _g->faces[f++] = num("STFOUCH%d", i, 0); _g->faces[f++] = num("STFEVL%d", i, 0); _g->faces[f++] = num("STFKILL%d", i, 0);
    }
    _g->faces[f++] = num("STFGOD0", 0, 0); _g->faces[f] = num("STFDEAD0", 0, 0);
    _g->stbar = num("STBAR", 0, 0); _g->starms = num("STARMS", 0, 0);
}
void ST_Start(void)
{
    _g->st_faceindex = 0; _g->st_palette = -1; _g->st_oldhealth = -1;
    for (int i = 0; i < NUMWEAPONS; i++) _g->oldweaponsowned[i] = _g->player.weaponowned[i];
    for (int i = 0; i < 3; i++) _g->keyboxes[i] = -1;
}
