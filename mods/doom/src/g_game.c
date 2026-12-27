/* Emacs style mode select   -*- C++ -*-
 *-----------------------------------------------------------------------------
 *
 *
 *  PrBoom: a Doom port merged with LxDoom and LSDLDoom
 *  based on BOOM, a modified and improved DOOM engine
 *  Copyright (C) 1999 by
 *  id Software, Chi Hoang, Lee Killough, Jim Flynn, Rand Phares, Ty Halderman
 *  Copyright (C) 1999-2004 by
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
 * DESCRIPTION:  none
 *  The original Doom description was none, basically because this file
 *  has everything. This ties up the game logic, linking the menu and
 *  input code to the underlying game by creating & respawning players,
 *  building game tics, calling the underlying thing logic.
 *
 *-----------------------------------------------------------------------------
 */


#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "doomstat.h"
#include "f_finale.h"
#include "m_random.h"
#include "p_setup.h"
#include "p_tick.h"
#include "p_map.h"
#include "d_main.h"
#include "wi_stuff.h"
#include "st_stuff.h"
#include "am_map.h"
#include "w_wad.h"
#include "p_map.h"
#include "s_sound.h"
#include "dstrings.h"
#include "r_data.h"
#include "r_sky.h"
#include "p_inter.h"
#include "g_game.h"
#include "lprintf.h"

#include "global_data.h"

#include "motor_d.h"

//
// controls (have defaults)
//

#define MAXPLMOVE   (forwardmove[1])
static const fixed_t forwardmove[2] = {0x19, 0x32};
static const fixed_t sidemove[2]    = {0x18, 0x28};
Mandos d_man = { .arma = -1 };
static const byte* G_ReadDemoHeader(const byte* demo_p, size_t size, bool failonerror);



//
// G_BuildTiccmd
// Builds the player's ticcmd from all of the available inputs
//





/* EA2OY: lo que piden el dedo, las teclas y el dial */
static void G_BuildTiccmd(void)
{
    ticcmd_t *const cmd = &_g->player.cmd;
    const player_t *const p = &_g->player;
    const int v = d_man.corre;
    int w = wp_nochange;
    memset(cmd, 0, sizeof *cmd);
    cmd->forwardmove = (signed char)MAX(-MAXPLMOVE, MIN(d_man.ade * forwardmove[v] / 100, MAXPLMOVE));
    cmd->sidemove = (signed char)(d_man.lat * sidemove[v] / 100);
    cmd->angleturn = (short)d_man.giro;
    if (d_man.fuego) cmd->buttons |= BT_ATTACK;
    if (d_man.sola && p->playerstate == PST_LIVE) {      /* solo con un bicho vivo en la mira, y nunca un cohete a bocajarro */
        P_AimLineAttack(p->mo, p->mo->angle, 1024 * FRACUNIT);
        const mobj_t *const b = _g->linetarget;
        if (b && b->flags & MF_COUNTKILL && b->health > 0 && (p->readyweapon != wp_missile || P_AproxDistance(b->x - p->mo->x, b->y - p->mo->y) > 160 * FRACUNIT)) cmd->buttons |= BT_ATTACK;
    }
    if (d_man.usa) cmd->buttons |= BT_USE;
    if (d_man.arma == -3) w = P_WeaponCycleUp(&_g->player);
    else if (d_man.arma == -2) w = P_WeaponCycleDown(&_g->player);
    else if (d_man.arma >= 0) {
        w = d_man.arma;
        if (w == wp_fist && p->weaponowned[wp_chainsaw] && p->readyweapon != wp_chainsaw) w = wp_chainsaw;
        if (w == wp_shotgun && p->weaponowned[wp_supershotgun] && p->readyweapon != wp_supershotgun) w = wp_supershotgun;
        if (!p->weaponowned[w] || w == (int)p->readyweapon) w = wp_nochange;
    }
    else if (p->attackdown && !P_CheckAmmo(&_g->player)) w = P_SwitchWeapon(&_g->player);
    d_man.arma = -1;
    if (w != wp_nochange) cmd->buttons |= (byte)(BT_CHANGE | w << BT_WEAPONSHIFT);
}

