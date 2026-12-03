#include "player.hpp"
#include "decoder.hpp"
#include "queue.hpp"
#include <algorithm>
#include <cmath>

namespace {
constexpr unsigned blocks = 3, frames = 2048;
constexpr int channel = 0;
} // namespace

Player::Player(const std::vector<std::string> &library) : tracks(library) {
    visibleQueue.resize(library.size());
    std::iota(visibleQueue.begin(), visibleQueue.end(), 0);
    LightLock_Init(&lock);
    worker = threadCreate(run, this, 64 * 1024, 0x29, -2, false);
    if (!worker)
        published.status = Status::NoMemory;
}

Player::~Player() {
    closing.store(true);
    if (worker) {
        threadJoin(worker, UINT64_MAX);
        threadFree(worker);
    }
}

void Player::run(void *self) { static_cast<Player *>(self)->stream(); }

Playback Player::state() {
    LightLock_Lock(&lock);
    auto result = published;
    LightLock_Unlock(&lock);
    return result;
}

std::vector<int> Player::queueSnapshot() {
    LightLock_Lock(&lock);
    auto q = visibleQueue;
    LightLock_Unlock(&lock);
    return q;
}
void Player::send(Action action, int value) {
    LightLock_Lock(&lock);
    if (commands.size() < 64)
        commands.push_back({action, value, {}});
    LightLock_Unlock(&lock);
}

