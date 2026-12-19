// Allegro streaming audio and playback controls.

#pragma once
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <cstdio>

// Select calm music, battle music or paused playback.
enum class MusicMode { MENU, BATTLE, PAUSED };

// The game stays playable when an audio device or a music file is unavailable.
// Own the two streams and track which one is selected.
class Music {
  public:
    // Start with no audio device or streams.
    Music() = default;
    // Prevent copying owned audio handles.
    Music(const Music &) = delete;
    // Disallow assignment to keep resource ownership unique.
    Music &operator=(const Music &) = delete;
    // Stop playback and release owned audio resources.
    ~Music() { shutdown(); }
    // Open audio and load both tracks. Return false if any step fails.
    bool init() {
        if (!al_install_audio()) {
            std::fprintf(stderr, "Audio unavailable; continuing without music.\n");
            return false;
        }
        installed = true;
        if (!al_init_acodec_addon() || !al_reserve_samples(1)) {
            std::fprintf(stderr, "Audio codecs or mixer unavailable; continuing without music.\n");
            return false;
        }
        calm = load("assets/audio/singularity_calm.ogg");
        battle = load("assets/audio/singularity_action.ogg");
        return calm && battle;
    }
    // Switch, resume or pause playback to match the requested mode.
    void sync(MusicMode mode) {
        if (mode == MusicMode::PAUSED) {
            if (active) al_set_audio_stream_playing(active, false);
            return;
        }
        ALLEGRO_AUDIO_STREAM *next = mode == MusicMode::MENU ? calm : battle;
        if (active != next) {
            if (active) al_set_audio_stream_playing(active, false);
            active = next;
            if (active) al_rewind_audio_stream(active);
        }
        if (active && !al_get_audio_stream_playing(active)) al_set_audio_stream_playing(active, true);
    }
    // Stop and rewind the battle track for the next stage.
    void restartBattle() {
        if (battle) {
            al_set_audio_stream_playing(battle, false);
            al_rewind_audio_stream(battle);
        }
    }
    // Return whether the selected stream is playing.
    bool isPlaying() const { return active && al_get_audio_stream_playing(active); }
    // Return whether the selected track matches the mode even if paused.
    bool isActive(MusicMode mode) const {
        return active &&
               (mode == MusicMode::MENU ? active == calm : mode == MusicMode::BATTLE && active == battle);
    }
    // Destroy loaded streams and release the installed audio system.
    void shutdown() {
        if (calm) al_destroy_audio_stream(calm);
        if (battle) al_destroy_audio_stream(battle);
        calm = battle = active = nullptr;
        if (installed) al_uninstall_audio();
        installed = false;
    }

  private:
    ALLEGRO_AUDIO_STREAM *calm = nullptr;
    ALLEGRO_AUDIO_STREAM *battle = nullptr;
    ALLEGRO_AUDIO_STREAM *active = nullptr;
    bool installed = false;
    // Open a looping track from path and return its stream or null on failure.
    ALLEGRO_AUDIO_STREAM *load(const char *path) {
        ALLEGRO_AUDIO_STREAM *stream = al_load_audio_stream(path, 4, 2048);
        if (!stream) {
            std::fprintf(stderr, "Could not load music: %s\n", path);
            return nullptr;
        }
        if (!al_set_audio_stream_playing(stream, false) ||
            !al_set_audio_stream_playmode(stream, ALLEGRO_PLAYMODE_LOOP) ||
            !al_set_audio_stream_gain(stream, 0.35f) ||
            !al_attach_audio_stream_to_mixer(stream, al_get_default_mixer())) {
            std::fprintf(stderr, "Could not configure music: %s\n", path);
            al_destroy_audio_stream(stream);
            return nullptr;
        }
        return stream;
    }
};