//
// G_DoLoadLevel
//

static void G_DoLoadLevel (void)
{
    // Set the sky map.
    // First thing, we have a dummy sky texture name,
    //  a flat. The data is in the WAD only because
    //  we look for an actual index, instead of simply
    //  setting one.

    _g->skyflatnum = R_FlatNumForName ( SKYFLATNAME );

    // DOOM determines the sky texture to be used
    // depending on the current episode, and the game version.
    if (_g->gamemode == commercial)
    {
        _g->skytexture = R_LoadTextureByName(D_TEXT(SKY3));
        if (_g->gamemap < 12)
            _g->skytexture = R_LoadTextureByName(D_TEXT(SKY1));
        else
            if (_g->gamemap < 21)
                _g->skytexture = R_LoadTextureByName(D_TEXT(SKY2));
    }
    else //jff 3/27/98 and lets not forget about DOOM and Ultimate DOOM huh?
        switch (_g->gameepisode)
        {
            case 1:
                _g->skytexture = R_LoadTextureByName(D_TEXT(SKY1));
                break;
            case 2:
                _g->skytexture = R_LoadTextureByName(D_TEXT(SKY2));
                break;
            case 3:
                _g->skytexture = R_LoadTextureByName(D_TEXT(SKY3));
                break;
            case 4: // Special Edition sky
                _g->skytexture = R_LoadTextureByName(D_TEXT(SKY4));
                break;
        }//jff 3/27/98 end sky setting fix

    /* cph 2006/07/31 - took out unused levelstarttic variable */

    if (_g->wipegamestate == GS_LEVEL)
        _g->wipegamestate = -1;             // force a wipe

    _g->gamestate = GS_LEVEL;


    if (_g->playeringame && _g->player.playerstate == PST_DEAD)
        _g->player.playerstate = PST_REBORN;

    P_SetupLevel (_g->gameepisode, _g->gamemap);

    _g->gameaction = ga_nothing;
    Z_CheckHeap ();

    // clear cmd building stuff
    d_man = (Mandos){ .arma = -1 };

    // killough 5/13/98: in case netdemo has consoleplayer other than green
    ST_Start();
    _g->mensaje[0] = 0;
}


//
// G_Responder
// Get info needed to make ticcmd_ts for the players.
//



//
// G_Ticker
// Make ticcmd_ts for the players.
//

void G_Ticker (void)
{
    P_MapStart();

    if(_g->playeringame && _g->player.playerstate == PST_REBORN)
        G_DoReborn();

    P_MapEnd();

    // do things to change the game state
    while (_g->gameaction != ga_nothing)
    {
        switch (_g->gameaction)
        {
        case ga_loadlevel:
            _g->player.playerstate = PST_REBORN;
            G_DoLoadLevel ();
            break;
        case ga_playdemo:
            G_DoPlayDemo ();
            break;
        case ga_completed:
            G_DoCompleted ();
            break;
        case ga_victory:
            F_StartFinale ();
            break;
        case ga_worlddone:
            G_DoWorldDone ();
            break;
        default:
            break;
        }
    }

    {
        if (_g->playeringame)
        {
            if (_g->demoplayback)
                G_ReadDemoTiccmd (&_g->player.cmd);
            else
                G_BuildTiccmd ();
        }
    }

    // cph - if the gamestate changed, we may need to clean up the old gamestate
    if (_g->gamestate != _g->prevgamestate)
    {
        switch (_g->prevgamestate)
        {
        case GS_LEVEL:
            // This causes crashes at level end - Neil Stevens
            // The crash is because the sounds aren't stopped before freeing them
            // the following is a possible fix
            // This fix does avoid the crash wowever, with this fix in, the exit
            // switch sound is cut off
            // S_Stop();
            // Z_FreeTags(PU_LEVEL, PU_PURGELEVEL-1);
            break;
        case GS_INTERMISSION:
            WI_End();
        default:
            break;
        }
        _g->prevgamestate = _g->gamestate;
    }

    // do main actions
    switch (_g->gamestate)
    {
    case GS_LEVEL:
        P_Ticker ();
        ST_Ticker ();
        AM_Ticker ();
        D_Mensajes();
        break;

    case GS_INTERMISSION:
        WI_Ticker ();
        break;

    case GS_FINALE:
        F_Ticker ();
        break;



    default:
        break;
    }
}

