#include <bits/stdc++.h>
using namespace std;

int n, W;
vector<unsigned char> vis;
int x, y;

static inline int idx(int px, int py) {
    return (py + n) * W + (px + n);
}

static inline bool inside(int px, int py) {
    return -n <= px && px <= n && -n <= py && py <= n;
}

static char read_reply() {
    char buf[2];
    ssize_t r = read(0, buf, 2);
    if (r == 2) return buf[0];
    if (r == 1) {
        char ch;
        while (read(0, &ch, 1) == 1 && ch != '\n') {}
        return buf[0];
    }
    exit(0);
}

static void send_move(char c) {
    char buf[2] = {c, '\n'};
    ssize_t w = write(1, buf, 2);
    if (w != 2) exit(0);
}

static inline int dx(char d) {
    if (d == '^') return 0;
    if (d == 'v') return 0;
    if (d == '>') return 1;
    return -1;
}

static inline int dy(char d) {
    if (d == '^') return 1;
    if (d == 'v') return -1;
    return 0;
}

static inline char left_turn(char d) {
    if (d == '^') return '<';
    if (d == '>') return '^';
    if (d == 'v') return '>';
    return 'v';
}

static inline char right_turn(char d) {
    if (d == '^') return '>';
    if (d == '>') return 'v';
    if (d == 'v') return '<';
    return '^';
}

static inline char opposite(char d) {
    if (d == '^') return 'v';
    if (d == 'v') return '^';
    if (d == '>') return '<';
    return '>';
}

int main() {
    if (scanf("%d", &n) != 1) return 0;
    fflush(stdout);

    W = 2 * n + 1;
    vis.assign((size_t)W * W, 0);

    vis[idx(0, 0)] = 1;

    send_move('^');
    char r = read_reply();
    if (r == 'G') return 0;

    char out_dir = r;
    x = 0;
    y = 1;
    vis[idx(0, 1)] = 1;

    int steps = 0;
    int interval = 100;
    bool stop_check = false;

    while (true) {
        if (!stop_check && steps >= interval) {
            // Try left side first.
            char d = left_turn(out_dir);
            int lx = x + dx(d);
            int ly = y + dy(d);

            if (inside(lx, ly)) {
                send_move(d);
                char rr = read_reply();

                if (rr == 'G') return 0;

                if (rr != '.') {
                    if (!vis[idx(lx, ly)]) {
                        vis[idx(lx, ly)] = 1;
                        x = lx;
                        y = ly;
                        out_dir = rr;
                        stop_check = true;
                        steps = 0;
                        goto follow;
                    }
                }

                send_move(opposite(d));
                (void)read_reply();
            }

            // Try right side.
            d = right_turn(out_dir);
            lx = x + dx(d);
            ly = y + dy(d);

            if (inside(lx, ly)) {
                send_move(d);
                char rr = read_reply();

                if (rr == 'G') return 0;

                if (rr != '.') {
                    if (!vis[idx(lx, ly)]) {
                        vis[idx(lx, ly)] = 1;
                        x = lx;
                        y = ly;
                        out_dir = rr;
                        stop_check = true;
                        steps = 0;
                        goto follow;
                    }
                }

                send_move(opposite(d));
                (void)read_reply();
            }

            steps = 0;
            if (interval < 1000000) interval *= 2;
        }

follow:
        {
            int nx = x + dx(out_dir);
            int ny = y + dy(out_dir);

            send_move(out_dir);
            char rr = read_reply();
            if (rr == 'G') return 0;

            x = nx;
            y = ny;
            vis[idx(x, y)] = 1;
            out_dir = rr;
            ++steps;
        }
    }

    return 0;
}
