# Anime Life — Unreal Engine 5

This is the **Unreal Engine C++ vertical slice**, separate from the older browser experiment at the repository root.

## Open and play

1. Install Unreal Engine **5.5** with C++ development support (Visual Studio 2022 + Game development with C++ on Windows).
2. Open `Unreal/AnimeLife.uproject` in Unreal Editor and allow Unreal to build the C++ module.
3. Press **Play**. The built-in Entry map is used; `AAnimeLifeGameMode` creates a basic island from engine primitives during play.
4. Controls: **WASD** move, **mouse** look, **Space** jump, **Shift** sprint, **E** interact.
5. Find the workplace near (+1200,+1100) to earn coins; buy a home at (-1200,+1100) for 100 coins and a café at (+1200,-1200) for 160 coins. Work costs 20 energy; use the rest marker near (-350,+200) to restore energy. Four named neighbors wander around their home positions and offer basic interactions.

## What is implemented

- Native C++ third-person character, spring-arm camera and movement.
- Server-authoritative interaction RPC, replicated money and ownership flags.
- Runtime-generated test island, roads, buildings and trees; four server-driven roaming NPC actors with replicated positions, names and occupations.
- Replicated world clock (20 real minutes per game day) and day counter, now driving a dynamic directional sunlight actor.
- Basic NPC daily schedules: neighbors roam between 07:00 and 22:00 and stop to sleep at night; chatting with sleeping NPCs is rejected on the server.
- Separate proximity interaction markers for workplace, house, café and rest. Spot types replicate to clients so their local prompts match the server.
- Server-side work cooldown (15 seconds) and chat cooldown (20 seconds); sprint speed also set on the server.
- Owner-only client RPC for successful transactions, insufficient funds, and cooldown feedback.
- Server-managed, replicated energy meter (100 max); work consumes 20 energy and a rest spot restores it.
- Versioned server-side Unreal SaveGame profiles (schema v2, backward-compatible loading of v1 saves) for standalone sessions or players with a valid online unique ID. Profiles save every 60 seconds and on logout.
- Dedicated-server target configuration.
- Debug HUD text for controls, coins and nearby interactions.

## Limitations

This is **not** a production-ready MMO. Geometry is temporary blockout art, NPCs use basic collision-free wandering and a single sleep rule rather than navigation/behavior trees, profile persistence requires either standalone play or a valid authenticated online unique ID; anonymous multiplayer profiles intentionally are not persisted, there is no production database, account/login integration, social simulation, anime shaders, character animation, gameplay UI, streaming world, matchmaking or load-tested scalability. Sprint speed is currently client-side and requires server-side validation before production. Work and NPC interaction have basic server-side cooldowns but no full economy, rate limiting, identity or anti-cheat system.

**Unverified:** These files were committed through GitHub but have **not** been compiled, launched or visually tested in Unreal Editor in this environment. Fix any engine-version-specific build issues before treating the slice as playable.

## Multiplayer

Unreal's replicated `ACharacter` movement and `ServerInteract` RPC are the starting point for network play. To test locally, use the Unreal Editor Play dropdown: **Number of Players = 2**, **Net Mode = Play As Listen Server**, or enable **Run Dedicated Server** in multiplayer play settings. A packaged dedicated-server build requires a suitable Unreal source build and server build setup.

## Next implementation milestones

1. Compile and test in Unreal Editor; fix any build/runtime issues; replace debug text with UMG HUD and feedback.
2. Replace prototype SaveGame slots with a transactional database, secure account identity, backup/recovery and durable property/transaction records.
3. Replace blockout with authored anime-style environments and a cel-shading pipeline.
4. Implement NPC needs, schedules, relationships and meaningful player-driven economic loops.
5. Add replication relevance, interest management, anti-cheat validation and load tests.

See [Epic's networking overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) and [dedicated server guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine).

## Validation

The GitHub workflow runs `python tools/validate_unreal.py` to check file presence, declared symbols, input mappings and target registration. It is a **static structural check**, not an Unreal build. A local Unreal Editor compile and PIE multiplayer test are required before the code can be called verified.

## Persistence and security notes

Standalone mode stores one local profile in Unreal's SaveGame directory. On a network server, a profile is saved **only** if Unreal supplies a valid player unique ID. The ID is hashed into a filename; hashing is not authentication. Integrate a trusted online identity provider before accepting network saves as secure. Anonymous network clients are deliberately not given a shared profile slot. The prototype uses synchronous saves and has no transactional rollback, durable purchase ledger, crash-consistency guarantees, migration system beyond a version check, or distributed storage. Do not use this implementation for real-money economies.

## Current graphics

The day/night cycle rotates a directional light and adjusts its intensity/color. The Entry map does not yet include a complete sky atmosphere, skylight, post-process volume or authored anime materials. At night, the scene may be very dark. A real visual pass requires an Unreal Editor test and a proper level with sky/ambient lighting and cel-shaded assets.

## Reproducible local build (Unreal Engine 5.5)

A build requires a locally installed Unreal Engine 5.5 toolchain; GitHub's lightweight Python CI cannot compile the game.

On Windows PowerShell, with Unreal installed in the standard Epic Launcher directory:

```powershell
$env:UE_ENGINE_ROOT = "C:\Program Files\Epic Games\UE_5.5"
.\tools\build_unreal.ps1 -Target Editor -Platform Win64
```

Run those commands from the **repository root**. On a source-built Linux Unreal installation, set `UE_ENGINE_ROOT` to that engine root and use `-Platform Linux`. The build helper exits with an error on compiler failure. After a successful build, open `Unreal/AnimeLife.uproject` in the editor and run Play In Editor. Use at least two players in PIE to check that interaction marker types, NPC state and world time match between clients. The spawn point is created in `StartPlay` before the parent implementation begins play. Runtime buildings now use a dedicated replicated block class whose mesh is assigned in the constructor, so clients can instantiate the same mesh without relying on a server-only component mutation.

## Technical safety checks

The server limits interaction requests to one every 0.2 seconds per player and caps currency at 100 million coins. This is only elementary abuse protection, not production anti-cheat. The save system still uses synchronous disk I/O, and no authenticated online service is configured by default.

## Runtime UMG HUD

The player pawn now creates a native `UAnimeLifeHUD` widget for its locally controlled player controller. It displays the replicated day/time, coins, energy, owned properties, nearby interaction prompt, recent server-confirmed feedback, and an energy progress bar. No UMG Blueprint assets are required. The widget is removed when the pawn ends play.

The HUD is a first functional UI pass: its fixed 440×150 layout is not yet responsive, localized, gamepad-navigable or art-directed. It replaces the prior on-screen debug messages; game logic and purchases remain server-authoritative.
