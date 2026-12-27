# Grass Guard

Fixes a crash in the grass of [SA Proper Shaders](https://www.patreon.com/djjr) that can happen shortly after you load a game.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália, the build of 14 December 2026.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.GrassGuard.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Grass Guard`, and copy `AppRecipes.GrassGuard.asi` into it.
4. Start the game. Then open `AppRecipes.GrassGuard.log`, which is in the same folder. The line `1.0.0 on: room for 113 grass models.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** [Proper Shaders](https://www.patreon.com/djjr) has a list with one entry for each grass model (a `std::vector`). Before grass is drawn, a pointer to the entry of each model is stored, and new models are added to the list. When the list is full, adding one moves the list to other memory. The pointers from before then lead to freed memory, and the game can crash.

**The fix.** Before the first frame, we reserve space for 113 models, so the list does not have to move. 113 entries are 4068 bytes. From 4096 bytes on, [Proper Shaders](https://www.patreon.com/djjr) frees memory in a way that does not fit the block that we reserve, so we stay below that size.

We make the change only in the build of [Proper Shaders](https://www.patreon.com/djjr) that is listed above.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

### Offsets in ProperShaders.asi of 14 December 2026

The offsets count from the start of the loaded file:

| Address | Name in the source | What it is |
|---|---|---|
| `0xCEDC0` | `ADD_AND_MOVE` | the function that moves the list to a larger block |
| `0x228A40` | `OPERATOR_NEW` | operator new, with which we reserve the space |
| `0x42B9F4` | `GRASS_MESHES` | the list |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test uses the list code of your own `ProperShaders.asi`, which is loaded without running it:

    test_grass_guard.exe <ProperShaders.asi>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
