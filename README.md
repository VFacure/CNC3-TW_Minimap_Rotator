# Minimap Rotator for C&C 3: Tiberium Wars

**Your camera turns. Now your minimap turns with it.**

Swing the camera round to flank a Nod base, and the radar stays the same old north-up square. With Minimap Rotator,
hold **Alt** and the minimap rotates with your view, so what is on your left on the battlefield is on the left of the
radar too.

<!-- Screenshot: the minimap rotated with the camera, mid-battle. -->

## What you get

- **A minimap that follows the camera.** Hold Alt and terrain, fog of war, unit icons and the camera box all rotate
  together.
- **Clicks still land where you aim.** Click the rotated minimap and the camera goes exactly where you clicked.
- **Nothing squashed.** The scale stays fixed, and rectangular maps fill the whole minimap window.
- **Works with your mods.** It sits beside the base game, so every mod that runs on that game version gets it too,
  with no `.big` file and no per-mod install.
- **Light and clean.** One small DLL. No injector, no background program, no network code, and it never changes the
  game's files on disk.

## Install

1. Close the game.
2. Download the ZIP from [Releases](https://github.com/VFacure/CNC3-TW_Minimap_Rotator/releases/latest).
3. Put `dinput8.dll` beside `cnc3game.dat` in the game's `RetailExe` folder for the version you play: `RetailExe/1.10`
   for the base game on Steam or the EA app (the 2025 update), `RetailExe/1.9` for mods made for 1.9. Put a copy in
   each version folder you use to have it everywhere.
4. Start the game and hold **Alt** while you rotate the camera.

**Uninstall:** close the game and delete `dinput8.dll`. If another mod or wrapper already uses a `dinput8.dll`, don't
overwrite it: the two need a compatibility fix first.

## Compatibility

- **Every Tiberium Wars version, 1.0 to 1.9** (retail, The First Decade, Origin, Steam, with or without the original
  copy protection) and the **2025 update, 1.10** (Steam, EA app), including the 4 GB (Large Address Aware) patched game.
  No exact game file is required.
- Works in the base game and in mods. Custom HUDs and other DLL wrappers may need extra support.
- If it doesn't recognise your game's engine, it simply stays off, the game plays normally, and `MinimapRotator.log`
  says why.
- Playing **Kane's Wrath**? Get [Minimap Rotator for Kane's Wrath](https://github.com/VFacure/CNC3-KW_Minimap_Rotator).
- Goes well with [Zoom Limit Remover](https://github.com/VFacure/CNC3-TW_Zoom_LimitRemover): pull the camera out and
  spin the map.

## Credits

- Hooks by [MinHook](https://github.com/TsudaKageyu/minhook) (Tsuda Kageyu, BSD licence).
- Command & Conquer 3 is a trademark of Electronic Arts. This mod is not affiliated with or endorsed by EA.

---

## For modders / building from source

### What the DLL does

The game loads this DLL as a DirectInput proxy. It forwards DirectInput calls to the original Windows library, reads the camera orientation, rotates the finished Direct3D 9 minimap image, and reverses that rotation for mouse input.

MinHook installs hooks inside the game process. It does not patch the executable or mod archives on disk, run a background service, or request administrator access. Its only runtime file output is `MinimapRotator.log` beside the DLL. The mod contains no network or telemetry code.

The DLL is unsigned. Source, build scripts and SHA-256 checksums are provided so the release can be inspected and checked.

### Engine detection

Recognizes the x86 Tiberium Wars engine (`cnc3game.dat` or `cnc3game.exe`) without an executable SHA-256 allowlist. The 4 GB / Large Address Aware patch and changes to PE timestamps or checksums no longer disable rotation.

Before installing hooks, the DLL finds every engine site it uses by its instructions (`source/sites.c`), not by fixed addresses: the camera projection helper and its two globals, the radar update, the view-box renderer and its vtable slot, the click-coordinate parser and its six call sites, the radar gadget's vtable, and the APT getter and setter. Each signature comes from 1.9, with the bytes of moved addresses and call targets wildcarded, and must match exactly once. Every Tiberium Wars build holds the same code at a different address (the helper is at RVA `0xa5f8f` on 1.9 and `0x46a596` on 1.10); every build from 1.0 to 1.10 resolves, the copy-protected executables included. Every memory check walks all the memory regions a range spans: in a running game a section is many regions (written `.data` pages become private, and other hook DLLs re-protect code pages), and version 1.1, which expected one region per section, switched itself off in the game although its tests passed. If any site is missing or ambiguous, nothing is hooked, DirectInput keeps forwarding, and the log names the site.

It loads from the base game and does not need to be added to each mod. Custom HUDs and other DLL wrappers may need additional support. Download checksums remain available for verifying release files; they do not control runtime activation.

### Performance note (1.0.3)

The camera-angle guard used to ask Windows whether four game pointers were readable on every frame, which is slow on the game's very large memory regions. It now re-validates every 30 frames and immediately whenever a pointer value changes, a check fails or the hook rebinds. Rotation behaviour is unchanged.

### Build

On Windows, install [Zig 0.13.0](https://ziglang.org/download/0.13.0/) and run:

```powershell
.\build.ps1 -ZigPath C:\Tools\zig\zig.exe
.\test.ps1 -ZigPath C:\Tools\zig\zig.exe -SkipBuild -GameExecutable C:\Games\CNC3\RetailExe\1.9\cnc3game.dat,C:\Games\CNC3\RetailExe\1.10\cnc3game.dat
.\package.ps1 -ZigPath C:\Tools\zig\zig.exe -SkipBuild
```

The DLL is written to `build/dinput8.dll`; the release ZIP goes to `dist/`. The tests run outside the game, including a Direct3D 9 rendering check. With `-GameExecutable`, the engine-site test reads each given engine file (it never runs it) and checks that every site resolves, both freshly mapped and in the state a running game is in.

Project code is [MIT licensed](LICENSE). Vendored [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/c3fcafdc10146beb5919319d0683e44e3c30d537) retains its BSD licenses in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
