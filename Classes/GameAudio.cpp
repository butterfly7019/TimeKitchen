#include "GameAudio.h"
#include "cocos2d.h"
#include "audio/include/AudioEngine.h"

using KitchenAudio = cocos2d::experimental::AudioEngine;

void GameAudio::play(const std::string& cue) const
{
    if (muted) return;
    const auto file = "tk_" + cue + ".ogg";
    if (!cocos2d::FileUtils::getInstance()->isFileExist(file)) return;
    const bool music = cue == "music";
    KitchenAudio::play2d(file, music, music ? 0.32f : 0.76f);
}

void GameAudio::toggle()
{
    muted = !muted;
    if (muted)
        KitchenAudio::stopAll();
    else
        play("music");
}
