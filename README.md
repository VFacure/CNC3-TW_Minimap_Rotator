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
- **Works with your mods.** It sits beside the base game, so every mod that runs on Tiberium Wars 1.9 gets it too, with
  no `.big` file and no per-mod install.
- **Light and clean.** One small DLL. No injector, no background program, no network code, and it never changes the
  game's files on disk.

## Install

1. Close the game.
2. Download the ZIP from [Releases](https://github.com/VFacure/CNC3-TW_Minimap_Rotator/releases/latest).
3. Put `dinput8.dll` in the game's `RetailExe/1.9` folder, beside `cnc3game.dat`.
4. Start the game and hold **Alt** while you rotate the camera.

**Uninstall:** close the game and delete `dinput8.dll`. If another mod or wrapper already uses a `dinput8.dll`, don't
overwrite it: the two need a compatibility fix first.

## Compatibility

- **Tiberium Wars 1.9**, including the 4 GB (Large Address Aware) patched game.
- Works in the base game and in mods built on the 1.9 engine. Custom HUDs and other DLL wrappers may need extra support.
- If it doesn't recognise your game's engine, it simply stays off and the game plays normally.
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

Before installing hooks, the DLL checks the engine's in-memory camera function, radar update, view-box pointer and input call sites. These checks target the supported Tiberium Wars 1.9 layout. A different engine layout still needs matching hook locations; identifying a file as Tiberium Wars does not make arbitrary addresses compatible. Unsupported layouts keep DirectInput forwarding and leave rotation disabled.

It loads from the base game and does not need to be added to each mod. Custom HUDs and other DLL wrappers may need additional support. Download checksums remain available for verifying release files; they do not control runtime activation.

### Performance note (1.0.3)

The camera-angle guard used to ask Windows whether four game pointers were readable on every frame, which is slow on the game's very large memory regions. It now re-validates every 30 frames and immediately whenever a pointer value changes, a check fails or the hook rebinds. Rotation behaviour is unchanged.

### Build

On Windows, install [Zig 0.13.0](https://ziglang.org/download/0.13.0/) and run:

```powershell
.\build.ps1 -ZigPath C:\Tools\zig\zig.exe
.\test.ps1 -ZigPath C:\Tools\zig\zig.exe -SkipBuild
.\package.ps1 -ZigPath C:\Tools\zig\zig.exe -SkipBuild
```

The DLL is written to `build/dinput8.dll`; the release ZIP goes to `dist/`. The tests run outside the game, including a Direct3D 9 rendering check.

Project code is [MIT licensed](LICENSE). Vendored [MinHook 1.3.4](https://github.com/TsudaKageyu/minhook/tree/c3fcafdc10146beb5919319d0683e44e3c30d537) retains its BSD licenses in [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
