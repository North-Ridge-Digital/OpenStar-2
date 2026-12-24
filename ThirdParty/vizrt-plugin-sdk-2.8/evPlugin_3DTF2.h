/*! @file
    @brief this file is part of the viz pluginlib.
 */

/* ============================================================================= *
 *                                                                               *
 *  Copyright 2006 PEAK software technologies GmbH                               *
 *  All Rights Reserved.                                                         *
 *                                                                               *
 *  This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          *
 *  the contents of this file may not be disclosed to third parties, copied or   *
 *  duplicated in any form, in whole or in part, without the prior written       *
 *  permission of PEAK software technologies GmbH                                *
 *                                                                               *
 * ============================================================================= */

/*  CAUTION: 
 *  --------
 *  This file contains no user-modifiable data
 *  Under no circumstances change anything in this file without an
 *  explicit order from an employee of PEAK software technologies GmbH
 *
 */

#if ! defined( EV_PLUGIN_3DTF2_H )
#define EV_PLUGIN_3DTF2_H

// #include "evPlugin_BASE.h"


// ---------------------------------------------------------------------
// forward decls
// ---------------------------------------------------------------------


// ---------------------------------------------------------------------
// 
// ---------------------------------------------------------------------
#ifdef _3DTF2
typedef struct _FRECT
{
    float lb_x;
    float lb_y;
    float rb_x;
    float rb_y;
    float rt_x;
    float rt_y;
    float lt_x;
    float lt_y;
} FRECT;

typedef bool (*TEXTURE_SERVER_CALLBACK)(int renderCounter);


class TEXTURE_SERVER : public BASE
{
public:

    int Clean();
    int SetCamera(int camera);
    int GetCamera(int* camera);
    int GetScene(SCENE&);
    int SetScene(SCENE&);
    int NewTile(int x, int y, int w, int h, int sx, int sy, int texture_index, TEXTURE_TILE& tile);
    int SetTileToRender(TEXTURE_TILE&);
    int GetEmptySpace(int w, int h, int* x, int* y, FRECT* tcoords, int* texture_index);
    int CheckEmptySpace(int w, int h, int num, int* texture_index);
    int SetPreRenderCallback(TEXTURE_SERVER_CALLBACK cb);
    int SetPostRenderCallback(TEXTURE_SERVER_CALLBACK cb);
    int GetTexture(int texture_index, TEXTURE& texture);
    int SetTextureSize(int w, int h);
    int GetTextureSize(int* w, int* h);
    int GetRendererSize(int* w, int* h);
    int SetFrame(int xl, int xr, int yb, int yt);
    int EnableFrame(bool enable);
    int SetNumRenderTimes(int times);
    int Dump();
    
};

class TEXTURE_TILE : public BASE
{
public:
    void local();

    int CalcTexCoords(FRECT* rect);
    int GetSize(int* x, int* y, int* w, int* h);
    int GetTexture(TEXTURE& texture);
};
#endif

#endif // EV_PLUGIN_3DTF2_H
