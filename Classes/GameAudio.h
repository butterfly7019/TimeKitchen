#pragma once
#include <chrono>
#include <map>
#include <string>

class GameAudio
{
public:
    void play(const std::string& cue);
    void toggle();
    bool isMuted() const { return muted; }

private:
    bool muted = false;
    std::map<std::string, std::chrono::steady_clock::time_point> lastPlayed;
};
