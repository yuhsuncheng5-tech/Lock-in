# Lock in
This is the final project of our course.

## About the game

**Lock In** is a top-down survival game with three stages. Your character attacks automatically while you dodge enemies and time special attacks. Survive each wave for 90 seconds, then defeat the boss within the next 90 seconds.

## How to play

1. **Keep moving.** Use WASD or the arrow keys to dodge charges and projectiles. Collect EXP gems from fallen enemies.
2. **Time your attack.** Watch the shrinking ring around your character. Press Space as it overlaps the green band for a Perfect. A near miss triggers your yellow skill. With the starting weapons, green releases a shockwave and yellow fires an energy ball.
3. **Build your loadout.** Each time you level up, choose one of three cards to boost your stats, swap a weapon, or strengthen a skill. Try pulling enemies together with Gravity, then hitting the group with Fireball.

## Build on Ubuntu / WSL

Install `g++`, `make`, `pkg-config` and `liballegro5-dev`. From the project root, run

```bash
make -j4
./lock-in
```

`make run` builds and launches the same executable. `make test` runs the six test programs, including an audio playback check that requires an audio device. `make trace` writes a reproducible combat log to `build/combat.trace`. See [Report.md](Report.md) for the architecture, test scope and baseline.

Run from the project root so the game can find `assets/cc0/`.

## Campaign and controls

- **New Run** opens the difficulty screen. Use Up/Down to select a row, Left/Right to adjust it, or click either half of a row. Choose **Start Stage** when ready.
- Move with WASD or arrow keys. Press Space on the timing ring. During level-up, click a card or press 1–3. Tab rerolls the offer. Try 3 at level 2 and 1 at level 3 for two fireballs.
- Beat a boss to bank gold and save the next stage. **Continue** resumes at camp. **Upgrades** sells permanent stats and, between stages, healing and an extra reroll. Stage 3 ends the run.
- Escape pauses or resumes. Abandoning or losing clears the current run and keeps your wallet and permanent upgrades. Closing mid-stage restores the last completed stage's checkpoint. **Settings → Reset All** clears progress after confirmation.
- Press **I** during combat to toggle invincibility. It blocks damage and new slows until turned off or the next stage starts. The boss timer and normal rewards stay active.
- B starts a practice boss fight without rewards or stage progress. F11 or Alt+Enter toggles fullscreen.
- The game reads old `lockin_meta.cfg` progress when no campaign file exists. New progress goes to `lockin_campaign.cfg`, and display preferences stay in `lockin_settings.cfg`. Run from the project root.
- See [CampaignPlan.md](CampaignPlan.md) for difficulty and checkpoint rules and [Report.md](Report.md) for weapon combinations and architecture.

## Art credits

Character sprites by [rgsdev](https://opengameart.org/content/hand-drawn-square-characters-animated-8-directions-top-down-free-cc0) and slime sprites by [stealthix](https://opengameart.org/content/16x16-animated-slimes), both published under CC0. See [ASSET_REFERENCES.md](ASSET_REFERENCES.md) for details.

Music: [Singularity](https://opengameart.org/content/singularity-0) by vitalezzz (CC0).