void Player::setQueue(std::vector<int> indices, int start) {
    if (indices.empty())
        return;
    LightLock_Lock(&lock);
    if (commands.size() < 64)
        commands.push_back({Action::Queue, start, std::move(indices)});
    LightLock_Unlock(&lock);
}
void Player::stream() {
    Playback s;
    auto publish = [&] {
        LightLock_Lock(&lock);
        published = s;
        LightLock_Unlock(&lock);
    };
    if (R_FAILED(ndspInit())) {
        s.status = Status::NoDSP;
        publish();
        return;
    }
    auto *pcm = static_cast<int16_t *>(linearAlloc(blocks * frames * 2 * sizeof(int16_t)));
    if (!pcm) {
        s.status = Status::NoMemory;
        publish();
        ndspExit();
        return;
    }
    Decoder decoder;
    ndspWaveBuf wave[blocks]{};
    std::array<float, 32> peaks[blocks]{};
    uint64_t starts[blocks]{}, cursor = 0;
    unsigned slot = 0;
    bool eof = false, primed = false;
    auto clear = [&] {
        ndspChnWaveBufClear(channel);
        ndspChnSetPaused(channel, false);
        for (unsigned i = 0; i < blocks; ++i) {
            wave[i] = {};
            wave[i].data_pcm16 = pcm + i * frames * 2;
        }
        slot = 0;
        primed = false;
        eof = false;
        s.envelope.fill(0);
    };
    auto volume = [&] {
        float mix[12]{};
        mix[0] = mix[1] = s.volume;
        ndspChnSetMix(channel, mix);
    };
    auto play = [&](int track) {
        if (track < 0 || track >= (int)tracks.size())
            return;
        clear();
        decoder.close();
        s.track = track;
        s.seconds = s.duration = 0;
        cursor = 0;
        if (!decoder.open(tracks[track].c_str()) || !decoder.rate()) {
            s.status = Status::Invalid;
            return;
        }
        s.duration = (double)decoder.length() / decoder.rate();
        ndspChnSetRate(channel, decoder.rate());
        ndspChnSetFormat(channel,
                         decoder.channels() == 1 ? NDSP_FORMAT_MONO_PCM16 : NDSP_FORMAT_STEREO_PCM16);
        s.status = Status::Playing;
    };
    TrackQueue queue(osGetTime());
    std::vector<int> indices(tracks.size());
    std::iota(indices.begin(), indices.end(), 0);
    queue.set(indices, 0);
    int repeat = 0;
    ndspChnReset(channel);
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnSetInterp(channel, NDSP_INTERP_LINEAR);
    volume();
    while (!closing.load()) {
        std::deque<Command> batch;
        LightLock_Lock(&lock);
        commands.swap(batch);
        LightLock_Unlock(&lock);
        bool queueChanged = false;
        for (auto &c : batch) {
            queueChanged |= c.action == Action::Queue || c.action == Action::Play ||
                            c.action == Action::Append || c.action == Action::Shuffle;
            switch (c.action) {
            case Action::Play:
                queue.set(indices, c.value);
                play(c.value);
                break;
            case Action::Queue:
                queue.set(std::move(c.items), c.value);
                play(queue.current());
                break;
            case Action::Shuffle:
                queue.shuffle(c.value, s.track);
                break;
            case Action::Append:
                queue.append(c.value);
                break;
            case Action::Repeat:
                repeat = c.value;
                break;
            case Action::Next:
                play(queue.step(1, false, repeat));
                break;
            case Action::Previous:
                play(queue.step(-1, false, repeat));
                break;
            case Action::Toggle:
                if (s.status == Status::Playing || s.status == Status::Paused) {
                    bool pause = s.status == Status::Playing;
                    ndspChnSetPaused(channel, pause);
                    s.status = pause ? Status::Paused : Status::Playing;
                } else
                    play(s.track<0?queue.current():s.track);
                break;
            case Action::Seek:
                if (s.status == Status::Playing || s.status == Status::Paused) {
                    bool paused = s.status == Status::Paused;
                    float target =
                        std::clamp(s.seconds + c.value, 0.f, std::max(0.f, s.duration - .05f));
                    clear();
                    cursor = static_cast<uint64_t>((double)target * decoder.rate());
                    if (decoder.seek(cursor)) {
                        s.seconds = target;
                        ndspChnSetPaused(channel, paused);
                    } else
                        s.status = Status::Invalid;
                }
                break;
            case Action::Volume:
                s.volume = std::clamp(s.volume + c.value / 100.f, 0.f, 1.f);
                volume();
                break;
            case Action::Stop:
                clear();
                decoder.close();
                s.status = Status::Ready;
                s.seconds = 0;
                break;
            }
        }
        if (queueChanged) {
            LightLock_Lock(&lock);
            visibleQueue = queue.sequence();
            LightLock_Unlock(&lock);
        }
        if (s.status == Status::Playing) {
            if (primed && !eof && std::all_of(wave, wave + blocks, [](const ndspWaveBuf &w) {
                    return w.status == NDSP_WBUF_DONE;
                }))
                ++s.drainedQueues;
            for (unsigned n = 0; n < blocks && !eof; ++n) {
                auto &w = wave[slot];
                if (w.status != NDSP_WBUF_FREE && w.status != NDSP_WBUF_DONE)
                    break;
                u64 decodeStart = svcGetSystemTick();
                unsigned count = decoder.read(w.data_pcm16, frames);
                s.decodeMicros = (svcGetSystemTick() - decodeStart) * 1000000ULL / SYSCLOCK_ARM11;
                if (!count) {
                    eof = true;
                    break;
                }
                unsigned samples = count * decoder.channels();
                auto &bars = peaks[slot];
                bars.fill(0);
                for (unsigned j = 0; j < samples; ++j) {
                    auto &peak = bars[j * bars.size() / samples];
                    peak = std::max(peak, std::abs((int)w.data_pcm16[j]) / 32768.f);
                }
                starts[slot] = cursor;
                cursor += count;
                w.nsamples = count;
                DSP_FlushDataCache(w.data_pcm16, samples * sizeof(int16_t));
                ndspChnWaveBufAdd(channel, &w);
                primed = true;
                slot = (slot + 1) % blocks;
            }
            bool pending = false;
            for (unsigned i = 0; i < blocks; ++i) {
                auto status = wave[i].status;
                pending |= status == NDSP_WBUF_PLAYING || status == NDSP_WBUF_QUEUED;
                if (status == NDSP_WBUF_PLAYING) {
                    s.seconds = (double)(starts[i] + ndspChnGetSamplePos(channel)) / decoder.rate();
                    s.envelope = peaks[i];
                }
            }
            if (eof && !pending) {
                int next = queue.step(1, true, repeat);
                if (next >= 0)
                    play(next);
                else {
                    s.status = Status::Ended;
                    s.seconds = s.duration;
                    s.envelope.fill(0);
                    decoder.close();
                }
            }
        }
        publish();
        svcSleepThread(4000000);
    }
    ndspChnWaveBufClear(channel);
    ndspExit();
    linearFree(pcm);
}
