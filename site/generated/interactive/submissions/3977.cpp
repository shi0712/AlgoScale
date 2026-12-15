#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

static const int DX[4] = {0, 0, 1, -1};   // N, S, E, W
static const int DY[4] = {1, -1, 0, 0};
static const char DC[4] = {'^', 'v', '>', '<'};

static char inbuf[1 << 16];
static int inpos = 0, inlen = 0;

static inline char getRaw() {
    if (inpos >= inlen) {
        inlen = (int)read(0, inbuf, sizeof(inbuf));
        inpos = 0;
        if (inlen <= 0) exit(0);
    }
    return inbuf[inpos++];
}

static int readInt() {
    char c;
    do { c = getRaw(); } while (c < '0' || c > '9');
    int v = 0;
    while (c >= '0' && c <= '9') {
        v = v * 10 + (c - '0');
        c = getRaw();
    }
    return v;
}

static inline char readReply() {
    while (true) {
        char c = getRaw();
        if (c == 'G' || c == '^' || c == 'v' || c == '<' || c == '>' || c == '.')
            return c;
    }
}

static inline void sendDir(int d) {
    char out[2] = {DC[d], '\n'};
    ssize_t r = write(1, out, 2);
    (void)r;
}

int main() {
    int n = readInt();
    int R = 2 * n + 1;
    size_t cells = (size_t)R * (size_t)R;
    // -2: unqueried, -1: dot, >=0: next cell on path / compressed frontier
    vector<int> nxt(cells, -2);

    int pos = n * R + n;
    auto idOf = [R](int x, int y) { return y * R + x; };

    int center = pos;
    nxt[center] = center + R;  // first step is north
    int target = center + R;   // unqueried successor of center

    bool turned = false;
    int momentum = -1;
    int score = 1;
    const int SCORE_CAP = 4;
    long long moves = 0;
    long long gate = 2;

    auto charToDir = [](char c) -> int {
        if (c == '^') return 0;
        if (c == 'v') return 1;
        if (c == '>') return 2;
        return 3; // '<'
    };

    auto findFrontier = [&](int c) -> int {
        int cur = c;
        while (true) {
            int s = nxt[cur];
            if (s < 0) return cur;
            if (nxt[s] == -2) {
                int root = s;
                // path compression
                int u = c;
                while (true) {
                    int t = nxt[u];
                    if (t == root) break;
                    nxt[u] = root;
                    u = t;
                }
                return root;
            }
            cur = s;
        }
    };

    // Move one cell in direction d. Exits on G. Updates nxt/pos/moves.
    auto doMove = [&](int d) {
        int x = pos % R, y = pos / R;
        int nx = x + DX[d], ny = y + DY[d];
        int q = ny * R + nx;
        bool unq = (nxt[q] == -2);
        sendDir(d);
        ++moves;
        char ch = readReply();
        pos = q;
        if (ch == 'G') exit(0);
        if (unq) {
            if (ch == '.') {
                nxt[q] = -1;
            } else {
                if (ch != '^') turned = true;
                int nd = charToDir(ch);
                int sx = nx + DX[nd], sy = ny + DY[nd];
                nxt[q] = sy * R + sx;
            }
        }
    };

    while (true) {
        int x = pos % R, y = pos / R;
        bool isFoot = (nxt[pos] >= 0);
        bool gateok = turned || (moves >= gate);

        bool cond = false;
        int cnt = 0;
        if (isFoot && score > 0 && gateok) {
            for (int d = 0; d < 4; ++d) {
                int nx = x + DX[d], ny = y + DY[d];
                if (nx >= 0 && nx < R && ny >= 0 && ny < R) {
                    int q = ny * R + nx;
                    if (nxt[q] >= 0) ++cnt;
                }
            }
            cond = (cnt >= 1);
        }

        if (cond) {
            int F = findFrontier(pos);
            int cands[4], nc = 0;
            for (int d = 0; d < 4; ++d) {
                int nx = x + DX[d], ny = y + DY[d];
                if (nx >= 0 && nx < R && ny >= 0 && ny < R) {
                    int q = ny * R + nx;
                    if (nxt[q] == -2 && q != target && q != F) {
                        cands[nc++] = d;
                    }
                }
            }
            if (momentum != -1) {
                auto key = [&](int d) -> int {
                    if (d == momentum) return 0;
                    if (d == (momentum ^ 1)) return 2;
                    return 1;
                };
                for (int i = 1; i < nc; ++i) {
                    int v = cands[i];
                    int kv = key(v);
                    int j = i - 1;
                    while (j >= 0 && key(cands[j]) > kv) {
                        cands[j + 1] = cands[j];
                        --j;
                    }
                    cands[j + 1] = v;
                }
            }
            bool jumped = false;
            for (int ii = 0; ii < nc; ++ii) {
                int d = cands[ii];
                doMove(d);
                if (nxt[pos] == -1) { // dot
                    score -= 2;
                    int back = d ^ 1;
                    doMove(back);
                    if (score <= 0) break;
                } else { // footprint
                    ++score;
                    if (score > SCORE_CAP) score = SCORE_CAP;
                    momentum = d;
                    target = findFrontier(pos);
                    jumped = true;
                    break;
                }
            }
            if (jumped) continue;
        }

        // Move one step toward target (Manhattan).
        int tx = target % R, ty = target / R;
        int d;
        if (x < tx) d = 2;
        else if (x > tx) d = 3;
        else if (y < ty) d = 0;
        else if (y > ty) d = 1;
        else {
            // Should not happen: target is unqueried and pos is queried.
            // Fall back to following from pos if possible.
            target = findFrontier(pos);
            continue;
        }
        int nx = x + DX[d], ny = y + DY[d];
        int q = ny * R + nx;
        bool unq = (nxt[q] == -2);
        doMove(d);
        if (unq && pos == target) {
            target = findFrontier(pos);
        }
    }
    return 0;
}
