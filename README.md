# Lock in
This is the final project of our course.

## Build on Ubuntu / WSL

Install `g++`, `make`, `pkg-config` and `liballegro5-dev`. From the project root, run

```bash
make -j4
./lock-in
```

`make run` builds and launches the same executable. `make test` runs the six test programs, including an audio playback check that requires an audio device. `make trace` writes a reproducible combat log to `build/combat.trace`. See [Report.md](Report.md) for the architecture, test scope and baseline.

Run from the project root so the game can find `assets/cc0/`.

## Controls

- Main menu: select Start, Settings, Credits or Quit Game with the mouse or Up/Down and Enter.
- Move with WASD or arrow keys; press Space to attack on the timing ring.
- Press Escape to pause or resume. Restart begins a new run; Quit/Exit returns to the main menu.
- F11 or Alt+Enter toggles fullscreen. Settings includes a collision-box overlay.
- Fullscreen and collision overlay preferences are saved locally in `lockin_settings.cfg`.
- During a level-up, choose with the mouse or keys 1-3. Tab rerolls the cards twice per run. Escape pauses without losing the selection.
- Try Fireball with 3 at level 2, then 1 at level 3 for a second projectile. Space on a perfect timing fires both. See [Report.md](Report.md) for all forms, upgrades, and combos.

## Art credits

Character sprites by [rgsdev](https://opengameart.org/content/hand-drawn-square-characters-animated-8-directions-top-down-free-cc0) and slime sprites by [stealthix](https://opengameart.org/content/16x16-animated-slimes), both published under CC0. See [ASSET_REFERENCES.md](ASSET_REFERENCES.md) for details.

Music: [Singularity](https://opengameart.org/content/singularity-0) by vitalezzz (CC0).
