#pragma once
#include <3ds.h>
#include <deque>
#include <vector>
#include <string>
#include <array>
#include <atomic>

enum class Status { Ready, Playing, Paused, Ended, Invalid, NoDSP, NoMemory };
enum class Action { Play, Toggle, Stop, Seek, Volume, Next, Previous, Queue, Shuffle, Repeat, Append };
struct Command {
    Action action;
    int value;
    std::vector<int> items;
};
struct Playback {
    Status status = Status::Ready;
    int track = -1;
    unsigned drainedQueues = 0;
    unsigned decodeMicros = 0;
    float seconds = 0, duration = 0, volume = 0.8f;
    std::array<float, 32> envelope{};
};

class Player {
    const std::vector<std::string> &tracks;
    Thread worker = nullptr;
    LightLock lock{};
    std::atomic_bool closing{false};
    Playback published{};
    std::deque<Command> commands;
    std::vector<int> visibleQueue;
    static void run(void *self);
    void stream();

  public:
    explicit Player(const std::vector<std::string> &tracks);
    ~Player();
    Playback state();
    std::vector<int> queueSnapshot();
    void setQueue(std::vector<int> indices, int start);
    void send(Action action, int value = 0);
};
