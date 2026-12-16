#include <cstdio>
#include <vector>
#include <cstdint>
extern "C" {
typedef std::int64_t sf_count_t;
struct SNDFILE_tag; typedef SNDFILE_tag SNDFILE;
struct SF_INFO { sf_count_t frames; int samplerate; int channels; int format; int sections; int seekable; };
SNDFILE* sf_open(const char*, int, SF_INFO*);
sf_count_t sf_readf_float(SNDFILE*, float*, sf_count_t);
sf_count_t sf_writef_float(SNDFILE*, const float*, sf_count_t);
int sf_close(SNDFILE*);
const char* sf_strerror(SNDFILE*);
}
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    SF_INFO info{};
    SNDFILE* in = sf_open(argv[1], 0x10, &info);
    if (!in) { std::fprintf(stderr, "input: %s\n", sf_strerror(nullptr)); return 1; }
    SF_INFO outInfo{}; outInfo.samplerate = info.samplerate; outInfo.channels = info.channels;
    outInfo.format = 0x200000 | 0x0060; // Ogg Vorbis
    SNDFILE* out = sf_open(argv[2], 0x20, &outInfo);
    if (!out) { std::fprintf(stderr, "output: %s\n", sf_strerror(nullptr)); sf_close(in); return 1; }
    std::vector<float> samples(4096 * info.channels);
    sf_count_t count, total = 0;
    while ((count = sf_readf_float(in, samples.data(), 4096)) > 0) {
        if (sf_writef_float(out, samples.data(), count) != count) { sf_close(in); sf_close(out); return 1; }
        total += count;
    }
    std::printf("%s: %lld frames, %d Hz, %d channels\n", argv[2], static_cast<long long>(total), info.samplerate, info.channels);
    sf_close(in);
    return sf_close(out) == 0 && total > 0 ? 0 : 1;
}
