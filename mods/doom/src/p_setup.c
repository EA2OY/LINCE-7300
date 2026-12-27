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
 *  Do all the WAD I/O, get map description,
 *  set up initial state and misc. LUTs.
 *
 *-----------------------------------------------------------------------------*/


#include "m_bbox.h"
#include "w_wad.h"
#include "r_main.h"
#include "r_things.h"
#include "p_map.h"
#include "p_setup.h"
#include "p_spec.h"
#include "p_tick.h"
#include "p_enemy.h"
#include "s_sound.h"
#include "lprintf.h" //jff 10/6/98 for debug outputs

#include "global_data.h"

//
// P_LoadSegs
//
// killough 5/3/98: reformatted, cleaned up



//
// P_LoadSubsectors
//
// killough 5/3/98: reformatted, cleaned up



//
// P_LoadSectors
//
// killough 5/3/98: reformatted, cleaned up

/* EA2OY: del formato original del WAD al que usa el motor */
static void P_Lineas(int l)
{
    const mapvertex_t *const v = W_CacheLumpNum(l + ML_VERTEXES);
    const maplinedef_t *ld = W_CacheLumpNum(l + ML_LINEDEFS);
    if (!v || !ld) I_Error("MEM");
    const int n = _g->numlines = W_LumpLength(l + ML_LINEDEFS) / (int)sizeof *ld;
    line_t *const li = Z_Malloc(n * (int)sizeof *li, PU_LEVEL, 0);
    _g->lines = li;
    _g->linedata = Z_Calloc((size_t)n, sizeof(linedata_t), PU_LEVEL, 0);
    for (int i = 0; i < n; i++, ld++) {
        line_t *const q = li + i;
        const mapvertex_t a = v[ld->v1], b = v[ld->v2];
        q->v1 = (segvertex_t){ a.x, a.y }; q->v2 = (segvertex_t){ b.x, b.y };
        q->dx = (short)(b.x - a.x); q->dy = (short)(b.y - a.y);
        q->bbox[BOXLEFT] = MIN(a.x, b.x); q->bbox[BOXRIGHT] = MAX(a.x, b.x); q->bbox[BOXBOTTOM] = MIN(a.y, b.y); q->bbox[BOXTOP] = MAX(a.y, b.y);
        q->sidenum[0] = ld->sidenum[0]; q->sidenum[1] = ld->sidenum[1];
        q->flags = ld->flags;
        if (ld->sidenum[1] == NO_INDEX) q->flags &= (unsigned short)~ML_TWOSIDED;
        q->const_special = ld->special; q->tag = ld->tag; q->lineno = (unsigned short)i;
    }
    z_marca++;
    const mapsidedef_t *sd = W_CacheLumpNum(l + ML_SIDEDEFS);
    if (!sd) I_Error("MEM");
    _g->numsides = W_LumpLength(l + ML_SIDEDEFS) / (int)sizeof *sd;
    _g->sides = Z_Malloc(_g->numsides * (int)sizeof(side_t), PU_LEVEL, 0);
    for (int i = 0; i < _g->numsides; i++, sd++) {
        side_t *const q = _g->sides + i;
        q->textureoffset = sd->textureoffset; q->rowoffset = sd->rowoffset; q->sectornum = sd->sector;
        q->toptexture = (unsigned short)R_LoadTextureByName(sd->toptexture); q->bottomtexture = (unsigned short)R_LoadTextureByName(sd->bottomtexture); q->midtexture = (unsigned short)R_LoadTextureByName(sd->midtexture);
    }
    z_marca++;
    const mapvertex_t *const w = W_CacheLumpNum(l + ML_VERTEXES);
    const mapseg_t *ms = W_CacheLumpNum(l + ML_SEGS);
    if (!w || !ms) I_Error("MEM");
    const int ns = W_LumpLength(l + ML_SEGS) / (int)sizeof *ms;
    seg_t *sg = Z_Malloc(ns * (int)sizeof *sg, PU_LEVEL, 0);
    _g->segs = sg;
    for (int i = 0; i < ns; i++, ms++, sg++) {
        const line_t *const q = li + ms->linedef;
        const int k = ms->side & 1;
        const mapvertex_t a = w[ms->v1], b = w[ms->v2];
        sg->v1 = (segvertex_t){ a.x, a.y }; sg->v2 = (segvertex_t){ b.x, b.y };
        sg->offset = ms->offset; sg->angle = (unsigned short)ms->angle; sg->linenum = ms->linedef; sg->sidenum = q->sidenum[k];
        sg->frontsectornum = _g->sides[q->sidenum[k]].sectornum;
        sg->backsectornum = q->flags & ML_TWOSIDED && q->sidenum[k ^ 1] != NO_INDEX ? _g->sides[q->sidenum[k ^ 1]].sectornum : NO_INDEX;
    }
    z_marca++;
    _g->numsubsectors = W_LumpLength(l + ML_SSECTORS) / (int)sizeof(subsector_t);
    _g->subsectors = W_Fija(l + ML_SSECTORS, PU_LEVEL);
    numnodes = W_LumpLength(l + ML_NODES) / (int)sizeof(mapnode_t);
    nodes = W_Fija(l + ML_NODES, PU_LEVEL);
    _g->rejectmatrix = W_LumpLength(l + ML_REJECT) >= (_g->numsectors * _g->numsectors + 7) / 8 ? W_Fija(l + ML_REJECT, PU_LEVEL) : 0;
    unsigned short *const bm = (unsigned short *)(uintptr_t)W_Fija(l + ML_BLOCKMAP, PU_LEVEL);
    _g->blockmaplump = bm;
    _g->bmaporgx = (short)bm[0] * FRACUNIT; _g->bmaporgy = (short)bm[1] * FRACUNIT;
    _g->bmapwidth = bm[2]; _g->bmapheight = bm[3];
    const int nb = _g->bmapwidth * _g->bmapheight;
    _g->blockmap = bm + 4;
    for (int i = 0; i < nb; i++) if (!bm[bm[4 + i]]) bm[4 + i]++;     /* cada lista empieza con un cero que sobra */
    _g->blocklinks = Z_Calloc((size_t)nb, sizeof(*_g->blocklinks), PU_LEVEL, 0);
    /* las lineas de cada sector */
    int total = 0;
    for (int i = 0; i < n; i++) {
        const sector_t *const a = LN_FRONTSECTOR(li + i), *const b = LN_BACKSECTOR(li + i);
        ((sector_t *)(uintptr_t)a)->linecount++; total++;
        if (b && b != a) { ((sector_t *)(uintptr_t)b)->linecount++; total++; }
    }
    unsigned short *p = Z_Malloc(total * 2, PU_LEVEL, 0);
    for (int i = 0; i < _g->numsectors; i++) { sector_t *const q = _g->sectors + i; q->lines = p; p += q->linecount; q->linecount = 0; }
    for (int i = 0; i < n; i++) {
        sector_t *const a = LN_FRONTSECTOR(li + i), *const b = LN_BACKSECTOR(li + i);
        ((unsigned short *)(uintptr_t)a->lines)[a->linecount++] = (unsigned short)i;
        if (b && b != a) ((unsigned short *)(uintptr_t)b->lines)[b->linecount++] = (unsigned short)i;
    }
}

