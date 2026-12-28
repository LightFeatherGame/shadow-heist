# Changelog

## 1.1.0
- Suspicion meter for guards: noticed (yellow) -> searching (orange) -> chase (red), shown on a HUD detection bar and above each guard.
- Last-known-position AI: guards investigate and search the last place they saw or heard you instead of instantly calming down. Guards now pathfind through rooms and corridors (BFS).
- Noise and throwable stones: sprinting and sneaking have different hearing radii; throw stones (`Q` / RMB / gamepad `Y`) to lure guards to a clatter. Noise rings and the player's noise radius are visualized.
- Cover and line-of-sight tile highlights: red tiles are visible to a guard, green tiles are shadow cover; seeing guards draw a line to the player.
- Floor risk systems: multiple exits, locked exits with a key carried by a Captain or the Warden (pickpocket from behind while sneaking), alarm timer that calls reinforcements, and alarm strikes that reinforce later floors.
- Alternative objectives: Escape, Steal Relic, Ghost Run (no alarm) and Rescue the prisoner, with bonus gold.
- Five biomes across 8 floors: Manor, Cellars (dark), Kennels (dogs that smell through walls), Gallery (sweeping cameras + Ghost Run), and The Vault (Warden boss floor with relic and locked exit).
- Enemy variety: Dogs, Captains, Cameras and the Warden, each with distinct vision/hearing/smell and behaviour.
- Run mutators: 2 random modifiers per run (Sharp Ears, Greed, Iron Nerves, Hunters, Crowded, Quiet).
- Meta-progression: bank 1/3 of your gold at the end of each run and spend it in the new Armory on permanent gadgets (Stone Pouch, Silent Boots, Golden Touch, Iron Vest).
- Rebalanced suspicion timing per difficulty so the notice/search/chase stages have time to play out; guards only grab you when they can actually see you or are actively chasing.
- UI: new HUD (detection meter, stones, key), objective/mutator panel, floor intro banner, end-of-run banked gold, Armory screen, 8-row remappable controls.

## 1.0.0
- Initial release of Shadow Heist.
- Procedural stealth-roguelike built on the LightFeather engine (LightFeatherGame libraries).
- Features: procedural floors, guard patrol/vision/alert AI, shadow-based stealth, loot, minimap, settings/controls, save data.
