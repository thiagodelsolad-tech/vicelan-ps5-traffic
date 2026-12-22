# ViceLAN PS5 Traffic (v8)

A modified version of **ViceLAN 0.4.0** (GPL-3.0) for private LAN sessions between one PC and one PS5. The PS5 owns the traffic and the PC copies it.

Unofficial. Not affiliated with the makers of the game, VODKA or ViceLAN.

## Features
- Up to 128 PS5 cars shown on the PC, with their model, movement and collisions on the PC, plus their paint when the PS5 sends it.
- Up to 32 PS5 pedestrians, and drivers with their real model when recognised.
- The PS5 player can ride as a passenger in the PC player's car.
- The weapon in hand is shown both ways, on foot only.

## Not supported
Traffic lights, clothing, shooting, damage, and showing PC collisions on the PS5.

## Requirements
- ViceLAN 0.4.0 already installed and working on the PC, with its PS5 menu running on the console.
- On the PS5: **Ghost town OFF** and **Shared traffic and people ON**.
- No game files, VODKA files or PS5 payloads are included here.

## Install
1. Click **Code > Download ZIP** and extract everything.
2. Close the game, VODKA and any ViceLAN server.
3. Run `Install.cmd`. It replaces one ViceLAN module and changes three VODKA settings: `traffic_density` 0%, `crowd_density` 0% and `frame_rate` 90.
4. Run `Start-Server.cmd`, then start the game and join from both devices.

`Restore-Original.cmd` puts the original module and those three settings back. While the settings are active, the city is almost empty if you play alone.

Always use the server and the module from the same version. LAN only: do not open ports on your router.

## Build
Built with Zig. The changes made to upstream are in `patch_srv.py` and `patch_asi.py`.

Server, in `source/server`:

    zig cc -target x86_64-windows-gnu -O2 -fno-sanitize=all -DWIN -ffreestanding -fno-builtin -fno-stack-protector -include imports.h -c server.c -o rel.o
    zig cc -target x86_64-windows-gnu -O2 -fno-sanitize=all -s shim.c rel.o -lws2_32 -liphlpapi -lbcrypt -o ViceLAN-PS5-Traffic-Server.exe

Module, in `source/pc-module`:

    zig cc -target x86_64-windows-gnu -shared -O2 -fno-sanitize=all -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -DWIN -nostdlib -Wl,-e,DllMain -s tick_bridge_08a.c -lkernel32 -o ViceLAN-08A-Receiver.asi

Simulated test: copy `source/tests/harness.c` into `source/pc-module`, then:

    zig cc -target x86_64-windows-gnu -O1 -fno-sanitize=all -w -DWIN harness.c -lkernel32 -o harness.exe

## Status
Tested with simulations and recorded traffic. **Version 8 has not been confirmed in a real game session yet.** Expect bugs, and back up your saves.

## Fixed in v8
- A game function that could fault while cars were being shown is no longer used.
- Some pedestrians were dropped or faced the wrong way.
- Drivers of cars taken by the player were never released.
- A car could inherit the parts and paint of an earlier car.
- Two identical cars parked side by side could be treated as one.
- The installer only worked for one Windows user.

## License
GPL-3.0, see `LICENSE`. Modified in December 2026 from ViceLAN 0.4.0.
