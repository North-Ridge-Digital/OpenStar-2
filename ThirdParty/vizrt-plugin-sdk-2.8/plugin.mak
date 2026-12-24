##==============================================================================##
##                                                                              ##
## Copyright 1998-99, PEAK software technologies GmbH                           ##
## All Rights Reserved.                                                         ##
##                                                                              ##
## This is PROPRIETARY SOURCE CODE of PEAK software technologies GmbH;          ##
## the contents of this file may not be disclosed to third parties, copied or   ##
## duplicated in any form, in whole or in part, without the prior written       ##
## permission of PEAK software technologies GmbH                                ##
##                                                                              ##
##==============================================================================##

INSTALL_DIR  = ..

##------------------------------------------------------------------------------##
##    This makefile was designed for use with Microsoft Visual C++ 5.0/6.0.     ##
##    To start the building-process run      NMAKE.EXE -f PLUGIN.MAK            ##
##    To remove all recompileable files use  NMAKE.EXE -f PLUGIN.MAK CLEAN      ##
##------------------------------------------------------------------------------##


## CAUTION:
## --------
## This Makefile is only applicable if each PLUGIN consists 
## out of one .cc or .cpp or .c file (and not more) and therefore only 
## works correctly under this circumstances.
##
## There is no need to enter the filename of a new plugin, as 
## each .cc or .cpp or .c file in the working directory is compiled into a 
## seperate shared library .so file, where each .so file has the same 
## filename as its source file.
##
## If this policy is not applicable in your special case,
## feel free to extend or rewrite this Makefile to your
## convenience.


##------------------------------------------------------------------------------##
## Compiler settings...                                                         ##
##------------------------------------------------------------------------------##

DEFCOMMON  = -D_WINNT -D_BOOL            # pre-processor defines
CPPFLAGS   = $(CPPFLAGS) -TP -GD -LD -ML # C++ flags
CFLAGS     = $(CFLAGS) -TC -GD -LD -ML   # C flags
INCLUDE_DIR= -I.                         # include path
LIBRARY    =

!ifdef DEBUG
DEBUGFLAGS = -D_DEBUG -Z7 -LDd -Yd
!endif

##------------------------------------------------------------------------------##
## Linker settings...                                                           ##
##------------------------------------------------------------------------------##

LIBRARY    = -link evPluginLib.lib Everest.lib -NODEFAULTLIB:LIBCMT.LIB

##------------------------------------------------------------------------------##
## If you use (non-standard) file extensions, you need to add them to SUFFIXES  ##
##------------------------------------------------------------------------------##
.SUFFIXES:	.cc

##------------------------------------------------------------------------------##
## If you want additional sourcefiles to be compiled and linked into *.EVP's,   ##
## you should add them to 'TARGET' ...                                          ##
## Note: extensions must be set to "EVP" (=everest-plugin), otherwise everest   ##
## will not recognice them!                                                     ##
##------------------------------------------------------------------------------##

TARGET = AutoRot.evp  Advanced_Counter.evp Circle.evp   Cogwheel.evp \
	 Cone.evp   Cube.evp   Cylinder.evp Rectangle.evp Sphere.evp Spring.evp \
         Torus.evp    Wall.evp      Graph.evp  Fade_Rectangle.evp \
	 Temo.evp     Counter.evp   Magnify.evp Parlament.evp	\
	 Colorize.evp Icosahedron.evp \
	 Demo1.evp     Demo2.evp  Demo3.evp  Demo4.evp   \
	 # <<< add your files here <<<



##------------------------------------------------------------------------------##
## Inference rules ...                                                          ##
##------------------------------------------------------------------------------##

TRACEFILT = -implib:$$TMP$$.lib | grep -v "Creating library "


all: $(TARGET)
	@echo PLUGIN building done.

.cc.evp:
	@$(CPP) -nologo $(DEBUGFLAGS) $(DEFCOMMON) $(CPPFLAGS) $(INCLUDE_DIR) -Fe$@ $< $(LIBRARY) $(TRACEFILT)
	@copy $@ $(INSTALL_DIR) > nul
	@del $$TMP$$.lib $$TMP$$.exp > nul

.cpp.evp:
	$(CPP) -nologo $(DEBUGFLAGS) $(DEFCOMMON) $(CPPFLAGS) $(INCLUDE_DIR) -Fe$@ $< $(LIBRARY) $(TRACEFILT)
	@copy $@ $(INSTALL_DIR) > nul
	@del $$TMP$$.lib $$TMP$$.exp > nul

.c.evp:
	$(CC) -nologo $(DEBUGFLAGS) $(DEFCOMMON) $(CFLAGS) $(INCLUDE_DIR) -Fe$@ $< $(LIBRARY) $(TRACEFILT)
	@copy $@ $(INSTALL_DIR) > nul
	@del $$TMP$$.lib $$TMP$$.exp > nul

##------------------------------------------------------------------------------##
## directory cleanup ...                                                        ##
## (delete all recompilable files)                                              ##
##------------------------------------------------------------------------------##

clean:
	@del *.obj
	@del *.evp
	@echo PLUGIN recompilable files deleted.
