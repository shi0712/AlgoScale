#include <bits/stdc++.h>
using namespace std;

struct State {
    int rx, ry;
    int b, t; // vertical x=C: [1,b] and [t,C]
    int l, r; // horizontal y=C: [1,l] and [r,C]
};

struct Move {
    int x, y;
    int b, t, l, r;
    bool valid = false;
};

struct Verifier {
    int C;
    int tieMode;
    long long nodes = 0;
    long long nodeLimit = 2500000;
    bool aborted = false;
    unordered_map<uint64_t, uint8_t> memo;

    Verifier(int c, int mode) : C(c), tieMode(mode) {
        memo.reserve(300000);
    }

    bool fullV(const State& s) const { return s.b + 1 >= s.t; }
    bool fullH(const State& s) const { return s.l + 1 >= s.r; }
    bool full(const State& s) const { return fullV(s) && fullH(s); }

    pair<int,int> needs(int z, int lo, int hi) const {
        if (lo + 1 >= hi) return {0,0};
        int lowNeed  = max(0, z + 1 - lo);
        int highNeed = max(0, hi - (z - 1));
        return {lowNeed, highNeed};
    }

    int needV(const State& s) const {
        auto p = needs(s.ry, s.b, s.t);
        return min(p.first, p.second);
    }

    int needH(const State& s) const {
        auto p = needs(s.rx, s.l, s.r);
        return min(p.first, p.second);
    }

    bool blackFrame(int x, int y, const State& s) const {
        if (x == C && (y <= s.b || y >= s.t)) return true;
        if (y == C && (x <= s.l || x >= s.r)) return true;
        return false;
    }

    Move choose(const State& s) const {
        Move mv;
        mv.b = s.b; mv.t = s.t; mv.l = s.l; mv.r = s.r;

        int nv = needV(s);
        int nh = needH(s);

        int marks = s.b + (C - s.t + 1) + s.l + (C - s.r + 1) - 1;
        int parity = marks & 1;

        int line;
        bool dangerV = (s.rx == C - 1 && nv > 0);
        bool dangerH = (s.ry == C - 1 && nh > 0);

        if (dangerV) {
            line = 0;
        } else if (dangerH) {
            line = 1;
        } else if (nv == 0 && nh > 0) {
            line = 1;
        } else if (nh == 0 && nv > 0) {
            line = 0;
        } else if (nv > 0 && nh > 0) {
            if (s.rx > s.ry) line = 0;
            else if (s.ry > s.rx) line = 1;
            else {
                if (tieMode == 1 && nv != nh) line = (nv > nh ? 0 : 1);
                else if (tieMode == 2) line = 0;
                else line = parity;
            }
        } else {
            int remV = max(0, s.t - s.b - 1);
            int remH = max(0, s.r - s.l - 1);
            if (fullV(s)) line = 1;
            else if (fullH(s)) line = 0;
            else if (remV > remH) line = 0;
            else if (remH > remV) line = 1;
            else if (tieMode == 2) line = 0;
            else line = parity;
        }

        if (line == 0 && fullV(s)) line = 1;
        if (line == 1 && fullH(s)) line = 0;
        if (line == 0 && fullV(s)) return mv;
        if (line == 1 && fullH(s)) return mv;

        bool useLow;
        if (line == 0) {
            auto p = needs(s.ry, s.b, s.t);
            int ln = p.first, hn = p.second;
            if (ln == 0 && hn == 0) useLow = true;
            else if (ln < hn) useLow = true;
            else if (hn < ln) useLow = false;
            else useLow = (parity == 0);

            if (useLow && s.b + 1 >= s.t) useLow = false;
            if (!useLow && s.t - 1 <= s.b) useLow = true;

            if (useLow) {
                mv.x = C;
                mv.y = s.b + 1;
                ++mv.b;
            } else {
                mv.x = C;
                mv.y = s.t - 1;
                --mv.t;
            }
        } else {
            auto p = needs(s.rx, s.l, s.r);
            int ln = p.first, hn = p.second;
            if (ln == 0 && hn == 0) useLow = true;
            else if (ln < hn) useLow = true;
            else if (hn < ln) useLow = false;
            else useLow = (parity == 0);

            if (useLow && s.l + 1 >= s.r) useLow = false;
            if (!useLow && s.r - 1 <= s.l) useLow = true;

            if (useLow) {
                mv.x = s.l + 1;
                mv.y = C;
                ++mv.l;
            } else {
                mv.x = s.r - 1;
                mv.y = C;
                --mv.r;
            }
        }

        mv.valid = true;
        return mv;
    }

