// Playback and pause regression checks.

#include "Music.h"
#include <allegro5/allegro.h>
#include <cstdio>
#include <cassert>

// Test track switching with a muted mixer. Return 77 if music setup fails.
int main() {
    if (!al_init()) return 1;
    Music music;
    if (!music.init()) {
        music.shutdown();
        std::fprintf(stderr, "Music test could not initialize an audio device or load a stream.\n");
        return 77;
    }
    // Mute this test's own mixer, not the operating system's audio.
    al_set_mixer_gain(al_get_default_mixer(), 0.0f);
    music.sync(MusicMode::MENU);
    assert(music.isActive(MusicMode::MENU) && music.isPlaying());
    al_rest(0.05);
    music.sync(MusicMode::BATTLE);
    assert(music.isActive(MusicMode::BATTLE) && music.isPlaying());
    al_rest(0.05);
    music.sync(MusicMode::PAUSED);
    assert(!music.isPlaying());
    music.sync(MusicMode::BATTLE);
    assert(music.isActive(MusicMode::BATTLE) && music.isPlaying());
    music.restartBattle();
    assert(!music.isPlaying());
    music.sync(MusicMode::BATTLE);
    assert(music.isPlaying());
    music.sync(MusicMode::MENU);
    assert(music.isActive(MusicMode::MENU) && music.isPlaying());
    music.shutdown();
}
