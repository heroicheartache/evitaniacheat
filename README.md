# Evitania External

External Dear ImGui overlay for **Evitania Online** (Unity `6000.5.8f1`, IL2CPP, x64).

![Evitania](asset/evitania.png)

## Features

- **Status** — Process/module info, service pointers, object counts, and log output.
- **Player** — Hero info, HP/MP/attack range editing, auto-fight and auto-spells toggles, and enhancement levels. (not working anymore)
- **Inventory** — Item catalog browser, item granting (`PlayerInventoryService.GrantItem`), and stack, level, enhancement, durability, and lock editing.
- **Pets** — Pet unlocking (`PetService.UnlockPet`), stat editing (level, XP, tier, character ID, slot, lock), equipping (`PetService.ActivatePet`), and opening the pets window.
- **Enemies** — Enemy list with positions, flags, health editing, and alive/kill toggles.
- **Time** — Hourglass level, max level, unlock blocks, prestige currency/bank, time echoes, remort count, and pet egg timer (`lastPetEggUtc`) editing.
- **Settings** — Reattach to process, toggle/hide overlay, disable all tutorials (`TutorialLibrary.isEnabled` + progress completion), and hotkey reference.

## Architecture

- `include/offsets.hpp` — IL2CPP runtime offsets, `GameAssembly.dll` export RVAs, managed method RVAs, type-info RVAs, and class field offsets.
- `include/memory.hpp`, `src/memory.cpp` — Win32 process attachment, module enumeration, typed RPM/WPM helpers, IL2CPP UTF-16 string reading, and remote memory/thread helpers.
- `include/game.hpp`, `src/game.cpp` — Game state snapshot reader, direct memory writers, Zenject container resolution, and x64 remote managed method invocation (`il2cpp_thread_attach` / `il2cpp_thread_detach`).
- `include/overlay.hpp`, `src/overlay.cpp` — ImGui tab views and interactive controls.
- `src/main.cpp` — Transparent click-through Win32 overlay window, Direct3D 11 swapchain/device lifecycle, and main loop.

## Building

### MinGW-w64 (`build.bat`)

```bat
build.bat
```

Requires `g++` (MinGW-w64, C++17) on `PATH`. Outputs `EvitaniaExternal.exe`.

### CMake

```bat
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

## Usage

1. Launch **Evitania Online** and load into the game.
2. Run `EvitaniaExternal.exe` (run as Administrator if the game runs elevated).
3. Press `INSERT` to toggle the overlay menu and click-through mode, or `END` to exit.

## Notes

- All RVAs and field offsets in `include/offsets.hpp` are specific to the dumped `GameAssembly.dll` build (`6000.5.8f1`); game updates require updating those offsets.
