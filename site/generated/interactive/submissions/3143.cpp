#include <bits/stdc++.h>
using namespace std;

static int n, W;
static vector<unsigned char> cell, mark;
static int X = 0, Y = 0;
static long long moves = 0;

static const int dx[4] = {0, -1, 0, 1};
static const int dy[4] = {1, 0, -1, 0};
static const char dc[4] = {'^', '<', 'v', '>'};
static const int opp[4] = {2, 3, 0, 1};

static int incoming = -1;
static int run_len = 0;
static int turn_gap = 0;
static int last_sign = 0;
static int hint1 = -1, hint2 = -1;
static long long credit = 16;
static int fail_streak = 0;
static int ray_len = 1;

static bool inside(int x, int y) {
    return x >= -n && x <= n && y >= -n && y <= n;
}

static int id(int x, int y) {
    return (y + n) * W + (x + n);
}

static int arrow_at(int x, int y) {
    if (!inside(x, y)) return -1;
    int t = cell[id(x, y)] & 7;
    return t >= 2 ? t - 2 : -1;
}

static char go(int d) {
    int nx = X + dx[d];
    int ny = Y + dy[d];
    if (!inside(nx, ny)) exit(0);

    cout << dc[d] << '\n' << flush;

    string s;
    if (!(cin >> s)) exit(0);
    if (s == "-1") exit(0);

    char c = s[0];
    X = nx;
    Y = ny;
    ++moves;

    if (c == 'G') exit(0);

    int i = id(X, Y);
    if (c == '.') {
        cell[i] = static_cast<unsigned char>((cell[i] & 0xF8) | 1);
    } else {
        int k = -1;
        for (int j = 0; j < 4; ++j) {
            if (c == dc[j]) {
                k = j;
                break;
            }
        }
        if (k < 0) exit(0);
        cell[i] = static_cast<unsigned char>((cell[i] & 0xF8) | (2 + k));
    }
    return c;
}

static int infer_incoming() {
    for (int k = 0; k < 4; ++k) {
        int qx = X + dx[k];
        int qy = Y + dy[k];
        if (inside(qx, qy) && arrow_at(qx, qy) == opp[k]) {
            return opp[k];
        }
    }
    return -1;
}

static bool is_predecessor_direction(int d) {
    if (incoming >= 0 && d == opp[incoming]) return true;
    int qx = X + dx[d];
    int qy = Y + dy[d];
    return inside(qx, qy) && arrow_at(qx, qy) == opp[d];
}

static void jump() {
    incoming = -1;
    run_len = 0;
    turn_gap = 0;
    last_sign = 0;
    hint1 = hint2 = -1;
    fail_streak = 0;
    ray_len = 1;
}

static bool probe(int d, int len) {
    int steps = 0;

    for (int i = 0; i < len; ++i) {
        if (!inside(X + dx[d], Y + dy[d])) break;
        char c = go(d);
        ++steps;
        if (c != '.' && !(mark[id(X, Y)] & 1)) return true;
    }

    for (int i = 0; i < steps; ++i) {
        char c = go(opp[d]);
        if (c != '.' && !(mark[id(X, Y)] & 1)) return true;
    }
    return false;
}

static bool square_probe(int r) {
    int x0 = X, y0 = Y;
    int xmin = max(-n, x0 - r);
    int xmax = min(n, x0 + r);
    int ymin = max(-n, y0 - r);
    int ymax = min(n, y0 + r);

    vector<int> route;
    vector<int> connector;
    int cx = x0, cy = y0;

    auto go_to = [&](int tx, int ty) {
        while (cx < tx) {
            route.push_back(3);
            ++cx;
        }
        while (cx > tx) {
            route.push_back(1);
            --cx;
        }
        while (cy < ty) {
            route.push_back(0);
            ++cy;
        }
        while (cy > ty) {
            route.push_back(2);
            --cy;
        }
    };

    go_to(xmin, ymin);
    connector = route;

    go_to(xmax, ymin);
    go_to(xmax, ymax);
    go_to(xmin, ymax);
    go_to(xmin, ymin);

    for (int i = static_cast<int>(connector.size()) - 1; i >= 0; --i) {
        route.push_back(opp[connector[i]]);
    }

    for (int d : route) {
        char c = go(d);
        if (c != '.' && !(mark[id(X, Y)] & 1)) return true;
    }
    return false;
}

