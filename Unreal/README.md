# Anime Life — Unreal Engine 5.5

The Unreal C++ vertical slice is the main development project. The older 2D
browser experiment remains available at the repository root. The current
Unreal project is not a finished MMORPG and has not yet been compiled or run
with Unreal Engine in the current development environment.

## Open and play

1. Install Unreal Engine 5.5 and a supported C++ toolchain (on Windows,
   Visual Studio 2022 with Game development with C++).
2. Open `Unreal/AnimeLife.uproject` and let Unreal build the project.
3. Press **Play**. The built-in Entry map is used; game mode initialization
   creates a temporary coastal island before players join.
4. **WASD** move, **mouse** look, **Space** jump, **Shift** sprint,
   **E** interact with the closest nearby resident or activity.

| Activity | Approximate coordinates in cm | Gameplay |
| --- | --- | --- |
| Work | (+1200, +730) | Earn 35 coins (65 with a café), spend 20 energy, 15-second cooldown |
| Home | (-1200, +730) | Buy personal ownership flag for 100 coins |
| Café | (+1200, -830) | Buy personal business flag for 160 coins |
| Rest | (-350, +200) | Restore energy to 100 |
| Residents | Central village | Talk, gain rapport and establish friendships |

Home and café purchases are currently personal progression flags rather than
exclusive properties or physically functional businesses.

## Social simulation

Four residents have stable internal IDs, distinct conversation topics,
occupations, and rapport gains. They follow occupation-specific schedules: morning time at home, work at
different destinations, leisure areas during the afternoon, a shared social
area after 18:00, and a return home after 22:00. They sleep only when they have
arrived home. The current movement is direct and does not have obstacle-aware
navigation.

Successful conversations increase a **separate relationship score for each
player/resident pair**. They no longer create currency. A server-side
20-second cooldown applies independently to each resident, and sleeping
residents cannot be approached for conversation. The relationship levels are:

| Rapport | Relationship |
| --- | --- |
| 0–19 | Stranger |
| 20–49 | Acquaintance |
| 50–79 | Friend |
| 80–100 | Close friend |

Relationships replicate only to the player's owning client and are persisted in
the player's v3 SaveGame. Older v1 and v2 saves continue to load with empty
relationship lists. The HUD shows the nearest resident's role, relationship
level and current rapport. The prototype uses authored one-line conversations;
it does not have generative dialogue, romance, NPC-to-NPC relationships or
complex personal goals yet.

## World and multiplayer

- Native third-person character, spring-arm camera and replicated movement.
- Server-authoritative proximity interactions, work, property flags, energy
  and friendship progression.
- One runtime island with eight spawn points, roads, building and tree
  blockouts. Block scale and palette tint replicate explicitly for new clients.
- A 20-real-minute game day with a replicated, saved calendar, four 28-day seasons, moving sunlight, native
  sky atmosphere, real-time skylight and a blue nighttime fill light. Dedicated
  servers skip lighting updates.
- Native UMG overlay with server-confirmed feedback, energy, money, time and
  interaction context. The widget tree is created before Slate reconstruction;
  local UI refresh is limited to five times per second.
- Falling below the prototype island attempts to return the same pawn to a
  safe spawn point rather than losing its progress.
- Game, Editor and dedicated Server build targets.

In the editor, test with **Number of Players = 2** and **Play As Listen
Server**. Also test with a dedicated server and clients. A packaged dedicated
server requires a compatible Unreal source build and server build setup.

## Persistence and security

Standalone mode stores one local profile. Network profiles are saved only if
Unreal provides a valid unique player ID. The ID is hashed into a filename;
this is not authentication. No authenticated online service is configured by
default. Anonymous network clients do not share a save slot and are not
persisted.

The server attempts to save every 60 seconds, on logout, and before the custom
player controller destroys a departing pawn. Unreadable/unsupported save
versions are protected against overwrite for the current server session.
v3 stores coins, energy, property flags and resident relationship scores;
invalid relationship values are clamped, duplicate or absent IDs discarded,
and the relationship list capped at 256 entries.

This uses synchronous local disk writes, not database transactions. The calendar is saved separately every 60 seconds and on normal GameMode
teardown, using separate standalone and server slots. It resumes from the most
recent checkpoint rather than simulating real-world time while offline. Use
separate save directories for independent server worlds. Cooldowns are not
persisted across reconnects/restarts; there is no
durable economic ledger, authenticated account service, crash-consistency or
exclusive property ownership. Do not use the prototype for real-money
transactions or production servers.

## Build and verification

From the repository root, on Windows PowerShell:

```powershell
$env:UE_ENGINE_ROOT = "C:\Program Files\Epic Games\UE_5.5"
.\tools\build_unreal.ps1 -Target Editor -Platform Win64
```

For a source-built Linux engine, set `UE_ENGINE_ROOT` to the engine directory
and select `-Platform Linux` with PowerShell 7. The helper exits on compiler
failure. Open the project and run Play In Editor after a successful build.

The lightweight validation requires Python 3 and a GNU-compatible C++ compiler:

```sh
python tools/validate_unreal.py
python tools/test_life_rules.py
```

The first command checks source structure. The second compiles the **same
engine-independent C++ rules used by the game server** and tests work,
purchases, currency/energy bounds, sleeping residents, independent conversation
cooldowns and relationship levels, calendar arithmetic and occupational schedules, including 34,000 simulation and calendar steps. Both
commands are included in GitHub Actions. Neither compiles Unreal or verifies
the network, UMG, SaveGame serializer, material palette, or rendering.

Before accepting the Unreal slice as playable, perform the following
engine-based checks:

1. Build the Editor, Game and Server targets.
2. Enter standalone play; verify ground collision, movement and HUD.
3. Work, buy a home/café, rest, and build a friendship. Walk off the island
   and check that the same character returns with progress intact.
4. Leave and reload a v3 profile; verify the relationship and other values.
   Repeat with a v1/v2 profile and a deliberately unsupported schema fixture.
5. Restart the world and verify that the saved day/time resumes. Confirm all four schedules and the season label.
6. Join with two clients. Confirm that relationship scores differ per player,
   that clients cannot change server economics, and that late joins see the
   correct building scale/tint, NPCs and world clock.
7. Verify sunrise/noon/sunset/night visually, including usable nighttime
   lighting and the material Color parameter on engine basic shapes.

## Development priorities

The Unreal Automation tests under `AnimeLife.Persistence` serialize and
deserialize profiles and the world calendar entirely in memory. After an
Editor build, run them via **Tools > Test Automation** (or the Session Frontend
Automation tab) with the AnimeLife filter. They are authored but have not been
run in Unreal here.

The island and characters still use simple temporary primitive geometry. There
is no final anime shader, authored character rig, animation, interior, terrain
streaming, scalable simulation, online database or measured concurrency target.
Further priorities are Unreal compilation/PIE tests, secure account and world
persistence, production-quality anime art, real NPC planning/navigation,
player-owned buildings and businesses, and replication/load testing.

Engine API references: [networking overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine),
[dedicated servers](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine),
[UE 5.5 SkyLight real-time capture](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Components/USkyLightComponent/SetRealTimeCapture?application_version=5.5).
