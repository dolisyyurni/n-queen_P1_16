#include "nqueens.h"

#include <string>
#include <utility>
#include <vector>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O1")
#endif

namespace {

struct Normal {
  int n, d;
  unsigned reach[16];
  unsigned sides;
  int band;
  int cur[16];
  std::vector<std::vector<int>> out;

  void leaf() {
    unsigned long long key[8] = {};
    const int m = n - 1;
    for (int r = 0; r < n; ++r) {
      const unsigned long long c = cur[r], fc = m - cur[r], row = r,
                               fr = m - r;
      key[0] |= c << (4 * r);
      key[1] |= fc << (4 * r);
      key[2] |= c << (4 * fr);
      key[3] |= fc << (4 * fr);
      key[4] |= row << (4 * c);
      key[5] |= fr << (4 * c);
      key[6] |= row << (4 * fc);
      key[7] |= fr << (4 * fc);
    }
    for (int i = 1; d && i < 8; ++i)
      if (static_cast<int>(key[i] & 15) == d && key[i] < key[0]) return;
    for (int i = 0; i < 8; ++i) {
      bool seen = false;
      for (int j = 0; j < i; ++j) seen |= key[j] == key[i];
      if (seen) continue;
      out.emplace_back(n);
      std::vector<int>& board = out.back();
      for (int r = 0; r < n; ++r) board[r] = key[i] >> (4 * r) & 15;
      NQ_SNAPSHOT(nq::queensOf(board),
                  "solution " + std::to_string(out.size()));
    }
  }

  void fill(int row, unsigned cols, unsigned down, unsigned up) {
    for (unsigned avail = reach[row] & ~(cols | down | up); avail;
         avail &= avail - 1) {
      const unsigned bit = avail & -avail;
      cur[row] = __builtin_ctz(bit);
      if (row + 1 == n) {
        leaf();
        continue;
      }
      const unsigned c = cols | bit, d1 = (down | bit) << 1,
                     u1 = (up | bit) >> 1;
      if (row == band && (c & sides) != sides) continue;
      if (row + 2 < n && !(reach[row + 2] & ~(c | (d1 << 1) | (u1 >> 1))))
        continue;
      fill(row + 1, c, d1, u1);
    }
  }

  void run() {
    const unsigned full = (1u << n) - 1;
    sides = 1u | 1u << (n - 1);
    d = 0;
    band = -1;
    for (int j = 2; j < n - 1; ++j) {
      for (int r = 0; r < n; ++r)
        reach[r] = r >= 2 && r <= j ? full & ~2u : full;
      reach[0] = 1;
      reach[1] = 1u << j;
      fill(0, 0, 0, 0);
    }
    for (d = 1; 2 * d < n; ++d) {
      for (int r = 0; r < n; ++r)
        reach[r] = r < d || r >= n - d ? full & ~sides : full;
      reach[n - 1] &= (full >> d) & (full << d);
      reach[0] &= 1u << d;
      band = n - 1 - d;
      fill(0, 0, 0, 0);
    }
  }
};

}

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n < 1 || n > 16) return {};
  if (n == 1) return {{0}};
  Normal s;
  s.n = n;
  s.run();
  return std::move(s.out);
}
