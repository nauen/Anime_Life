# Anime Life 🌸

A player-driven virtual society where people choose their own lives rather than following fixed classes or quest chains.

## Play the first prototype

Open `index.html` in a modern browser. No installation or external assets required. The prototype is a **2D offline single-player vertical slice**, not a 3D MMO.

Move with WASD or arrow keys (touch controls on narrow screens). Talk to NPCs with E, work with J, rest with R, hold a festival with F, and approach the Available Lot to build a home (H) or open a café (B). Rename and recolor your character in the sidebar. Progress autosaves to browser localStorage.

## Long-term vision

- Anime-inspired third-person 3D world with multiple distinct regions
- Player-created characters, housing, businesses, careers, universities and communities
- Autonomous NPCs with relationships, routines and evolving goals
- Server-authoritative persistent multiplayer with dedicated server hosting
- Social, economic and creative gameplay without mandatory quests

## Architecture direction

The browser prototype validates basic interaction loops. A production game should split into a dedicated simulation server, persistent world database, authoritative economy and ownership service, and a 3D client. Never trust clients with balances, property ownership, inventory or business transactions. Begin with a single persistent village and measurable concurrency targets before expanding geography.

## Status

First playable prototype: local simulation only. No networking, 3D assets, procedural generation, production persistence or automated playtesting yet.
