#pragma once

#include <string>
#include <vector>

// 交互与高亮共用同一个目标，避免相邻工位产生歧义。
struct StationTarget
{
    int row;
    int col;
    char tile;
};

class KitchenMap
{
public:
    using Grid = std::vector<std::string>;
    KitchenMap() = default;
    explicit KitchenMap(const Grid& cells) : grid(cells) {}

    int rows() const { return static_cast<int>(grid.size()); }
    int cols() const { return grid.empty() ? 0 : static_cast<int>(grid.front().size()); }
    bool empty() const { return grid.empty(); }
    int index(int row, int col) const { return row * cols() + col; }
    int rowOf(int pos) const { return pos / cols(); }
    int colOf(int pos) const { return pos % cols(); }
    bool hasCounters() const;
    bool isRectangular() const;
    bool isWalkable(int row, int col) const;
    char tile(int row, int col) const;
    int spawnIndex() const;
    StationTarget stationAt(int row, int col) const;
    StationTarget counterAt(int row, int col) const;
    void swapTiles(int first, int second);
    bool toggleWall(int pos);
    void shiftStations();
    std::string serialize() const;
    static KitchenMap decode(const std::string& data);

private:
    StationTarget adjacent(int row, int col, const std::string& tiles) const;
    Grid grid;
};
