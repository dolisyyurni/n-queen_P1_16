#include "nqueens.h"

#include <string>
#include <utility>
#include <vector>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O1")
#endif

#if defined(__x86_64__)
#define NQ_FAST __attribute__((target("popcnt")))
#else
#define NQ_FAST
#endif

namespace {

struct Rows {
  int n;
  bool mirror;
  const unsigned* allowed;
  unsigned reach[31];
  int cur[31];
  std::vector<std::vector<int>> out;

  void emit() {
    out.emplace_back(cur, cur + n);
    NQ_SNAPSHOT(nq::queensOf(out.back()),
                "solution " + std::to_string(out.size()));
  }

  void leaf() {
    if (!mirror) return emit();
    unsigned ok = 1, okFlip = 1;
    for (int r = 0; r < n; ++r) {
      ok &= allowed[r] >> cur[r];
      okFlip &= allowed[r] >> (n - 1 - cur[r]);
    }
    if (ok) emit();
    if (okFlip && 2 * cur[0] + 1 != n) {
      for (int r = 0; r < n; ++r) cur[r] = n - 1 - cur[r];
      emit();
      for (int r = 0; r < n; ++r) cur[r] = n - 1 - cur[r];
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
      const unsigned c = cols | bit, d = (down | bit) << 1,
                     u = (up | bit) >> 1;
      if (row + 2 < n && !(reach[row + 2] & ~(c | (d << 1) | (u >> 1))))
        continue;
      fill(row + 1, c, d, u);
    }
  }
};

std::vector<std::vector<int>> solveMasked(int n, const unsigned* allowed) {
  Rows s;
  s.n = n;
  s.allowed = allowed;
  unsigned colUnion = 0;
  double kept = 1;
  for (int r = 0; r < n; ++r) {
    if (!allowed[r]) return {};
    colUnion |= allowed[r];
    unsigned flip = 0;
    for (int c = 0; c < n; ++c) flip |= (allowed[r] >> c & 1u) << (n - 1 - c);
    s.reach[r] = allowed[r] | flip;
    kept *= static_cast<double>(__builtin_popcount(allowed[r])) /
            __builtin_popcount(s.reach[r]);
  }
  if (colUnion != (1u << n) - 1) return {};
  s.mirror = kept > 0.5;
  if (s.mirror)
    s.reach[0] &= (1u << ((n + 1) / 2)) - 1;
  else
    for (int r = 0; r < n; ++r) s.reach[r] = allowed[r];
  s.fill(0, 0, 0, 0);
  return std::move(s.out);
}

struct Walled {
  using Word = unsigned long long;
  using Board = std::vector<std::pair<int, int>>;
  static const int kDirs = 4, kWords = 3, kAll = kDirs * kWords;

  Word open[kAll] = {};
  Word attack[144][kAll];
  unsigned char cellAt[kDirs][kWords * 64];
  unsigned char bitOf[144][kDirs];
  unsigned char path[144];
  Word part[144][kAll];
  int goal[145] = {};
  int parts = 0, stage = 0;
  bool collect = false;
  int best = 0;
  std::vector<Board> answers;

  __attribute__((cold)) void build(int n, const std::vector<std::string>& grid) {
    const int step[kDirs][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
    auto inside = [n](int r, int c) { return r >= 0 && r < n && c >= 0 && c < n; };
    auto isOpen = [&](int r, int c) { return inside(r, c) && grid[r][c] != 'W'; };
    for (int d = 0; d < kDirs; ++d) {
      const int dr = step[d][0], dc = step[d][1];
      int used[kWords] = {};
      for (int len = n; len > 0; --len)
        for (int r = 0; r < n; ++r)
          for (int c = 0; c < n; ++c) {
            if (inside(r - dr, c - dc)) continue;
            int size = 1;
            while (inside(r + size * dr, c + size * dc)) ++size;
            if (size != len) continue;
            int w = 0;
            while (used[w] + len + 1 > 64) ++w;
            for (int i = 0; i < len; ++i) {
              const int y = r + i * dr, x = c + i * dc;
              if (!isOpen(y, x)) continue;
              const int v = y * 12 + x, b = w * 64 + used[w] + i;
              open[d * kWords + w] |= 1ULL << (b % 64);
              cellAt[d][b] = static_cast<unsigned char>(v);
              bitOf[v][d] = static_cast<unsigned char>(b);
            }
            used[w] += len + 1;
          }
    }
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c) {
        if (!isOpen(r, c)) continue;
        Word* mask = attack[r * 12 + c];
        for (int i = 0; i < kAll; ++i) mask[i] = 0;
        toggle(mask, r * 12 + c);
        for (int d = 0; d < kDirs; ++d)
          for (int sign = -1; sign <= 1; sign += 2) {
            const int dr = sign * step[d][0], dc = sign * step[d][1];
            for (int y = r + dr, x = c + dc; isOpen(y, x); y += dr, x += dc)
              toggle(mask, y * 12 + x);
          }
      }
  }

  void toggle(Word* mask, int v) const {
    for (int d = 0; d < kDirs; ++d)
      mask[d * kWords + bitOf[v][d] / 64] ^= 1ULL << (bitOf[v][d] % 64);
  }

  void load(Word* left, int i) const {
    for (int k = 0; k < kAll; ++k) left[k] = part[i][k];
  }