static bool attempt(int d, int wanted) {
    int here = arrow_at(X, Y);
    if (d < 0 || d == here) return false;
    if (!inside(X + dx[d], Y + dy[d])) return false;

    int i = id(X, Y);
    if (cell[i] & (1 << (4 + d))) return false;
    if (is_predecessor_direction(d)) return false;
    if (credit < 2) return false;

    int len = wanted;
    long long cap = credit / 2;
    if (static_cast<long long>(len) > cap) len = static_cast<int>(cap);
    if (len < 1) return false;

    cell[i] = static_cast<unsigned char>(cell[i] | (1 << (4 + d)));

    long long before = moves;
    bool found = probe(d, len);
    long long cost = moves - before;

    if (cost >= credit) credit = 0;
    else credit -= cost;

    if (found) {
        credit += cost + 4;
        jump();
        return true;
    }

    ++fail_streak;
    int e = min(7, fail_streak / 2);
    ray_len = 1 << e;
    return false;
}

static bool attempt_square(int r) {
    int i = id(X, Y);
    if (mark[i] & 2) return false;
    if (credit < 12LL * r) return false;

    mark[i] = static_cast<unsigned char>(mark[i] | 2);

    long long before = moves;
    bool found = square_probe(r);
    long long cost = moves - before;

    if (cost >= credit) credit = 0;
    else credit -= cost;

    if (found) {
        credit += cost + 4;
        jump();
        return true;
    }

    ++fail_streak;
    int e = min(7, fail_streak / 2);
    ray_len = 1 << e;
    return false;
}

static void fallback_scan() {
    for (int yy = -n; yy <= n; ++yy) {
        while (Y < yy) {
            char c = go(0);
            if (c != '.') return;
        }
        while (Y > yy) {
            char c = go(2);
            if (c != '.') return;
        }

        bool left_to_right = ((yy + n) & 1) == 0;
        int target = left_to_right ? n : -n;

        while (X < target) {
            char c = go(3);
            if (c != '.') return;
        }
        while (X > target) {
            char c = go(1);
            if (c != '.') return;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    W = 2 * n + 1;
    cell.assign(static_cast<size_t>(W) * W, 0);
    mark.assign(static_cast<size_t>(W) * W, 0);

    cell[id(0, 0)] = 2;
    mark[id(0, 0)] = 1;

    while (true) {
        int d = arrow_at(X, Y);

        if (d < 0) {
            fallback_scan();
            jump();
            continue;
        }

        if (incoming < 0) incoming = infer_incoming();

        bool is_turn = incoming >= 0 && incoming != d;

        if (is_turn) {
            int diff = (d - incoming + 4) % 4;
            int sign = diff == 1 ? 1 : 3;
            bool same = last_sign != 0 && last_sign == sign;
            bool do_probe = same || turn_gap >= 6;

            if (do_probe) {
                if (attempt(incoming, ray_len)) continue;
                if (attempt(opp[d], max(1, ray_len / 2))) continue;

                if (same && fail_streak >= 2) {
                    int r = 1 << min(5, fail_streak / 2);
                    if (attempt_square(r)) continue;
                }
            }

            last_sign = sign;
            hint1 = incoming;
            hint2 = opp[d];
            turn_gap = 0;
        } else {
            bool trigger = false;
            if (incoming >= 0) {
                trigger = run_len >= 3 && run_len % 3 == 0;
            } else {
                trigger = turn_gap >= 3 && turn_gap % 3 == 0;
            }

            if (trigger) {
                vector<int> candidates;
                auto add = [&](int k) {
                    if (k < 0 || k == d) return;
                    for (int q : candidates) {
                        if (q == k) return;
                    }
                    candidates.push_back(k);
                };

                add(hint1);
                add(hint2);
                add((d + 1) % 4);
                add((d + 3) % 4);
                if (incoming < 0) add(opp[d]);

                for (int k : candidates) {
                    if (attempt(k, ray_len)) {
                        break;
                    }
                }
                if (arrow_at(X, Y) >= 0 && incoming < 0) {
                    incoming = infer_incoming();
                }
                if (incoming < 0 && cell[id(X, Y)] & 0xF0) {
                    continue;
                }
            }
        }

        mark[id(X, Y)] = static_cast<unsigned char>(mark[id(X, Y)] | 1);

        int old_incoming = incoming;
        char c = go(d);

        incoming = d;
        if (old_incoming == d) ++run_len;
        else run_len = 1;
        ++turn_gap;
        ++credit;

        if (c == '.') {
            jump();
        }
    }
}
