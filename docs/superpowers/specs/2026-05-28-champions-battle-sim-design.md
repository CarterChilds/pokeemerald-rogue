# Champions Battle Sim — Design

**Date:** 2026-05-28
**Status:** Approved (pending spec review)
**Codebase:** pokeemerald-rogue (CarterChilds fork)

## Goal

Turn this fork into a standalone **VGC doubles battle simulator** modeled on the new
**Pokémon Champions** game and its **Regulation M-A** format. The player boots into a
minimal "Champions" menu, chooses to battle, is handed a random team of 6 legal meta
mons, picks 4 (the first two picked lead), and fights one AI opponent drawn from the same
meta pool in a doubles battle. Win/loss returns to the menu. Each battle is independent.

This is a **one-off exhibition battle sim** — no hub, no adventure path, no run/difficulty
state, no overworld. The existing roguelike orchestration is bypassed, not removed.

## Regulation M-A rules (the spec we're emulating)

- **Doubles** battles only.
- **Bring 6, pick 4.** The first two picked are sent out first.
- **Flat level 50** (all mons auto-leveled to 50).
- **Species Clause** — no two mons of the same species on a team.
- **Item Clause** — no two mons holding the same item.
- **No Legendaries / Restricteds.**
- **Mega Evolution** allowed, **once per battle**, requires the corresponding Mega Stone
  as the held item. (No Terastallization — Champions uses Megas, not Tera.)

Sources: Victory Road, Serebii, Bulbapedia, Pokémon Zone (Regulation M-A, active
2026-04-08 → 2026-06-17).

## Chosen approach

**Reuse the battle plumbing and the competitive-set engine; bypass the roguelike
orchestration.** All new logic lives in one self-contained module; the hub/path/run-state
code is never entered. (Rejected: building on the Rogue run flow — drags in machinery we'd
spend our time suppressing; and a from-scratch battle harness — re-implements team gen and
loses tested set-application code.)

## Architecture

New module: `src/rogue_champions.c` / `include/rogue_champions.h`, plus a meta data file
`include/rogue_champions_data.h`. The module owns the boot menu, team generation, battle
launch, and result screen. Everything else is reused engine code.

State machine:

```
Boot → ChampionsMenu ──"Battle"──▶ GenerateTeams (player:6, AI:6)
         ▲                                  │
         │                                  ▼
     ResultScreen ◀── DoublesBattle ◀── PickFour (selection UI)
```

### Components

1. **Boot flow (bypass).** Repoint the initial main callback so the game boots into
   `CB2_InitChampionsMenu` instead of intro/title/overworld. Still run the minimal
   in-memory init the battle engine depends on (option settings — text speed, battle style
   — live in the save block), but load no map and no save file. Overworld code stays
   compiled in but unreached. Reversible by restoring one callback.

2. **Champions menu** (`rogue_champions.c`). A simple list menu built on the standard
   menu/window framework: at minimum **Battle** (later: Settings/etc.). "Battle" enters the
   team-generation → selection → battle flow.

3. **Meta data table** (`include/rogue_champions_data.h`). Hand-authored, researched/drafted
   from the real Reg M-A meta and tuned by the user. Each entry:
   ```c
   { species, { move0, move1, move2, move3 }, ability, heldItem, nature, evs[6], ivs[6], isMega }
   ```
   Level is always 50. **MVP ships with a small seed roster (~20–40 sets); it grows as a
   later content pass.** The harness is agnostic to table size. Full meta authoring is a
   distinct follow-on task that plugs into this schema.

4. **Team generation.** `Champions_GenerateTeam(struct Pokemon *out6)` samples 6 **distinct
   species** (Species Clause) with 6 **distinct held items** (Item Clause), then applies each
   set via the existing `Rogue_ApplyMonCompetitiveSet`. Sampling is done directly from the
   data table (the table is already the legal pool — simpler and more controllable than
   routing through the full RogueQuery engine). Called twice: player's 6 and AI's 6.

5. **Pick-four selection UI.** Reuse the existing **Battle Factory selection screen**
   (`src/battle_factory_screen.c`), which already does "view these mons, read their sets,
   choose a subset." Two adaptations: allow **4** picks (factory is 3) and record **pick
   order** (first two = doubles leads). **Highest-uncertainty piece** — during planning,
   decide reuse-with-tweaks vs. a trimmed clone based on how much frontier-specific baggage
   the screen pulls in. The **AI picks its 4 by a simple heuristic** (e.g. first 4, or a
   trivial score) for the MVP — not smart drafting.

6. **Battle launch & result.** Load the chosen 4 into `gPlayerParty` / `gEnemyParty`, set
   `gBattleTypeFlags = BATTLE_TYPE_DOUBLE | BATTLE_TYPE_TRAINER`, enable AI flags, and launch
   the battle the way the **Battle Frontier/Factory** does — it already starts AI doubles from
   a directly-built enemy party with no overworld trainer, which matches our situation. On
   battle end, a minimal **Win/Loss** result screen returns to the menu.

## Data flow

`Champions_GenerateTeam` (×2) → 12 fully-built `struct Pokemon` in two buffers → player's 6
shown in selection UI → player's chosen 4 (ordered) → AI heuristic picks 4 from its 6 →
both 4-mon parties loaded into `gPlayerParty`/`gEnemyParty` → battle flags set → battle runs
→ outcome read on return → result screen → menu.

## Error handling / edge cases

- **Roster too small for clauses.** If the seed table can't supply 6 distinct
  species/items, generation must degrade gracefully (log/assert in debug; minimum table
  size documented alongside the data file).
- **Mega set held item.** A Mega set's `heldItem` is its Mega Stone; Item Clause still
  applies (two mons can't both hold the same stone — and two mons can't both be the same
  Mega species anyway via Species Clause).
- **Battle outcome plumbing.** Confirm the frontier-style launch reports a clean
  win/loss/draw back to our callback.

## Risks to resolve during planning

- **Mega in doubles AI** — verify the AI actually mega-evolves in doubles; tune AI flags if
  not. (`P_MEGA_EVOLUTIONS` is already `TRUE`.)
- **Selection screen reuse** — quantify the factory-screen dependencies before committing to
  reuse vs. clone.
- **Battle launch wiring** — confirm the frontier-style launch path runs cleanly from a
  non-overworld context and returns control to the menu.

## Testing

- **Battle-engine sanity:** one or two `make check` battle tests asserting a doubles battle
  involving a Mega resolves correctly.
- **Team-gen invariants:** a small debug assertion check that generated teams satisfy
  Species Clause, Item Clause, and level-50.
- **Manual ROM verification:** the full loop — boot → menu → Battle → see 6 → pick 4 →
  doubles battle (with a Mega) → result → menu.

## Out of scope (this iteration)

- Smart AI drafting of its 4.
- The full Reg M-A roster/meta dataset (follow-on content pass).
- Any progression, rewards, ladder, or run state.
- Removing overworld/save-block code from the build.
- Settings/options UI beyond what the battle engine needs.
