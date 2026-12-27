# Grass Guard

Stops a crash in the grass of [Proper Shaders](https://www.patreon.com/djjr) shortly after a game is loaded.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [SA Proper Shaders](https://www.patreon.com/djjr) 12-26 by Junior_Djjr and Jéssica Natália, the build of 14 December 2026.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Grass Guard/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.GrassGuard.asi 1.0.0: stops a crash in the grass of Proper Shaders, in GTA San Andreas 1.0 US.

Proper Shaders has a list with one mesh for each grass model (a std::vector). Before it draws grass, it stores a pointer to
the list entry of each model, and adds the models that are new. When the list is full, adding moves it to other memory, and
the pointers stored before that are to freed memory. The first grass after loading a game can crash for this reason.

We make room for 113 models before the first frame is drawn, so the list stays where it is. That is 4068 bytes: from 4096
bytes on, Proper Shaders frees memory in another way than plain operator new needs.

AppRecipes.GrassGuard.log, next to the .asi, contains whether this worked.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x42B9F4` | `GRASS_MESHES` | MeshList |
| `0x53E981` | `GAME_PROCESS_CALL` | in Idle: call CGame::Process |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_grass_guard.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
