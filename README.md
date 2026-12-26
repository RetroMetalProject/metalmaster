# MetalMaster

MetalMaster is a Sega Master System emulator for the Raspberry Pi 3, 4 and 5, part of Retro Metal Project. It runs bare metal, without Linux, on
the Circle library, with HDMI or composite video. It runs as one of the apps of a RETROMETAL card, whose
[launcher](https://github.com/RetroMetalProject/launcher) installs and updates it from the project's signed
[catalog](https://github.com/RetroMetalProject/catalog). Your games (`.sms`) go anywhere on the card. Master System is a trademark of Sega; MetalMaster is not affiliated with Sega.

This is the source of MetalMaster 0.5.0.2 beta (build `cbab8f66`, shown in its ABOUT).

MetalMaster is free software under the GNU General Public License, version 3 or (at your option) any later version
(`COPYING`). The parts that are other people's, and their licences, are listed in `LICENSES.md`; `NOTICE` dates our
changes to their code.

## Building

On Linux, with:

- the Arm GNU Toolchain 15.2.Rel1 for `aarch64-none-elf` (from developer.arm.com), in
  `~/opt/arm-gnu-toolchain-15.2.rel1-x86_64-aarch64-none-elf` or wherever `TOOLCHAIN` says;
- `make`, `patch` and `python3`;
- the submodules in `third_party/`: circle-stdlib, Circle, circle-newlib and Circle's hostap, unmodified forks of
  those projects at the commits `third_party.txt` names. In a clone:

```
git submodule update --init --depth 1
```

Then:

```
./build.sh
python3 release.py
```

`build.sh` leaves in `out/` the three kernels, `kernel8.img` for the Raspberry Pi 3 Model B and B+, `kernel8-rpi4.img`
for the Raspberry Pi 4 Model B and 400 and `kernel_2712.img` for the Raspberry Pi 5, and `armstub8-rpi4.bin`, the
Pi 4's start code (Circle's `boot/armstub`). `release.py` packs them into `out/release/`, one zip for every model as
the catalog offers it (MetalMaster's folder on a RETROMETAL card, `APPS/sms/`), with `SHA256SUMS`.

**Releases:** GitHub Actions builds each tag, `v<version>` (this one `v0.5.0.2-beta`), in these steps and publishes the
zip. Built with the same toolchain, in any folder without spaces in its path, the kernels are byte-identical to the
release's.

## What is where

- `apps/sms/`: MetalMaster itself: the machine (`machine/`: the glue to SMS Plus, the FM and PSG chips) and its third-party cores (`third_party/`);
- `components/emu_platform/`: the platform under it, shared with the other emulators: the screens and menus
  (`emu_outer.cpp`), FILES (`emu_files.cpp`), video, sound, input, the card;
- `components/filecmd/`: File Commander;
- the other `components/rm*/`: the link, the card's files and images, settings, input, video modes, sound, drawing, the
  network and its file server (`rmnetui/`; its browser page in `rmnetui/web/`, made into a header by `tools/web2c.py`);
- `mk/`: the make fragments; `patches/circle/`: our changes to Circle's files, applied to copies by `build.sh`
  (`NOTICE` dates them).

## Credits

MetalMaster stands on other people's work. Thank you.

### The emulation

- SMS Plus, by Charles MacDonald: the Master System emulator at its heart, as
  [retro-go](https://github.com/ducalex/retro-go) (Alex Duchesne and its contributors) carries it.
- [z80emu](https://github.com/anotherlin/z80emu), by Lin Ke-Fong: the Z80.
- [emu2413](https://github.com/digital-sound-antiques/emu2413), by Mitsutaka Okazaki: the FM sound chip (YM2413).
- [emu76489](https://github.com/digital-sound-antiques/emu76489), by Mitsutaka Okazaki: the sound chip (SN76489).

### The platform

- [Circle](https://github.com/rsta2/circle), by Rene Stange: the bare-metal C++ environment for the Raspberry Pi it is
  built on, with ChaN's FatFs, the Pi 4's start code (Raspberry Pi Ltd and Stephen Warren) and the Wi-Fi driver ported
  from Plan 9.
- [circle-stdlib](https://github.com/smuehlst/circle-stdlib), by Stephan Mühlstrasser, with
  [newlib for Circle](https://github.com/smuehlst/circle-newlib): the C and C++ standard libraries.
- [hostap](https://github.com/rsta2/hostap), Circle's fork of Jouni Malinen's hostapd / wpa_supplicant: Wi-Fi.
- [Terminus](https://terminus-font.sourceforge.net), by Dimitar Zhekov, as Debian's console-setup ships it: the fonts
  on screen and on the file server's page.
- [QR Code generator](https://github.com/nayuki/QR-Code-generator), by Project Nayuki: the file server's QR code.
- The [Raspberry Pi firmware](https://github.com/raspberrypi/firmware) and its device trees (built from
  [Raspberry Pi's Linux](https://github.com/raspberrypi/linux)), by Raspberry Pi Ltd, which the release's zip carries.

## About this repository

This is the source code of MetalMaster, published with each release. Everything needed to build it is here. It is a personal project, and its development doesn't happen here.

- **Bug reports** are welcome in the issues. Please include the version, your Raspberry Pi model, the video output (HDMI or composite), the steps to reproduce the problem, what you expected and what happened. I may fix it later, or not at all, and I can't always answer.
- **Suggestions** are welcome too, but they are not a commitment.
- **Code contributions:** I can't accept pull requests or patches. Reviewing, testing and maintaining other people's code properly takes more time than I have. Thank you for your interest.
- **Plans:** there is no public roadmap, and there are no dates.
- **Games and ROMs:** please don't ask for them or share them in the issues.
- **Modified versions:** the GPL lets you modify and share the code, as long as you share your source too. If you publish one, please give it another name, make clear that it isn't the official version, and take care of its support. Some parts have their own terms: see [LICENSES.md](LICENSES.md).
