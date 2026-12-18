# Anime Life — Unreal Engine 5

This is the **Unreal Engine C++ vertical slice**, separate from the older browser experiment at the repository root.

## Open and play

1. Install Unreal Engine **5.5** with C++ development support (Visual Studio 2022 + Game development with C++ on Windows).
2. Open `Unreal/AnimeLife.uproject` in Unreal Editor and allow Unreal to build the C++ module.
3. Press **Play**. The built-in Entry map is used; `AAnimeLifeGameMode` creates a basic island from engine primitives during play.
4. Controls: **WASD** move, **mouse** look, **Space** jump, **Shift** sprint, **E** interact.
5. Find the workplace near (+1200,+1100) to earn coins; buy a home at (-1200,+1100) for 100 coins and a café at (+1200,-1200) for 160 coins. Four named neighbors wander around their home positions and offer basic interactions.

## What is implemented

- Native C++ third-person character, spring-arm camera and movement.
- Server-authoritative interaction RPC, replicated money and ownership flags.
- Runtime-generated test island, roads, buildings and trees; four server-driven roaming NPC actors with replicated positions, names and occupations.
- Replicated world clock (20 real minutes per game day) and day counter.
- Separate proximity interaction markers for workplace, house and café.
- Server-side work cooldown (15 seconds) and chat cooldown (20 seconds); sprint speed also set on the server.
- Dedicated-server target configuration.
- Debug HUD text for controls, coins and nearby interactions.

## Limitations

This is **not** a production-ready MMO. Geometry is temporary blockout art, NPCs use basic collision-free wandering rather than navigation/behavior trees, coins and property ownership reset on server restart, there is no persistence, accounts, social simulation, anime shaders, character animation, gameplay UI, streaming world, matchmaking or load-tested scalability. Sprint speed is currently client-side and requires server-side validation before production. Work and NPC interaction have basic server-side cooldowns but no full economy, rate limiting, identity or anti-cheat system.

**Unverified:** These files were committed through GitHub but have **not** been compiled, launched or visually tested in Unreal Editor in this environment. Fix any engine-version-specific build issues before treating the slice as playable.

## Multiplayer

Unreal's replicated `ACharacter` movement and `ServerInteract` RPC are the starting point for network play. To test locally, use the Unreal Editor Play dropdown: **Number of Players = 2**, **Net Mode = Play As Listen Server**, or enable **Run Dedicated Server** in multiplayer play settings. A packaged dedicated-server build requires a suitable Unreal source build and server build setup.

## Next implementation milestones

1. Compile and test in Unreal Editor; fix any build/runtime issues; replace debug text with UMG HUD and feedback.
2. Introduce persistent server-side profiles and durable property/transaction records.
3. Replace blockout with authored anime-style environments and a cel-shading pipeline.
4. Implement NPC needs, schedules, relationships and meaningful player-driven economic loops.
5. Add replication relevance, interest management, anti-cheat validation and load tests.

See [Epic's networking overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) and [dedicated server guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine).