static void P_LoadSectors (int lump)
{
    const byte *data; // cph - const*
    int  i;

    _g->numsectors = W_LumpLength (lump) / sizeof(mapsector_t);
    _g->sectors = Z_Calloc (_g->numsectors,sizeof(sector_t),PU_LEVEL,0);
    _g->soundqueue = Z_Malloc (_g->numsectors * sizeof(*_g->soundqueue), PU_LEVEL, 0);
    _g->noisesector = NULL;
    data = W_CacheLumpNum (lump); // cph - wad lump handling updated

    for (i=0; i<_g->numsectors; i++)
    {
        sector_t *ss = _g->sectors + i;
        const mapsector_t *ms = (const mapsector_t *) data + i;

        ss->floorheight = SHORT(ms->floorheight)<<FRACBITS;
        ss->ceilingheight = SHORT(ms->ceilingheight)<<FRACBITS;
        ss->floorpic = R_FlatNumForName(ms->floorpic);
        ss->ceilingpic = R_FlatNumForName(ms->ceilingpic);

        ss->lightlevel = SHORT(ms->lightlevel);
        ss->special = SHORT(ms->special);
        ss->oldsecret = P_IsSecret(ss);
        ss->tag = SHORT(ms->tag);

        ss->thinglist = NULL;
    }
}


//
// P_LoadNodes
//
// killough 5/3/98: reformatted, cleaned up




/*
 * P_LoadThings
 *
 * killough 5/3/98: reformatted, cleaned up
 * cph 2001/07/07 - don't write into the lump cache, especially non-idepotent
 * changes like byte order reversals. Take a copy to edit.
 */

static void P_LoadThings (int lump)
{
    int  i, numthings = W_LumpLength (lump) / sizeof(mapthing_t);
    const mapthing_t *data = W_CacheLumpNum (lump);

    if ((!data) || (!numthings))
        I_Error("P_LoadThings: no things in level");

    _g->thingPool = Z_Calloc(numthings, sizeof(mobj_t), PU_LEVEL, NULL);
    _g->thingPoolSize = numthings;

    for(int i = 0; i < numthings; i++)
    {
        _g->thingPool[i].type = MT_NOTHING;
    }

    for (i=0; i<numthings; i++)
    {
        const mapthing_t* mt = &data[i];

        if (!P_IsDoomnumAllowed(mt->type))
            continue;

        // Do spawn all other stuff.
        P_SpawnMapThing(mt);
    }
}

