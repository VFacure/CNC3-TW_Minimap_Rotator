# Changelog

## 1.2

- Fixes 1.1 switching itself off in the running game ("missing .text, .rdata or .data") even on 1.9 and 1.10: its
  memory check expected each part of the game to be one block of memory, which is only true before the game starts.
- Works on every Tiberium Wars build: 1.0 to 1.9, the Steam and retail copy-protected 1.9, and the 2025 update (1.10).

## 1.1

- Works on the 2025 update of Tiberium Wars (1.10, the default on Steam and the EA app) as well as on 1.9.
- Every engine site is found by its instructions wherever the build puts it, instead of at fixed 1.9 addresses.
- On an engine build where a site is not found, rotation stays off, input keeps working, and the log names the site.

## 1.0.3

- The camera-angle guard re-validates its pointers every 30 frames instead of every frame (performance).

## 1.0.2

- No executable hash requirement: the 4 GB patch and header changes no longer disable rotation.
