#pragma once

#include <algorithm>

struct GameStatistics
{
    int deliveries[2] = {};
    int bestStreak = 0;
    int burnt = 0;

    void recordDelivery(bool second, int streak)
    {
        ++deliveries[second ? 1 : 0];
        bestStreak = (std::max)(bestStreak, streak);
    }

    // 分数是整数，星级门槛向上取整，图例与实际判定共用。
    static int threshold(int target, int stars)
    {
        return (target * (stars + 3) + 3) / 4;
    }

    static int rating(int score, int target)
    {
        if (target <= 0) return 0;
        for (int i = 3; i >= 1; --i)
            if (score >= threshold(target, i)) return i;
        return 0;
    }
};