//
// P_LoadLineDefs
// Also counts secret lines for intermissions.
//        ^^^
// ??? killough ???
// Does this mean secrets used to be linedef-based, rather than sector-based?
//
// killough 4/4/98: split into two functions, to allow sidedef overloading
//
// killough 5/3/98: reformatted, cleaned up



//
// P_LoadSideDefs
//
// The sidedefs stay in ROM (GbaWadUtil merges identical ones and checks
// sector numbers). Side 0 of a line with a special can be changed by
// switches and scrollers; GbaWadUtil numbers those first and they get a
// RAM copy. Must be called after P_LoadLineDefs.



//
// jff 10/6/98
// New code added to speed up calculation of internal blockmap
// Algorithm is order of nlines*(ncols+nrows) not nlines*ncols*nrows
//

#define blkshift 7               /* places to shift rel position for cell num */
#define blkmask ((1<<blkshift)-1)/* mask for rel position within cell */
#define blkmargin 0              /* size guardband around map used */
// jff 10/8/98 use guardband>0
// jff 10/12/98 0 ok with + 1 in rows,cols



//
// P_LoadBlockMap
//
// killough 3/1/98: substantially modified to work
// towards removing blockmap limit (a wad limitation)
//
// killough 3/30/98: Rewritten to remove blockmap limit,
// though current algorithm is brute-force and unoptimal.
//



//
// P_LoadReject - load the reject table, padding it if it is too short
// an underflow will be padded with zeroes, or a doom.exe z_zone header
// 
// this function incorporates e6y's RejectOverrunAddInt code:
// e6y: REJECT overrun emulation code
// It's emulated successfully if the size of overflow no more than 16 bytes.
// No more desync on teeth-32.wad\teeth-32.lmp.
// http://www.doomworld.com/vb/showthread.php?s=&threadid=35214



//
// P_LoadSectorLines
// The per-sector line lists, built by GbaWadUtil in the order P_GroupLines
// used to make them: u32 start[numsectors+1], then u16 line numbers.
// Sector i has lines[start[i] .. start[i+1]-1].
//




void P_FreeLevelData()
{
    R_ResetPlanes();

    Z_FreeTags(PU_LEVEL, PU_PURGELEVEL-1);

    Z_Free(_g->braintargets);
    _g->braintargets = NULL;
    _g->numbraintargets_alloc = _g->numbraintargets = 0;
}

//
// P_SetupLevel
//
// killough 5/3/98: reformatted, cleaned up

void P_SetupLevel(int episode, int map)
{
    int   i;
    char  lumpname[9];
    int   lumpnum;

    _g->totalkills =_g->totalitems = _g->totalsecret = 0;
    _g->wminfo.partime = 180;

    for (i=0; i<MAXPLAYERS; i++)
        _g->player.killcount = _g->player.secretcount = _g->player.itemcount = 0;

    // Initial height of PointOfView will be set by player think.
    _g->player.viewz = 1;

    // Make sure all sounds are stopped before Z_FreeTags.
    S_Start();

    P_FreeLevelData();

    //Load the sky texture.

    if (_g->rejectlump != -1)
    { // cph - unlock the reject table
        _g->rejectlump = -1;
    }

    P_InitThinkers();

    // if working with a devlopment map, reload it
    //    W_Reload ();     killough 1/31/98: W_Reload obsolete

    // find map name
    if (_g->gamemode == commercial)
    {
        lsnprintf(lumpname, sizeof(lumpname), "MAP%.2d", map);          // killough 1/24/98: simplify
    }
    else
    {
        lsnprintf(lumpname, sizeof(lumpname), "E%dM%d", episode, map);  // killough 1/24/98: simplify
    }

    lumpnum = W_GetNumForName(lumpname);

    _g->leveltime = 0;

    z_marca++;
    P_LoadSectors(lumpnum+ML_SECTORS);
    P_Lineas(lumpnum);
    z_marca++;

    // Note: you don't need to clear player queue slots --
    // a much simpler fix is in g_game.c -- killough 10/98

    /* cph - reset all multiplayer starts */
    memset(_g->playerstarts,0,sizeof(_g->playerstarts));

    for (i = 0; i < MAXPLAYERS; i++)
        _g->player.mo = NULL;

    P_MapStart();

    P_LoadThings(lumpnum+ML_THINGS);

    {
        if (_g->playeringame && !_g->player.mo)
            I_Error("P_SetupLevel: missing player %d start\n", i+1);
    }

    // killough 3/26/98: Spawn icon landings:
    if (_g->gamemode==commercial)
        P_SpawnBrainTargets();

    // set up world state
    P_SpawnSpecials();

    P_MapEnd();

}

//
// P_Init
//
void P_Init (void)
{
    lprintf("P_InitSwitchList");
    P_InitSwitchList();

    lprintf("P_InitPicAnims");
    P_InitPicAnims();

    
    R_InitSprites(sprnames);
}
