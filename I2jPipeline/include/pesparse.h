/* pesparse.h -- TWC fork of gst-plugins-bad 1.0.7 gst/mpegtsdemux/pesparse.h
 * (original: ../I2jGstLib/mpegtsdemux/pesparse.h).
 *
 * Reconstruction: the upstream 1.0.7 header (the fork's function set and
 * DWARF decl_lines match it, see docs/BUILD_STATUS.md) with the TWC changes
 * evidenced by DWARF.  The struct/enum bodies are NOT repeated here: they are
 * defined once, with the DWARF member layout, in TwcDwarfTypes.h (the TWC
 * additions are visible there: none; PES* types pesparse.h:34..106).
 */
/*
 * pesparse.h : MPEG PES parsing utility
 * Copyright (C) 2011 Edward Hervey <bilboed@gmail.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifndef __PES_PARSE_H__
#define __PES_PARSE_H__

#include <gst/gst.h>
#include "gstmpegdefs.h"
#include "TwcDwarfTypes.h"   /* DWARF type bodies (single definition site) */

G_BEGIN_DECLS

/* [type body: TwcDwarfTypes.h] */

G_GNUC_INTERNAL PESParsingResult mpegts_parse_pes_header (const guint8* data, gsize size,
					  PESHeader *res, gint *offset);
G_GNUC_INTERNAL void init_pes_parser (void);

G_END_DECLS
#endif /* __PES_PARSE_H__ */
