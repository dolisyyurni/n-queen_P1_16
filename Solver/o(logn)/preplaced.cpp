#include "nqueens.h"

#include <string>
#include <utility>
#include <vector>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O1")
#endif

#if defined(__GNUC__) && !defined(__clang__)
#define NQ_O2 __attribute__((optimize("O2")))
#else
#define NQ_O2
#endif

namespace {

struct Preplaced {
  int n, k = 0, view = 0;
  int row[31], cur[31], gap[31];
  unsigned open[31];
  std::vector<std::vector<int>> out;

  void emit() {
    if (out.empty()) out.reserve(16);
    if (!view) {
      out.emplace_back(cur, cur + n);
    } else {
      out.emplace_back(n);
      int* board = out.back().data();
      for (int r = 0; r < n; ++r) {
        const int c = cur[r], s = view & 1 ? n - 1 - r : r;
        if (view & 2)
          board[c] = s;
        else
          board[s] = c;
      }
    }
    NQ_SNAPSHOT(nq::queensOf(out.back()),
                "solution " + std::to_string(out.size()));
  }

  void choose(const unsigned* allowed, unsigned used, int empty) {
    const int views = empty >= 8 ? 4 : 1;
    double bestCost = 0;
    for (int v = 0; v < views; ++v) {
      unsigned seen[31], taken = 0;
      if (views == 1) {
        for (int r = 0; r < n; ++r) seen[r] = allowed[r];
        taken = used;
      } else {
        for (int r = 0; r < n; ++r) seen[r] = 0;
        for (int r = 0; r < n; ++r)
          for (unsigned m = allowed[r]; m; m &= m - 1) {
            const int c = __builtin_ctz(m);
            const int a = v & 2 ? c : r, b = v & 2 ? r : c;
            const int s = v & 1 ? n - 1 - a : a;
            seen[s] |= 1u << b;
            if (used >> r & 1) taken |= 1u << s;
          }
      }
      double cost = 0, product = 1;
      int left = empty;
      for (int r = 0; r < n; ++r)
        if (!(taken >> r & 1)) {
          product *= __builtin_popcount(seen[r]) * double(left--) / n;
          cost += product;
        }
      if (v && cost >= bestCost) continue;
      bestCost = cost;
      view = v;
      k = 0;
      for (int r = 0; r < n; ++r)
        if (taken >> r & 1) {
          cur[r] = __builtin_ctz(seen[r]);
        } else {
          row[k] = r;
          open[k++] = seen[r];
        }
    }
  }

  NQ_O2 void fill(int i, unsigned cols, unsigned down, unsigned up) {
    for (unsigned avail = open[i] & ~(cols | down | up); avail;
         avail &= avail - 1) {
      const unsigned bit = avail & -avail;
      cur[row[i]] = __builtin_ctz(bit);
      const unsigned c = cols | bit, d = (down | bit) << gap[i],
                     u = (up | bit) >> gap[i];
      const unsigned next = open[i + 1] & ~(c | d | u);
      if (!next) continue;
      if (i + 2 == k) {
        cur[row[i + 1]] = __builtin_ctz(next);
        emit();
        continue;
      }
      if (!(open[i + 2] & ~(c | (d << gap[i + 1]) | (u >> gap[i + 1]))))
        continue;
      fill(i + 1, c, d, u);
    }
  }

  void run() {
    for (int i = 0; i < k; ++i)
      if (!open[i]) return;
    for (int i = 0; i + 1 < k; ++i) gap[i] = row[i + 1] - row[i];
    if (k == 0) {
      emit();
    } else if (k == 1) {
      for (unsigned m = open[0]; m; m &= m - 1) {
        cur[row[0]] = __builtin_ctz(m);
        emit();
      }
    } else {
      fill(0, 0, 0, 0);
    }
  }
};

} 

std::vector<std::vector<int>> solvePreplaced(
    int n, const std::vector<std::pair<int, int>>& fixed) {
  if (n < 1 || n > 31) return {};
  unsigned allowed[31];
  for (int r = 0; r < n; ++r) allowed[r] = (1u << n) - 1;

  unsigned usedRows = 0;
  for (const auto& q : fixed) {
    const int row = q.first, col = q.second;
    if (row < 0 || row >= n || col < 0 || col >= n) return {};
    const unsigned bit = 1u << col;
    if ((usedRows >> row & 1) || !(allowed[row] & bit)) return {};
    usedRows |= 1u << row;
    for (int r = 0; r < n; ++r) {
      const int d = r > row ? r - row : row - r;
      if (d) allowed[r] &= ~(bit | (bit << d) | (bit >> d));
    }
    allowed[row] = bit;
  }
  Preplaced s;
  s.n = n;
  s.choose(allowed, usedRows, n - static_cast<int>(fixed.size()));
  s.run();
  return std::move(s.out);
}
