# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# sms: build with `tools/rpi build sms`. A standard-library kernel
# on components/emu_platform; the core and its glue copied from the ESP32 version (018e441).

COMPONENTS = rmlink rmfiles rmsettings rmapps rmui rmlook rmbrowse rminput rminputui rmvideo rmsound rmnet rmnetui emu_platform filecmd rmboot

include ../../mk/circle-stdlib.mk

SMSPLUS	= third_party/smsplus

OBJS	= main.o \
	  machine/sms.o machine/z80_emu.o machine/fm.o machine/psg.o \
	  $(SMSPLUS)/loadrom.o $(SMSPLUS)/memz80.o $(SMSPLUS)/pio.o $(SMSPLUS)/render.o \
	  $(SMSPLUS)/sms.o $(SMSPLUS)/state.o $(SMSPLUS)/system.o $(SMSPLUS)/tms.o $(SMSPLUS)/vdp.o \
	  $(SMSPLUS)/sound/sound.o \
	  third_party/z80emu/z80emu.o third_party/emu2413/emu2413.o third_party/emu76489/emu76489.o \
	  emu_kernel.o rmfan.o rmsplash.o rmsplashdraw.o emu_screens.o emu_states.o rmui.o rmlink.o rmsettings.o rmclock.o rmnet.o udpconnection.o rmnetui.o rmnetui_pi.o rmfileserver.o qrcodegen.o rmfiles.o rmapps.o rminput.o rmpadmap.o rmvideo.o rmsound.o usbdevicefactory.o usbgamepadxboxone.o \
	  emu_outer.o rminputui.o rminputui_pi.o emu_card.o emu_files.o rmlook.o rmlookvideo.o rmbrowse.o rmimage.o rmimagedevice.o fm.o fmscreen.o fmkeys.o fmhost.o machine/sms_outer.o

# the core's build, as the ESP32 version's: retro-go's smsplus, z80emu, the Master System (not the Game Gear)
DEFINE	+= -DRETRO_GO -DSMS_Z80_z80emu -DSMS_GG=0
EXTRAINCLUDE += -Imachine -I$(SMSPLUS) -I$(SMSPLUS)/sound -Ithird_party/z80emu -Ithird_party/emu2413 \
		-Ithird_party/emu76489 -I$(RASPMETAL)/components/emu_platform/compat

# rmnet (the cable or Wi-Fi, as the launcher) and NETWORK (rmnetui), the Wi-Fi libraries before
# circle-stdlib's own list; the DHCP fix (patches/circle/0002) through udpconnection.o
DEFINE	+= -DEMU_RMNET
EXTRALIBS = $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a \
	    $(CIRCLEHOME)/lib/sound/libsound.a

EXTRACLEAN = machine/*.o machine/*.d $(SMSPLUS)/*.o $(SMSPLUS)/*.d $(SMSPLUS)/sound/*.o $(SMSPLUS)/sound/*.d \
	     third_party/*/*.o third_party/*/*.d

include $(CIRCLEHOME)/Rules.mk
include ../../mk/circle-stdlib-end.mk

-include $(DEPS)
