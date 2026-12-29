# Changelog

## 1.2.0
- Guard uniform disguise (`R` / gamepad `RB`): pick up a single-use uniform from a locker (`E`) and wear it for 12 seconds. Guards and captains stop recognizing you beyond 1.5 tiles while it is on, but stay alert for close-range detection; dogs, cameras and the Warden are never fooled, and noise still works normally.
- Early break rules: running, entering a Restricted room (after a 0.4 s grace window), throwing a stone or taking damage tears the uniform off. The last 3 seconds tick audibly; the uniform fades after 12 seconds.
- Exposure penalty: being recognized up close while disguised blows the uniform and escalates the alarm to 10 s and 2 alarm strikes (with a wider alert shout) instead of the usual 18 s and 1 strike.
- Room zones: Public / Patrol (blue) / Restricted (red) tagging with tinted floors and minimap; every floor guarantees at least one all-Public route from spawn to an exit, plus 1-2 uniform lockers.
- UI/rendering: HUD disguise slot with cap icon and timer bar, zone label in the objective panel, tinted zones, locker icon, disguised player sprite, shrunken guard cones with an orange close-range ring, break toasts and hints.
- New `assets/tick.wav` countdown tick and `R` / `RB` binding (9-row remappable controls).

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
