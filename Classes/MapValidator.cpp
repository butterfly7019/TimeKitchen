#include "MapValidator.h"

#include <algorithm>
#include <queue>

std::string MapValidator::check(const KitchenMap& map, int level)
{
    if (!map.isRectangular() || map.rows() < 3 || map.cols() < 3)
    {
        return "地图必须是带外围墙的矩形";
    }
    std::string required = "SICHPOW";
    if (level == 3) required += 'J';
    if (level == 4) required += 'X';

    std::string cells;
    for (int r = 0; r < map.rows(); ++r)
    {
        for (int c = 0; c < map.cols(); ++c)
        {
            const char tile = map.tile(r, c);
            const bool edge = r == 0 || c == 0 || r == map.rows() - 1 || c == map.cols() - 1;
            if (edge && tile != '#')
            {
                return "外围必须全部为墙";
            }
            cells += tile;
        }
    }
    const std::string allowed = required + (level == 1 ? "#.B" : "#.");
    if (cells.find_first_not_of(allowed) != std::string::npos)
    {
        return "存在本关不支持的格子";
    }
    for (char tile : required)
    {
        if (std::count(cells.begin(), cells.end(), tile) != 1)
        {
            return "出生点及各必要工位必须各有一个";
        }
    }

    // 从出生点搜索可达地面，并记录玩家实际能选中的工位。
    std::queue<int> pending;
    std::vector<bool> seen(cells.size(), false);
    const int spawn = map.spawnIndex();
    pending.push(spawn);
    seen[spawn] = true;
    std::vector<bool> accessibleCounters(cells.size(), false);
    int reached = 0;
    std::string access;
    while (!pending.empty())
    {
        const int pos = pending.front();
        pending.pop();
        ++reached;
        access += map.stationAt(map.rowOf(pos), map.colOf(pos)).tile;
        // 逐格校验备餐台，不能只检查是否存在一个可达的台面。
        const auto counter = map.counterAt(map.rowOf(pos), map.colOf(pos));
        if (counter.row >= 0)
        {
            accessibleCounters[map.index(counter.row, counter.col)] = true;
        }
        // 外围已验证为墙，可行走格的四个邻居不会越界。
        for (int next : {pos - map.cols(), pos + 1, pos + map.cols(), pos - 1})
        {
            if (!seen[next] && map.isWalkable(map.rowOf(next), map.colOf(next)))
            {
                seen[next] = true;
                pending.push(next);
            }
        }
    }
    if (reached < 2 || reached != 1 + std::count(cells.begin(), cells.end(), '.'))
    {
        return "请连通所有空地，并保留双人出生空间";
    }
    if (std::count(accessibleCounters.begin(), accessibleCounters.end(), true) !=
        std::count(cells.begin(), cells.end(), 'B'))
    {
        return "存在无法存取食材的备餐台";
    }
    if (required.find_first_not_of(access, 1) != std::string::npos)
    {
        return "有工位无法选中，请调整周围站位";
    }
    return {};
}

KitchenMap MapValidator::upgradeWorkshop(const KitchenMap& oldMap)
{
    if (!oldMap.isRectangular()) return {};
    KitchenMap::Grid cells(oldMap.rows(), std::string(oldMap.cols(), '#'));
    for (int r = 0; r < oldMap.rows(); ++r)
    {
        for (int c = 0; c < oldMap.cols(); ++c)
        {
            cells[r][c] = oldMap.tile(r, c);
        }
    }
    // 若空地均会阻断通路，再尝试替换内部墙体。失败时不覆盖存档。
    for (char original : {'.', '#'})
    {
        for (int r = oldMap.rows() - 2; r >= 1; --r)
        {
            for (int c = 1; c < oldMap.cols() - 1; ++c)
            {
                if (cells[r][c] != original) continue;
                cells[r][c] = 'W';
                KitchenMap candidate(cells);
                if (check(candidate, 4).empty()) return candidate;
                cells[r][c] = original;
            }
        }
    }
    return {};
}
