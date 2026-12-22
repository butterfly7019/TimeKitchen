#pragma once
#include <string>

class GameAudio
{
public:
    void play(const std::string& cue) const;
    void toggle();
    bool isMuted() const { return muted; }

private:
    bool muted = false;
};
