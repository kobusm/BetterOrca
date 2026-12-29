#include <catch2/catch_test_macros.hpp>

#include <slic3r/GUI/FilamentLayout.hpp>

#include <vector>

using namespace Slic3r::GUI;
using Rows = std::vector<FilamentRow>;

static constexpr int NONE = FilamentRow::EMPTY;

TEST_CASE("Filaments are shown where the spools of an AMS lite are", "[FilamentLayout]")
{
    CHECK(filament_rows(4, true) == Rows{{0, 3}, {1, 2}});
    CHECK(filament_rows(5, true) == Rows{{0, 3}, {1, 2}, {4, NONE, true}});
    CHECK(filament_rows(7, true) == Rows{{0, 3}, {1, 2}, {4, 5}, {6, NONE, true}});
    // With fewer filaments, each still keeps the place of its spool.
    CHECK(filament_rows(3, true) == Rows{{0, NONE}, {1, 2}});
    CHECK(filament_rows(2, true) == Rows{{0, NONE}, {1, NONE}});
    CHECK(filament_rows(1, true) == Rows{{0, NONE}});
}

TEST_CASE("Without an AMS lite filaments are shown row by row", "[FilamentLayout]")
{
    CHECK(filament_rows(1, false) == Rows{{0, NONE}});
    CHECK(filament_rows(4, false) == Rows{{0, 1}, {2, 3}});
    CHECK(filament_rows(5, false) == Rows{{0, 1}, {2, 3}, {4, NONE}});
}

TEST_CASE("Every filament is shown exactly once", "[FilamentLayout]")
{
    for (const bool ams_lite : {true, false})
        for (int count = 1; count <= 64; ++count) {
            CAPTURE(ams_lite, count);
            std::vector<int> seen(count, 0);
            for (const FilamentRow &row : filament_rows(count, ams_lite))
                for (const int idx : {row.left, row.right})
                    if (idx != NONE)
                        ++seen.at(idx);
            CHECK(seen == std::vector<int>(count, 1));
        }
}
