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

    void recordDelivery(int baseReward, int specialBonus)
    {
        if (comboEnabled)
        {
            constexpr int kMaxComboBonus = 15;
            ++streak;
            lastBonus = (std::min)(kMaxComboBonus, kBonusStep * (streak - 1));
            comboTime = kComboWindowSeconds;
            bonus += lastBonus;
        }
        lastSpecialBonus = specialBonus;
        specialTotal += specialBonus;
        score += baseReward + specialBonus + lastBonus;
    }

    void reset()
    {
        breakCombo();
        score = 0;
        bonus = 0;
        specialTotal = 0;
        lastSpecialBonus = 0;
    }

    int getSpecialTotal() const { return specialTotal; }
    int getLastSpecialBonus() const { return lastSpecialBonus; }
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
    int specialTotal = 0;
    int lastSpecialBonus = 0;
    int streak = 0;
    int bonus = 0;
    int lastBonus = 0;
    float comboTime = 0.0f;
};
