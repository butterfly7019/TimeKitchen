#pragma once

#include <algorithm>

// 管理单局计分，重新开始时保留连击模式设置。
class ScoreManager
{
public:
    void setCombo(bool enabled)
    {
        comboEnabled = enabled;
        breakCombo();
    }

    void breakCombo()
    {
        streak = 0;
        lastBonus = 0;
        comboTime = 0.0f;
    }

    void update(float dt)
    {
        if (dt <= 0.0f || streak == 0)
        {
            return;
        }
        comboTime -= dt;
        if (comboTime <= 0.0f)
        {
            breakCombo();
        }
    }

    void recordDelivery(int reward)
    {
        if (comboEnabled)
        {
            constexpr int kMaxComboBonus = 15;
            ++streak;
            lastBonus = (std::min)(kMaxComboBonus, kBonusStep * (streak - 1));
            comboTime = kComboWindowSeconds;
            bonus += lastBonus;
        }
        score += reward + lastBonus;
    }

    void reset()
    {
        breakCombo();
        score = 0;
        bonus = 0;
    }

    int getScore() const { return score; }
    int getStreak() const { return streak; }
    int getBonus() const { return bonus; }
    int getLastBonus() const { return lastBonus; }
    float getComboTime() const { return comboTime; }

private:
    static constexpr float kComboWindowSeconds = 20.0f;
    static constexpr int kBonusStep = 5;

    bool comboEnabled = true;
    int score = 0;
    int streak = 0;
    int bonus = 0;
    int lastBonus = 0;
    float comboTime = 0.0f;
};