//
// PLAYER STRUCTURE FUNCTIONS
// also see P_SpawnPlayer in P_Things
//

//
// G_PlayerFinishLevel
// Can when a player completes a level.
//

static void G_PlayerFinishLevel()
{
    player_t *p = &_g->player;
    memset(p->powers, 0, sizeof p->powers);
    memset(p->cards, 0, sizeof p->cards);
    p->mo = NULL;           // cph - this is allocated PU_LEVEL so it's gone
    p->extralight = 0;      // cancel gun flashes
    p->fixedcolormap = 0;   // cancel ir gogles
    p->damagecount = 0;     // no palette changes
    p->bonuscount = 0;
}

//
// G_PlayerReborn
// Called after a player dies
// almost everything is cleared and initialized
//

void G_PlayerReborn ()
{
    player_t *p;
    int i;
    int killcount;
    int itemcount;
    int secretcount;

    killcount = _g->player.killcount;
    itemcount = _g->player.itemcount;
    secretcount = _g->player.secretcount;

    p = &_g->player;

    int cheats = p->cheats;
    memset (p, 0, sizeof(*p));
    p->cheats = cheats;

    _g->player.killcount = killcount;
    _g->player.itemcount = itemcount;
    _g->player.secretcount = secretcount;

    p->usedown = p->attackdown = true;  // don't do anything immediately
    p->playerstate = PST_LIVE;
    p->health = initial_health;  // Ty 03/12/98 - use dehacked values
    p->readyweapon = p->pendingweapon = wp_pistol;
    p->weaponowned[wp_fist] = true;
    p->weaponowned[wp_pistol] = true;
    p->ammo[am_clip] = initial_bullets; // Ty 03/12/98 - use dehacked values

    for (i=0 ; i<NUMAMMO ; i++)
        p->maxammo[i] = miscinfo->maxammo[i];
}

//
// G_DoReborn
//

void G_DoReborn ()
{
    _g->gameaction = ga_loadlevel;      // reload the level from scratch
}

// DOOM Par Times
const int pars[4][10] = {
    {0},
    {0,30,75,120,90,165,180,180,30,165},
    {0,90,90,90,120,90,360,240,30,170},
    {0,90,45,90,150,90,90,165,30,135}
};

// DOOM II Par Times
const int cpars[32] = {
    30,90,120,120,90,150,120,120,270,90,  //  1-10
    210,150,150,150,210,150,420,150,210,150,  // 11-20
    240,150,180,150,150,300,330,420,300,180,  // 21-30
    120,30          // 31-32
};


void G_ExitLevel (void)
{
    _g->secretexit = false;
    _g->gameaction = ga_completed;
}

// Here's for the german edition.
// IF NO WOLF3D LEVELS, NO SECRET EXIT!

void G_SecretExitLevel (void)
{
    if (_g->gamemode!=commercial || _g->haswolflevels)
        _g->secretexit = true;
    else
        _g->secretexit = false;
    _g->gameaction = ga_completed;
}

//
// G_DoCompleted
//

