# SPDX-License-Identifier: MIT
# ECTO DS - Native Nintendo DSi Wavetable Synthesizer (BlocksDS)

BLOCKSDS	?= /opt/wonderful/thirdparty/blocksds/core

NAME		:= ecto_ds
GAME_TITLE	:= ECTO DS
GAME_SUBTITLE	:= Level Beat Poly Synth
GAME_AUTHOR	:= Level Beat / Rodolfo
GAME_ICON	:= icon.gif

SOURCEDIRS	:= source
INCLUDEDIRS	:= source

DEFINES		:= -DSHRUB_DSI_VERSION=\"2.0\"

# Maxmod ARM7 core for streaming audio + DSi SD support
ARM7ELF		:= $(BLOCKSDS)/sys/arm7/main_core/arm7_maxmod.elf

LIBS		:= -lnds9 -lmm9
LIBDIRS		:= $(BLOCKSDS)/libs/maxmod

# Optimize ARM9 DSP heavily (-O3) and give DTCM 8 KB for hot DSP voices/LUTs
CFLAGS		+= -O3 -Wextra
LDFLAGS		+= -Wl,--defsym=__dtcm_data_size=10240

include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
