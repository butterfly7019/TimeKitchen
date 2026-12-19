#include "KitchenMap.h"

#include <algorithm>
#include <sstream>
#include <utility>

bool KitchenMap::hasCounters() const
{
    return std::any_of(grid.begin(), grid.end(), [](const std::string& row) {
        return row.find('B') != std::string::npos;
    });
}

bool KitchenMap::isRectangular() const
{
    return !empty() && cols() > 0 &&
        std::all_of(grid.begin(), grid.end(), [this](const std::string& row) {
            return row.size() == grid.front().size();
        });
}

char KitchenMap::tile(int row, int col) const
{
    if (row < 0 || row >= rows() || col < 0 || col >= static_cast<int>(grid[row].size()))
    {
        return '\0';
    }
    return grid[row][col];
}

bool KitchenMap::isWalkable(int row, int col) const
{
    const char cell = tile(row, col);
    return cell == '.' || cell == 'S';
}

int KitchenMap::spawnIndex() const
{
    for (int r = 0; r < rows(); ++r)
    {
        const auto c = grid[r].find('S');
        if (c != std::string::npos)
        {
            return index(r, static_cast<int>(c));
        }
    }
    return -1;
}

StationTarget KitchenMap::stationAt(int row, int col) const
{
    // 同时靠近加工工位和备餐台时，保留原有加工键的行为。
    static const std::string stations = "ICHPOJXW";
    const auto target = adjacent(row, col, stations);
    return target.row >= 0 ? target : counterAt(row, col);
}

StationTarget KitchenMap::counterAt(int row, int col) const
{
    return adjacent(row, col, "B");
}

StationTarget KitchenMap::adjacent(int row, int col, const std::string& tiles) const
{
    // 按上、右、下、左选取首个工位，地图校验也遵循这个优先级。
    constexpr int offsets[][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
    for (const auto& offset : offsets)
    {
        const int r = row + offset[0];
        const int c = col + offset[1];
        const char cell = tile(r, c);
        if (tiles.find(cell) != std::string::npos)
        {
            return {r, c, cell};
        }
    }
    return {-1, -1, '\0'};
}

void KitchenMap::swapTiles(int first, int second)
{
    std::swap(grid[rowOf(first)][colOf(first)], grid[rowOf(second)][colOf(second)]);
}

bool KitchenMap::toggleWall(int pos)
{
    char& cell = grid[rowOf(pos)][colOf(pos)];
    if (cell != '.' && cell != '#')
    {
        return false;
    }
    cell = cell == '.' ? '#' : '.';
    return true;
}

void KitchenMap::shiftStations()
{
    for (auto& row : grid)
    {
        for (char& cell : row)
        {
            if (cell == 'I' || cell == 'C')
            {
                cell = cell == 'I' ? 'C' : 'I';
            }
        }
    }
}

std::string KitchenMap::serialize() const
{
    if (empty())
    {
        return {};
    }
    std::string data = "TK3:" + std::to_string(rows()) + ":" + std::to_string(cols()) + ":";
    for (const auto& row : grid)
    {
        data += row;
    }
    return data;
}

KitchenMap KitchenMap::decode(const std::string& data)
{
    // 旧存档只有连续的六行七列字符，不含尺寸。
    int height = 6;
    int width = 7;
    std::size_t offset = 0;
    if (data.compare(0, 4, "TK2:") == 0 || data.compare(0, 4, "TK3:") == 0)
    {
        std::istringstream input(data.substr(4));
        char a, b;
        if (!(input >> height >> a >> width >> b) || a != ':' || b != ':')
        {
            return {};
        }
        offset = 4 + static_cast<std::size_t>(input.tellg());
    }
    if (height < 3 || width < 3 || height > 12 || width > 14 ||
        data.size() != offset + static_cast<std::size_t>(height * width))
    {
        return {};
    }
    Grid cells;
    for (int row = 0; row < height; ++row)
    {
        cells.push_back(data.substr(offset + row * width, width));
    }
    return KitchenMap(cells);
}
