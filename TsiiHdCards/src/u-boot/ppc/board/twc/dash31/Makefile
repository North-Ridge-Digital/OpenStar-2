#
# board/twc/dash31/Makefile -- RECONSTRUCTED (katmai Makefile + TWC objects)
#
# Object order INFERRED from the image layout:
#   dash31.o   board code              (dec 0xfffdc404, linked late: pulled by
#                                       init_sequence references)
#   sdram.o    TSTORM2 fixed DDR2 init (dec 0xfffdcd44, right after dash31.o)
#   cmd_katmai.o  stock "bootstrap"    (dec 0xfffc2868, first after start.o:
#                                       pulled by -u __u_boot_cmd_*)
#   cmd_twc.o  TWC commands            (dec 0xfffc2e9c, right after cmd_katmai.o)
# cmd_katmai.c is used unchanged from board/amcc/katmai (TSTORM2 image is
# identical to 1.3.0-rc2; the MISTRAL image carries a modified copy, see
# docs/u-boot.md) -- copy it here before building.
#
# See file CREDITS for list of people who contributed to this
# project.
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License as
# published by the Free Software Foundation; either version 2 of
# the License, or (at your option) any later version.
#

include $(TOPDIR)/config.mk

LIB	= $(obj)lib$(BOARD).a

COBJS	= $(BOARD).o sdram.o cmd_katmai.o cmd_twc.o
SOBJS	= init.o

SRCS	:= $(SOBJS:.o=.S) $(COBJS:.o=.c)
OBJS	:= $(addprefix $(obj),$(COBJS))
SOBJS	:= $(addprefix $(obj),$(SOBJS))

$(LIB):	$(obj).depend $(OBJS) $(SOBJS)
	$(AR) $(ARFLAGS) $@ $(OBJS)

clean:
	rm -f $(SOBJS) $(OBJS)

distclean:	clean
	rm -f $(LIB) core *.bak .depend *~

#########################################################################

# defines $(obj).depend target
include $(SRCTREE)/rules.mk

sinclude $(obj).depend

#########################################################################
