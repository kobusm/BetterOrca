#ifndef slic3r_GUI_FilamentLayout_hpp_
#define slic3r_GUI_FilamentLayout_hpp_

#include <cstddef>
#include <vector>

namespace Slic3r { namespace GUI {

// One row of the filament list on the Prepare page, holding 0 based filament indexes.
struct FilamentRow
{
    static constexpr int EMPTY = -1;

    int  left{EMPTY};
    int  right{EMPTY};
    bool centered{false}; // `left` is alone in the middle of the row

    bool operator==(const FilamentRow &other) const { return left == other.left && right == other.right && centered == other.centered; }
};

// Where to show `count` filaments. Usually row by row. For an AMS lite, the first four are where its spools
// are, 1 and 2 down the left and 3 and 4 up the right, and a last one without a neighbour is centered below.
inline std::vector<FilamentRow> filament_rows(size_t count, bool ams_lite)
{
    const int n = int(count);
    std::vector<FilamentRow> rows;
    int next = 0;
    if (ams_lite && n > 1) {
        rows.push_back({0, n > 3 ? 3 : FilamentRow::EMPTY});
        rows.push_back({1, n > 2 ? 2 : FilamentRow::EMPTY});
        next = 4;
    }
    for (; next < n; next += 2) {
        const bool alone = next + 1 == n;
        rows.push_back({next, alone ? FilamentRow::EMPTY : next + 1, alone && ams_lite && n > 1});
    }
    return rows;
}

}} // namespace Slic3r::GUI

#endif
