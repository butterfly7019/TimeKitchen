#include "GameAudio.h"
#include "cocos2d.h"
#include "audio/include/AudioEngine.h"

using KitchenAudio = cocos2d::experimental::AudioEngine;

void GameAudio::play(const std::string& cue)
{
    if (muted) return;
    const auto file = "tk_" + cue + ".ogg";
    if (!cocos2d::FileUtils::getInstance()->isFileExist(file)) return;
    const bool music = cue == "music";
    // 两位玩家在同一帧触发相同音效时只播一次，给预警和结算留出声道。
    const auto now = std::chrono::steady_clock::now();
    const auto last = lastPlayed.find(cue);
    if (!music && last != lastPlayed.end() && now - last->second < std::chrono::milliseconds(100))
        return;
    if (KitchenAudio::play2d(file, music, music ? 0.32f : 0.76f) != KitchenAudio::INVALID_AUDIO_ID)
        lastPlayed[cue] = now;
}

void GameAudio::toggle()
{
    muted = !muted;
    if (muted)
        KitchenAudio::stopAll();
    else
        play("music");
}
