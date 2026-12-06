#include <algorithm>
#include <array>
#include <cstdint>
#include <utility>
#include <vector>
#include "nqueens.h"

namespace {

struct PreplacedSolver {
    int n;
    uint32_t fullMask;

    std::array<uint32_t, 12> allowedMasks;
    std::array<int, 12> placement;

    std::vector<std::vector<int>> solutions;

    PreplacedSolver(
        int size,
        const std::array<int, 12>& fixed,
        uint32_t locked
    ) : n(size),
        fullMask((1u << size) - 1u) {

        placement.fill(-1);

        for (int row = 0; row < n; row++) {
            if (fixed[row] != -1) {
                allowedMasks[row] = 1u << fixed[row];
            } else {
                allowedMasks[row] = fullMask & ~locked;
            }
        }
    }

    void search(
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

            search(
                row + 1,
                columns | bit,
                ((diagLeft | bit) << 1) & fullMask,
                (diagRight | bit) >> 1
            );

            placement[row] = -1;
        }
    }
};

}

std::vector<std::vector<int>> solvePreplaced(
    int n,
    const std::vector<std::pair<int, int>>& preplaced
) {
    std::vector<std::vector<int>> emptyResult;

    if (n < 4 || n > 12) {
        return emptyResult;
    }

    std::array<int, 12> fixedCols;
    fixedCols.fill(-1);

    uint32_t usedColumns = 0;
    uint32_t usedDiag1 = 0;
    uint32_t usedDiag2 = 0;
    uint32_t lockedColumns = 0;

    for (const auto& queen : preplaced) {
        int row = queen.first;
        int col = queen.second;

        if (row < 0 || row >= n || col < 0 || col >= n) {
            return emptyResult;
        }

        if (fixedCols[row] == col) {
            continue;
        }

        if (fixedCols[row] != -1) {
            return emptyResult;
        }

        int d1 = row - col + n - 1;
        int d2 = row + col;

        uint32_t colBit = 1u << col;
        uint32_t d1Bit = 1u << d1;
        uint32_t d2Bit = 1u << d2;

        if ((usedColumns & colBit) ||
            (usedDiag1 & d1Bit) ||
            (usedDiag2 & d2Bit)) {
            return emptyResult;
        }

        fixedCols[row] = col;

        usedColumns |= colBit;
        usedDiag1 |= d1Bit;
        usedDiag2 |= d2Bit;

        lockedColumns |= colBit;
    }

    PreplacedSolver solver(n, fixedCols, lockedColumns);
    solver.search(0, 0, 0, 0);

    return std::move(solver.solutions);
}