#pragma once
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <cstdio>

enum class MusicMode { MENU, BATTLE, PAUSED };

// The game stays playable when an audio device or a music file is unavailable.
class Music {
  public:
    Music() = default;
    Music(const Music &) = delete;
    Music &operator=(const Music &) = delete;
    ~Music() { shutdown(); }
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
    void restartBattle() {
        if (battle) {
            al_set_audio_stream_playing(battle, false);
            al_rewind_audio_stream(battle);
        }
    }
    bool isPlaying() const { return active && al_get_audio_stream_playing(active); }
    bool isActive(MusicMode mode) const {
        return active &&
               (mode == MusicMode::MENU ? active == calm : mode == MusicMode::BATTLE && active == battle);
    }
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