void G_DoCompleted (void)
{
    _g->gameaction = ga_nothing;

    if (_g->playeringame)
        G_PlayerFinishLevel();        // take away cards and stuff

    if (_g->automapmode & am_active)
        AM_Stop();

    if (_g->gamemode != commercial && _g->gamemap == 9) // kilough 2/7/98
        _g->player.didsecret = true;

    _g->wminfo.didsecret = _g->player.didsecret;
    _g->wminfo.epsd = _g->gameepisode -1;
    _g->wminfo.last = _g->gamemap -1;

    // wminfo.next is 0 biased, unlike gamemap
    if (_g->gamemode == commercial)
    {
        if (_g->secretexit)
            switch(_g->gamemap)
            {
                case 15:
                    _g->wminfo.next = 30; break;
                case 31:
                    _g->wminfo.next = 31; break;
            }
        else
            switch(_g->gamemap)
            {
                case 31:
                case 32:
                    _g->wminfo.next = 15; break;
                default:
                    _g->wminfo.next = _g->gamemap;
            }
    }
    else
    {
        if (_g->secretexit)
            _g->wminfo.next = 8;  // go to secret level
        else
            if (_g->gamemap == 9)
            {
                // returning from secret level
                switch (_g->gameepisode)
                {
                    case 1:
                        _g->wminfo.next = 3;
                        break;
                    case 2:
                        _g->wminfo.next = 5;
                        break;
                    case 3:
                        _g->wminfo.next = 6;
                        break;
                    case 4:
                        _g->wminfo.next = 2;
                        break;
                }
            }
            else
                _g->wminfo.next = _g->gamemap;          // go to next level
    }

    _g->wminfo.maxkills = _g->totalkills;
    _g->wminfo.maxitems = _g->totalitems;
    _g->wminfo.maxsecret = _g->totalsecret;

    if ( _g->gamemode == commercial )
        _g->wminfo.partime = TICRATE*cpars[_g->gamemap-1];
    else
        _g->wminfo.partime = TICRATE*pars[_g->gameepisode][_g->gamemap];

    _g->wminfo.pnum = 0;


    _g->wminfo.plyr[0].in = _g->playeringame;
    _g->wminfo.plyr[0].skills = _g->player.killcount;
    _g->wminfo.plyr[0].sitems = _g->player.itemcount;
    _g->wminfo.plyr[0].ssecret = _g->player.secretcount;
    _g->wminfo.plyr[0].stime = _g->leveltime;

    /* cph - modified so that only whole seconds are added to the totalleveltimes
   *  value; so our total is compatible with the "naive" total of just adding
   *  the times in seconds shown for each level. Also means our total time
   *  will agree with Compet-n.
   */
    _g->wminfo.totaltimes = (_g->totalleveltimes += (_g->leveltime - _g->leveltime%35));

    _g->gamestate = GS_INTERMISSION;
    _g->automapmode &= ~am_active;

    WI_Start (&_g->wminfo);
}

//
// G_WorldDone
//

void G_WorldDone (void)
{
    _g->gameaction = ga_worlddone;

    if (_g->secretexit)
        _g->player.didsecret = true;

    if (_g->gamemode == commercial)
    {
        switch (_g->gamemap)
        {
        case 15:
        case 31:
            if (!_g->secretexit)
                break;
        [[fallthrough]];
        case 6:
        case 11:
        case 20:
        case 30:
            F_StartFinale ();
            break;
        }
    }
    else if (_g->gamemap == 8)
        _g->gameaction = ga_victory; // cph - after ExM8 summary screen, show victory stuff
}

void G_DoWorldDone (void)
{
    _g->idmusnum = -1;             //jff 3/17/98 allow new level's music to be loaded
    _g->gamestate = GS_LEVEL;
    _g->gamemap = _g->wminfo.next+1;
    G_DoLoadLevel();
    _g->gameaction = ga_nothing;
}

// killough 2/28/98: A ridiculously large number
// of players, the most you'll ever need in a demo
// or savegame. This is used to prevent problems, in
// case more players in a game are supported later.

#define MIN_MAXPLAYERS 32

//
// killough 5/15/98: add forced loadgames, which allow user to override checks
//




//
// Update the strings displayed in the load-save menu.
//


// killough 3/16/98: add slot info
// killough 5/15/98: add command-line




//
// G_SaveGame
// Called by the menu task.
// Description is a 24 byte text string
//











// killough 3/1/98: function to reload all the default parameter
// settings before a new game begins





//
// G_InitNew
// Can be called by the startup code or the menu task,
// consoleplayer, displayplayer, playeringame[] should be set.
//