    bool verify(const State& s) {
        if (full(s)) return true;

        uint64_t key = uint64_t(s.rx)
                     | (uint64_t(s.ry) << 8)
                     | (uint64_t(s.b) << 16)
                     | (uint64_t(s.t) << 24)
                     | (uint64_t(s.l) << 32)
                     | (uint64_t(s.r) << 40);

        auto it = memo.find(key);
        if (it != memo.end()) return it->second == 2;

        if (++nodes > nodeLimit) {
            aborted = true;
            return false;
        }

        Move mv = choose(s);
        if (!mv.valid) {
            memo[key] = 1;
            return false;
        }

        State ns{mv.b, mv.t, mv.l, mv.r};

        // Reject immediately if some move escapes through a white gap.
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                int nx = s.rx + dx;
                int ny = s.ry + dy;
                if (nx <= 0 || ny <= 0) continue;
                if (nx >= C || ny >= C) {
                    if (!blackFrame(nx, ny, s)) {
                        memo[key] = 1;
                        return false;
                    }
                }
            }
        }

        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                int nx = s.rx + dx;
                int ny = s.ry + dy;
                if (nx <= 0 || ny <= 0) continue;
                if (nx >= C || ny >= C) continue;

                State next{nx, ny, mv.b, mv.t, mv.l, mv.r};
                if (!verify(next)) {
                    if (aborted) return false;
                    memo[key] = 1;
                    return false;
                }
            }
        }

        memo[key] = 2;
        return true;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int sx, sy;
    if (!(cin >> sx >> sy)) return 0;

    int C = 43;
    int tieMode = 1;
    bool found = false;

    auto startTime = chrono::steady_clock::now();

    for (int candC = 43; candC <= 70 && !found; ++candC) {
        for (int mode : {1, 0, 2}) {
            double elapsed = chrono::duration<double>(
                chrono::steady_clock::now() - startTime).count();
            if (elapsed > 4.0) break;

            Verifier ver(candC, mode);
            bool ok = true;
            bool unknown = false;

            vector<pair<int,int>> firstMoves;
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = sx + dx;
                    int ny = sy + dy;
                    if (nx <= 0 || ny <= 0) continue;
                    if (nx >= candC || ny >= candC) continue;
                    firstMoves.push_back({nx, ny});
                }
            }

            for (auto [nx, ny] : firstMoves) {
                State st{nx, ny, 0, candC, 0, candC};
                if (!ver.verify(st)) {
                    if (ver.aborted) unknown = true;
                    else ok = false;
                    break;
                }
            }

            if (ok) {
                C = candC;
                tieMode = mode;
                found = true;
                break;
            }
            if (unknown) continue;
        }
        double elapsed = chrono::duration<double>(
            chrono::steady_clock::now() - startTime).count();
        if (elapsed > 4.0) break;
    }

    if (!found) {
        C = 150;
        tieMode = 1;
    }

    Verifier policy(C, tieMode);

    // First mark: the common corner of the two walls.
    cout << C << ' ' << C << '\n' << flush;
    int rx, ry;
    if (!(cin >> rx >> ry)) return 0;
    if (rx == 0 && ry == 0) return 0;

    State st{rx, ry, 0, C, 0, C};

    while (!policy.full(st)) {
        Move mv = policy.choose(st);
        if (!mv.valid) break;

        cout << mv.x << ' ' << mv.y << '\n' << flush;
        if (!(cin >> rx >> ry)) return 0;
        if (rx == 0 && ry == 0) return 0;

        st.rx = rx;
        st.ry = ry;
        st.b = mv.b;
        st.t = mv.t;
        st.l = mv.l;
        st.r = mv.r;
    }

    // The robot is now confined to [1,C-1] x [1,C-1].
    vector<vector<char>> black(C + 1, vector<char>(C + 1, false));
    for (int i = 1; i <= C; ++i) {
        black[i][C] = true;
        black[C][i] = true;
    }

    auto inside = [&](int x, int y) {
        return x >= 1 && x <= C - 1 && y >= 1 && y <= C - 1;
    };

    auto whiteDegree = [&](int x, int y) {
        int cnt = 0;
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                int nx = x + dx;
                int ny = y + dy;
                if (inside(nx, ny) && !black[nx][ny]) ++cnt;
            }
        }
        return cnt;
    };

    // Outside-in order, used as an additional candidate and fallback.
    vector<pair<int,int>> spiral;
    int left = 1, right = C - 1, top = 1, bottom = C - 1;
    while (left <= right && top <= bottom) {
        for (int x = left; x <= right; ++x) spiral.push_back({x, top});
        ++top;
        for (int y = top; y <= bottom; ++y) spiral.push_back({right, y});
        --right;
        if (top <= bottom) {
            for (int x = right; x >= left; --x) spiral.push_back({x, bottom});
            --bottom;
        }
        if (left <= right) {
            for (int y = bottom; y >= top; --y) spiral.push_back({left, y});
            ++left;
        }
    }
    size_t spiralPos = 0;

    while (true) {
        vector<pair<int,int>> candidates;
        candidates.push_back({rx, ry});

        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                int nx = rx + dx;
                int ny = ry + dy;
                if (inside(nx, ny) && !black[nx][ny])
                    candidates.push_back({nx, ny});
            }
        }

        while (spiralPos < spiral.size()) {
            auto [x, y] = spiral[spiralPos];
            if (black[x][y]) ++spiralPos;
            else {
                candidates.push_back({x, y});
                break;
            }
        }

        int bestWorst = INT_MAX;
        int bestSum = INT_MAX;
        int bestCurrent = INT_MAX;
        int bestDegree = INT_MIN;
        pair<int,int> bestMove = {-1,-1};

        for (auto [mx, my] : candidates) {
            if (!inside(mx, my) || black[mx][my]) continue;

            int degree = whiteDegree(mx, my);
            black[mx][my] = true;

            int worst = 0;
            int sum = 0;
            bool anyWhite = false;

            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = rx + dx;
                    int ny = ry + dy;
                    if (!inside(nx, ny)) continue;
                    if (black[nx][ny]) continue;

                    anyWhite = true;
                    int d = whiteDegree(nx, ny);
                    worst = max(worst, d);
                    sum += d;
                }
            }

            black[mx][my] = false;

            if (!anyWhite) {
                bestMove = {mx, my};
                bestWorst = -1;
                break;
            }

            int isCurrent = (mx == rx && my == ry) ? 1 : 0;
            if (worst < bestWorst ||
                (worst == bestWorst && sum < bestSum) ||
                (worst == bestWorst && sum == bestSum && isCurrent < bestCurrent) ||
                (worst == bestWorst && sum == bestSum && isCurrent == bestCurrent && degree > bestDegree)) {
                bestWorst = worst;
                bestSum = sum;
                bestCurrent = isCurrent;
                bestDegree = degree;
                bestMove = {mx, my};
            }
        }

        if (bestMove.first == -1) {
            while (spiralPos < spiral.size() && black[spiral[spiralPos].first][spiral[spiralPos].second])
                ++spiralPos;
            if (spiralPos >= spiral.size()) return 0;
            bestMove = spiral[spiralPos];
        }

        black[bestMove.first][bestMove.second] = true;
        cout << bestMove.first << ' ' << bestMove.second << '\n' << flush;

        if (!(cin >> rx >> ry)) return 0;
        if (rx == 0 && ry == 0) return 0;
    }
}