  void record(int count) {
    if (!collect) {
      if (count > best) best = count;
      return;
    }
    if (count < goal[stage + 1]) return;
    if (stage + 1 < parts) {
      Word left[kAll];
      load(left, ++stage);
      search(left, count);
      --stage;
      return;
    }
    Word mark[kWords] = {};
    for (int i = 0; i < count; ++i) {
      const int b = bitOf[path[i]][0];
      mark[b / 64] |= 1ULL << (b % 64);
    }
    answers.emplace_back();
    Board& board = answers.back();
    board.reserve(count);
    for (int w = 0; w < kWords; ++w)
      for (Word m = mark[w]; m; m &= m - 1) {
        const int v = cellAt[0][w * 64 + __builtin_ctzll(m)];
        board.emplace_back(v / 12, v % 12);
      }
    NQ_SNAPSHOT(board, "best board: " + std::to_string(count) + " queens");
  }

  __attribute__((cold)) void takeComponent(Word* todo) {
    Word* cellsOfPart = part[parts];
    for (int i = 0; i < kAll; ++i) cellsOfPart[i] = 0;
    const int w = todo[0] ? 0 : todo[1] ? 1 : 2;
    int stack[144], top = 0;
    stack[top++] = cellAt[0][w * 64 + __builtin_ctzll(todo[w])];
    todo[w] &= todo[w] - 1;
    while (top) {
      const int v = stack[--top];
      toggle(cellsOfPart, v);
      for (int k = 0; k < kWords; ++k) {
        Word m = attack[v][k] & todo[k];
        todo[k] ^= m;
        for (; m; m &= m - 1)
          stack[top++] = cellAt[0][k * 64 + __builtin_ctzll(m)];
      }
    }
  }

  void run() {
    Word todo[kWords] = {open[0], open[1], open[2]};
    Word left[kAll];
    while (todo[0] | todo[1] | todo[2]) {
      takeComponent(todo);
      load(left, parts);
      best = 0;
      search(left, 0);
      goal[parts + 1] = goal[parts] + best;
      ++parts;
    }
    if (!parts) return;
    collect = true;
    load(left, 0);
    search(left, 0);
  }

  NQ_FAST void search(Word* left, int count) {
    for (;;) {
      if (!(left[0] | left[1] | left[2])) return record(count);
      const int target = collect ? goal[stage + 1] : best + 1;
      const int need = target > count ? target - count : 1;

      int dir = 0, fewest = 1000;
      for (int d = 0; d < kDirs; ++d) {
        int live = 0;
        for (int i = d * kWords; i < d * kWords + kWords; ++i)
          live += __builtin_popcountll((left[i] + open[i]) & ~open[i]);
        if (live < need) return;
        if (live < fewest) fewest = live, dir = d;
      }

      Word segment = 0;
      int word = 0, size = 255;
      for (int w = 0; w < kWords && size > 1; ++w) {
        const Word x = left[dir * kWords + w];
        if (!x) continue;
        const Word cells = open[dir * kWords + w], gap = ~cells;
        const Word first = cells & ~(cells << 1);
        Word y = x, filled = (x + cells) & gap;
        for (int k = 1; k < size; ++k) {
          y &= (y | gap) - first;
          const Word still = (y + cells) & gap;
            if (still != filled) {
            const Word end = (filled & ~still) & -(filled & ~still);
            const Word before = gap & (end - 1);
            segment = x & (end - 1);
            if (before) segment &= ~0ULL << (63 - __builtin_clzll(before));
            word = w;
            size = k;
            break;
          }
        }
      }

      const bool mustFill = fewest == need;
      const unsigned char* cells = cellAt[dir] + word * 64;
      Word choices = segment;
      if (mustFill && size == 1) {
        const int v = cells[__builtin_ctzll(choices)];
        path[count++] = static_cast<unsigned char>(v);
        for (int i = 0; i < kAll; ++i) left[i] &= ~attack[v][i];
        continue;
      }
      for (; choices; choices &= choices - 1) {
        const int v = cells[__builtin_ctzll(choices)];
        Word next[kAll];
        for (int i = 0; i < kAll; ++i) next[i] = left[i] & ~attack[v][i];
        path[count] = static_cast<unsigned char>(v);
        search(next, count + 1);
      }
      if (mustFill) return;
      for (; segment; segment &= segment - 1)
        toggle(left, cells[__builtin_ctzll(segment)]);
    }
  }
};

}

std::vector<std::vector<int>> solveNQueens(int n) {
  if (n < 1 || n > 31) return {};
  unsigned allowed[31];
  for (int r = 0; r < n; ++r) allowed[r] = (1u << n) - 1;
  return solveMasked(n, allowed);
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
  return solveMasked(n, allowed);
}

std::vector<std::vector<int>> solveHoles(
    int n, const std::vector<std::string>& grid) {
  if (n < 1 || n > 31 || static_cast<int>(grid.size()) != n) return {};
  unsigned allowed[31];
  for (int r = 0; r < n; ++r) {
    if (static_cast<int>(grid[r].size()) != n) return {};
    allowed[r] = 0;
    for (int c = 0; c < n; ++c)
      if (grid[r][c] != 'H') allowed[r] |= 1u << c;
  }
  return solveMasked(n, allowed);
}

std::vector<std::vector<std::pair<int, int>>> solveWalled(
    int n, const std::vector<std::string>& grid) {
  if (n < 1 || n > 12 || static_cast<int>(grid.size()) != n) return {};
  for (const auto& line : grid)
    if (static_cast<int>(line.size()) != n) return {};
  Walled solver;
  solver.build(n, grid);
  solver.run();
  return std::move(solver.answers);
}