void G_InitNew(skill_t skill, int episode, int map)
{
    if (skill > sk_nightmare)
        skill = sk_nightmare;

    if (episode < 1)
        episode = 1;

    if (_g->gamemode == retail)
    {
        if (episode > 4)
            episode = 4;
    }
    else
        if (_g->gamemode == shareware)
        {
            if (episode > 1)
                episode = 1; // only start episode 1 on shareware
        }
        else
            if (episode > 3)
                episode = 3;

    if (map < 1)
        map = 1;
    if (map > 9 && _g->gamemode != commercial)
        map = 9;

    M_ClearRandom();

    _g->respawnmonsters = skill == sk_nightmare;

    _g->player.playerstate = PST_REBORN;

    _g->usergame = true;                // will be set false if a demo
    _g->automapmode &= ~am_active;
    _g->gameepisode = episode;
    _g->gamemap = map;
    _g->gameskill = skill;

    _g->totalleveltimes = 0; // cph

    G_DoLoadLevel ();
}

//
// DEMO RECORDING
//

#define DEMOMARKER    0x80

void G_ReadDemoTiccmd (ticcmd_t* cmd)
{
    unsigned char at; // e6y: tasdoom stuff

    if (*_g->demo_p == DEMOMARKER)
        G_CheckDemoStatus();      // end of demo data stream
    else if (_g->demoplayback && _g->demo_p + (_g->longtics?5:4) > _g->demobuffer + _g->demolength)
    {
        lprintf("G_ReadDemoTiccmd: missing DEMOMARKER\n");
        G_CheckDemoStatus();
    }
    else
    {
        cmd->forwardmove = ((signed char)*_g->demo_p++);
        cmd->sidemove = ((signed char)*_g->demo_p++);
        if (!_g->longtics) {
            cmd->angleturn = ((unsigned char)(at = *_g->demo_p++))<<8;
        } else {
            unsigned int lowbyte = (unsigned char)*_g->demo_p++;
            cmd->angleturn = (((signed int)(*_g->demo_p++))<<8) + lowbyte;
        }
        cmd->buttons = (unsigned char)*_g->demo_p++;
    }
}


/* Same, but read instead of write
 * cph - const byte*'s
 */

const byte *G_ReadOptions(const byte *demo_p)
{
    const byte *target = demo_p + GAME_OPTION_SIZE;

    return target;
}

//
// G_PlayDemo
//

static const char *defdemoname;

void G_DeferedPlayDemo (const char* name)
{
    defdemoname = name;
    _g->gameaction = ga_playdemo;
}

static int demolumpnum = -1;

//e6y: Check for overrun
static bool CheckForOverrun(const byte *start_p, const byte *current_p, size_t maxsize, size_t size, bool failonerror)
{
    size_t pos = current_p - start_p;
    if (pos + size > maxsize)
    {
        if (failonerror)
            I_Error("G_ReadDemoHeader: wrong demo header\n");
        else
            return true;
    }
    return false;
}

