// util.h - TWC viz-plugins\common\util.h (PDB source list of I2Scroller and I2DataPointDesign,
// MD5 F497E33B646C92AD693933CDB92459AF). Header-only; PDB lines 7-18.
#pragma once

#include <evCommon.h>
#include <evObjects.h>

class Util
{
public:
    // 0x100015E0 (I2DataPointDesign) [I2Scroller 0x100014C0]
    // Rebuilds the geometry of cont's whole subtree now, depth first (children before the
    // container itself); with walkNext also every following sibling and its subtree.
    static void RebuildNow(CONTAINER& cont, bool walkNext)
    {
        if (!cont.valid())
            return;

        CONTAINER child;
        child = cont;
        child.level_down_2();
        RebuildNow(child, true);

        if (walkNext)
        {
            CONTAINER next;
            next = cont;
            next.next();
            RebuildNow(next, true);
        }

        GEOMETRY geom;
        if (cont.get_geometry(geom) && geom.valid())
            geom.rebuild_now();
    }
};
