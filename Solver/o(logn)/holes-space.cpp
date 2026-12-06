#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "nqueens.h"

namespace {

class HolesSolver {
private:
    int n;
    uint32_t fullMask;

    std::array<uint32_t, 12> allowedMasks;
    std::array<int, 12> placement;

    std::vector<std::vector<int>> solutions;

    void backtrack(
        int row,
        uint32_t columns,
        uint32_t diagLeft,
        uint32_t diagRight
    ) {
        if (row == n) {
            solutions.emplace_back(
                placement.begin(),
                placement.begin() + n
            );
            return;
        }

        uint32_t candidates = allowedMasks[row] &
            ~(columns | diagLeft | diagRight);

        while (candidates != 0) {
            uint32_t bit = candidates & (~candidates + 1u);
            candidates ^= bit;

            int col = __builtin_ctz(bit);
            placement[row] = col;

            uint32_t nextColumns = columns | bit;

            uint32_t nextLeft =
                ((diagLeft | bit) << 1) & fullMask;

            uint32_t nextRight =
                (diagRight | bit) >> 1;

            if (row + 2 < n) {
                uint32_t futureCandidates =
                    allowedMasks[row + 2] &
                    ~(nextColumns |
                      (nextLeft << 1) |
                      (nextRight >> 1));

                if (futureCandidates == 0) {
                    continue;
                }
            }

            backtrack(
                row + 1,
                nextColumns,
                nextLeft,
                nextRight
            );
        }
    }

public:
    HolesSolver(
        int size,
        const std::vector<std::string>& grid
    ) : n(size),
        fullMask((1u << size) - 1u) {

        allowedMasks.fill(0);

        for (int row = 0; row < n; row++) {
            uint32_t mask = fullMask;

            for (int col = 0; col < n; col++) {
                if (grid[row][col] == 'H') {
                    mask &= ~(1u << col);
                }
            }

            allowedMasks[row] = mask;
        }
    }

    std::vector<std::vector<int>> solve() {
        backtrack(0, 0, 0, 0);
        return std::move(solutions);
    }
};

}

std::vector<std::vector<int>> solveHoles(
    int n,
    const std::vector<std::string>& grid
) {
    if (n < 1 || n > 12 ||
        static_cast<int>(grid.size()) != n) {
        return {};
    }

    for (const auto& row : grid) {
        if (static_cast<int>(row.size()) != n) {
            return {};
        }
    }

    HolesSolver solver(n, grid);
    return solver.solve();
}