static const byte* G_ReadDemoHeader(const byte *demo_p, size_t size, bool failonerror)
{
    skill_t skill;
    int episode, map;

    // e6y
    // The local variable should be used instead of demobuffer,
    // because demobuffer can be uninitialized
    const byte *header_p = demo_p;

    _g->basetic = _g->gametic;  // killough 9/29/98

    // killough 2/22/98, 2/28/98: autodetect old demos and act accordingly.
    // Old demos turn on demo_compatibility => compatibility; new demos load
    // compatibility flag, and other flags as well, as a part of the demo.

    //e6y: check for overrun
    if (CheckForOverrun(header_p, demo_p, size, 1, failonerror))
        return NULL;

    _g->demover = *demo_p++;
    _g->longtics = 0;

    // e6y
    // Handling of unrecognized demo formats
    // Versions up to 1.2 use a 7-byte header - first byte is a skill level.
    // Versions after 1.2 use a 13-byte header - first byte is a demoversion.
    // BOOM's demoversion starts from 200
    if (!((_g->demover >=   0  && _g->demover <=   4) ||
          (_g->demover >= 104  && _g->demover <= 111) ||
          (_g->demover >= 200  && _g->demover <= 214)))
    {
        I_Error("G_ReadDemoHeader: Unknown demo format %d.", _g->demover);
    }

    if (_g->demover < 200)     // Autodetect old demos
    {
        if (_g->demover >= 111) _g->longtics = 1;

        // killough 3/2/98: force these variables to be 0 in demo_compatibility

        // killough 3/6/98: rearrange to fix savegame bugs (moved fastparm,
        // respawnparm, nomonsters flags to G_LoadOptions()/G_SaveOptions())

        if ((skill=_g->demover) >= 100)         // For demos from versions >= 1.4
        {
            //e6y: check for overrun
            if (CheckForOverrun(header_p, demo_p, size, 8, failonerror))
                return NULL;

            skill = *demo_p++;
            episode = *demo_p++;
            map = *demo_p++;
            demo_p++;
            demo_p++;
            demo_p++;
            demo_p++;
            demo_p++;
        }
        else
        {
            //e6y: check for overrun
            if (CheckForOverrun(header_p, demo_p, size, 2, failonerror))
                return NULL;

            episode = *demo_p++;
            map = *demo_p++;
        }

    }
    else    // new versions of demos
    {
        demo_p += 6;               // skip signature;
        switch (_g->demover) {
        case 200: /* BOOM */
        case 201:
            //e6y: check for overrun
            if (CheckForOverrun(header_p, demo_p, size, 1, failonerror))
                return NULL;
            break;
        case 202:
            //e6y: check for overrun
            if (CheckForOverrun(header_p, demo_p, size, 1, failonerror))
                return NULL;

            break;
        case 203:
            /* LxDoom or MBF - determine from signature
     * cph - load compatibility level */
            switch (*(header_p + 2)) {
            case 'B': /* LxDoom */
                /* cph - DEMOSYNC - LxDoom demos recorded in compatibility modes support dropped */
                break;
            case 'M':
                demo_p++;
                break;
            }
            break;
        case 210:
            demo_p++;
            break;
        case 211:
            demo_p++;
            break;
        case 212:
            demo_p++;
            break;
        case 213:
            demo_p++;
            break;
        case 214:
            _g->longtics = 1;
            demo_p++;
            break;
        }
        //e6y: check for overrun
        if (CheckForOverrun(header_p, demo_p, size, 5, failonerror))
            return NULL;

        skill = *demo_p++;
        episode = *demo_p++;
        map = *demo_p++;
        demo_p++;
        demo_p++;

        //e6y: check for overrun
        if (CheckForOverrun(header_p, demo_p, size, GAME_OPTION_SIZE, failonerror))
            return NULL;

        demo_p = G_ReadOptions(demo_p);  // killough 3/1/98: Read game options

        if (_g->demover == 200)              // killough 6/3/98: partially fix v2.00 demos
            demo_p += 256-GAME_OPTION_SIZE;
    }

    //e6y: check for overrun
    if (CheckForOverrun(header_p, demo_p, size, MAXPLAYERS, failonerror))
        return NULL;

    _g->playeringame = *demo_p++;
    demo_p += MIN_MAXPLAYERS - MAXPLAYERS;


    if (_g->gameaction != ga_loadgame) { /* killough 12/98: support -loadgame */
        G_InitNew(skill, episode, map);
    }

    _g->player.cheats = 0;

    return demo_p;
}

void G_DoPlayDemo(void)
{
    demolumpnum = W_GetNumForName(defdemoname);
    if (_g->demobuffer) Z_Free((void *)(uintptr_t)_g->demobuffer);
    _g->demobuffer = W_Fija(demolumpnum, PU_STATIC);
    _g->demolength = W_LumpLength(demolumpnum);

    _g->demo_p = G_ReadDemoHeader(_g->demobuffer, _g->demolength, true);

    _g->gameaction = ga_nothing;
    _g->usergame = false;

    _g->demoplayback = true;

    
}

/* G_CheckDemoStatus
 *
 * Called after a death or level completion to allow demos to be cleaned up
 * Returns true if a new demo loop action will take place
 */
bool G_CheckDemoStatus (void)
{
    if (!_g->demoplayback) return false;
    _g->demoplayback = false;
    _g->demobuffer = 0;
    G_ReloadDefaults();
    _g->demo_p = 0;
    _g->player.playerstate = PST_LIVE;
    G_DeferedPlayDemo(defdemoname[4] == '1' ? "DEMO2" : defdemoname[4] == '2' ? "DEMO3" : "DEMO1");
    return true;
}

void G_ReloadDefaults(void)
{
    _g->demoplayback = false; _g->singledemo = false; _g->longtics = 0; _g->demover = 214;
}
