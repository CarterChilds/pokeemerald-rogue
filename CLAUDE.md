# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A GBA ROM hack: **pokeemerald-rogue** (Pokabbie's fork), a doubles-format roguelike layered on top of a decompilation chain:

```
pret/pokeemerald  →  rh-hideout/pokeemerald-expansion  →  Pokabbie/pokeemerald-rogue  →  CarterChilds/pokeemerald-rogue (this fork)
```

So the codebase is the full Emerald C decomp + the expansion battle/species engine (Gen 1–9) + a Rogue gameplay layer on top. Most C in `src/` and `include/` is upstream decomp/expansion code; the Rogue-specific code lives in the `src/rogue_*.c` / `include/rogue_*.h` files (see Architecture).

The end goal of this fork is a doubles-format roguelike using the **Pokémon Champions** roster (Regulation M-A): trim the species list to that roster (`P_FAMILY_*` in `include/config/species_enabled.h`), force doubles battles, and tune the procedural team-builder/AI for it.

## Git & upstream

- `origin` → `CarterChilds/pokeemerald-rogue` (this fork — push work here).
- `upstream` → `Pokabbie/pokeemerald-rogue` (read-only; pull Pokabbie's updates from here).
- Work lives on **`main`**, based on the stable **`EX-v2.1`** release tag (not the moving `expansion-dev` HEAD).
- Pull upstream updates with `git fetch upstream` then merge the desired tag/branch (e.g. `git merge upstream/EX-v2.1`) into `main`, then rebuild.
- The initial `macOS build fixes` commit is self-contained and could be PR'd back to upstream.

## Build & test

This project builds with the **modern** toolchain (devkitARM, no agbcc). On this machine devkitPro is at `/opt/devkitpro`.

```bash
# Standard build (debug). Output ROM: pokeemerald.gba in repo root.
make modern -j$(sysctl -n hw.ncpu)

# Clean build — required after switching branches/tags or renaming source files.
rm -rf build && make modern -j$(sysctl -n hw.ncpu)

# Release build (defines ROGUE_RELEASE, strips debug). Output dir: build/modern_release/
make modern RELEASE=1 -j$(sysctl -n hw.ncpu)

# Run the battle test suite (headless, via mgba-rom-test-hydra)
make check -j$(sysctl -n hw.ncpu)

# Run a subset of tests by name substring
make check TESTS="Thunderbolt" -j$(sysctl -n hw.ncpu)
```

Key Makefile flags (defaults in the first lines of `Makefile`): `MODERN=1`, `EXPANSION=1`, `RELEASE=0`. With `RELEASE=0` the build is the **debug** config — objects land in `build/modern_debug/` and `ROGUE_DEBUG=1` is defined (this enables the debug menu, R+Start overworld debug, etc.). `RELEASE=1` uses `build/modern_release/`.

### macOS build setup (this machine)
The Makefile and helper scripts assume Linux/Windows; macOS needs two accommodations that are already applied in this checkout:

- **poryscript binary.** `init_deps.sh` only fetches the linux/windows poryscript binaries, and the Makefile's tool selection had no macOS branch. The mac binary (`huderlem/poryscript` v3.0.2, x86_64 — runs via Rosetta 2 on Apple Silicon) lives at `tools/poryscript/poryscript-mac/poryscript`, and `Makefile` has a `Darwin` branch selecting it. `tools/poryscript/` is gitignored, so the binary must be re-fetched on a fresh clone (download `poryscript-mac.zip` from the v3.0.2 release into `tools/poryscript/`).
- **Trailing `numfmt`/`stat -c` errors are cosmetic.** After the ROM links, a ROM-size *reporting* recipe calls GNU `numfmt` and `stat -c`, which macOS's BSD tools don't support. These print errors but do **not** fail the build — `make` still exits 0 and `pokeemerald.gba` is produced. (Install GNU coreutils via Homebrew if you want the size readout.)

### "No rule to make target `src/<x>.h`" errors
The build uses `tools/scaninc` to auto-generate a per-object `.d` dependency file by scanning each source's `#include`s. scaninc is invoked as `-I include -I tools/agbcc/include -I gflib` (Makefile), so a quoted `#include "foo.h"` that isn't found in those dirs falls back to a bogus `src/foo.h` prerequisite and make stops. This bites the modern build because **`tools/agbcc/` isn't installed** (agbcc is only needed for the non-modern build). Three Rogue files used to `#include "string.h"` purely for `memcpy`/`memset` (which are globally declared — most files use them without that include); those redundant includes were removed. If you see this error after adding an include, prefer removing/correcting the include over installing agbcc. A stale `.d` after a rename/branch-switch is a separate cause — fix that with `rm -rf build`.

Built tools live in `tools/` (built automatically by the make targets). Rogue-specific offline generators are under `tools/Pokabbie/`.

## Architecture

### Compile-time identity: expansion vs vanilla
The Rogue layer compiles in two modes controlled by `EXPANSION`. With `EXPANSION=1`, `ROGUE_EXPANSION` is defined and the expansion species engine is used; the macro `gRogueSpeciesInfo` aliases `gSpeciesInfo` (expansion) vs `gBaseStats` (vanilla). When touching Rogue code that reads species/move/item data, check `#ifdef ROGUE_EXPANSION` branches — both must stay correct.

### The Rogue layer (`src/rogue_*.c`, `include/rogue_*.h`)
This is where almost all gameplay-hack logic lives. The big pieces:

- **`rogue_controller.c`** (~10k lines) — the central orchestrator. Owns run state (`gRogueRun`, `gRogueSaveBlock`), difficulty, the many `Rogue_*` predicate hooks (`Rogue_IsRunActive`, `Rogue_EnableExpGain`, battle/overworld speed scaling, final-quest logic, etc.) that the rest of the decomp calls into to change vanilla behavior.
- **`rogue_query.c` / `rogue_query.h`** — the "RogueQuery 2.0" engine: a filter/weight/collapse pipeline (`RogueMonQuery_*`, `RogueMiscQuery_*`, weight callbacks) used to procedurally compute *legal* sets of species/items/moves. This is the backbone of procedural team/encounter generation and is where roster trimming and Species/Item-Clause-style constraints are expressed.
- **`rogue_baked.c` / `rogue_baked.h`** — code **shared between the game and the offline bake tools** so query data can be precomputed offline for speed. Edit with the offline/online duality in mind.
- **`rogue_trainers.c`** (~4k lines) — procedural trainer and team generation (consumes the query engine).
- **`rogue_adventurepaths.c`** — the roguelike branching path / map progression.
- **`rogue_campaign.c`, `rogue_quest.c`, `rogue_hub.c`, `rogue_save.c`** — campaign/quest progression, the hub, and the `RogueSaveBlock` persistence.
- Other `rogue_*` files are mostly self-describing UI/feature modules (pokedex, charms, safari, followmon, ridemon, settings, etc.).

### Offline data generation (`tools/Pokabbie/`)
`PokemonQueryBaker`, `PokemonDataGenerator`, `VariantGenerator`, `AutoSuite`, `Build` precompute data that `rogue_baked` consumes at runtime. If species/query data looks stale after a data change, the bake step is the likely culprit.

### Config toggles (`include/config/`)
Feature switches live in `battle.h`, `pokemon.h`, `item.h`, `overworld.h`, `debug.h`, and `species_enabled.h`. These are the intended levers for the project's gameplay goals (e.g. forcing doubles, `P_FAMILY_*` species enable/disable). Prefer toggling config over editing engine code where a toggle exists.

### Scripts (Poryscript)
Event scripts are Poryscript. The Makefile passes build identity into scripts via `PORYSCRIPTARGS` (`ROGUE_VERSION`, `ROGUE_DEBUG`/`ROGUE_RELEASE`), so script branches can differ by build config.

### Tests
`test/` (mostly `test/battle/`) uses the pokeemerald-expansion battle-test DSL — declarative `SINGLE_BATTLE_TEST` / `DOUBLE_BATTLE_TEST` cases asserting on turn-by-turn outcomes. Add battle-engine tests here and run with `make check`.
