#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;

struct Node {
    u64 l, r, base;
    int bit;
};

static u64 ask(u64 l, u64 r) {
    cout << "xor " << l << ' ' << r << '\n' << flush;
    long long v;
    if (!(cin >> v) || v < 0) exit(0);
    return static_cast<u64>(v);
}

static u64 xor_upto(u64 x) {
    switch (x & 3ULL) {
        case 0: return x;
        case 1: return 1;
        case 2: return x + 1;
        default: return 0;
    }
}

static u64 range_xor(u64 l, u64 r) {
    return xor_upto(r) ^ xor_upto(l - 1);
}

static u64 node_size(const Node& a) {
    return a.l <= a.r ? a.r - a.l + 1 : 0;
}

static void split_node(const Node& cur, Node& lo, Node& hi) {
    u64 half = 1ULL << cur.bit;
    u64 mid = cur.base + half;
    lo = {cur.l, min(cur.r, mid - 1), cur.base, cur.bit - 1};
    hi = {max(cur.l, mid), cur.r, mid, cur.bit - 1};
}

static void print_answer(u64 a, u64 b, u64 c) {
    cout << "ans " << a << ' ' << b << ' ' << c << '\n' << flush;
}

static pair<u64, u64> solve_pair(Node cur, u64 x) {
    while (true) {
        u64 len = node_size(cur);

        if (len == 2) return {cur.l, cur.r};

        if (len == 3) {
            u64 missing = range_xor(cur.l, cur.r) ^ x;
            u64 vals[3] = {cur.l, cur.l + 1, cur.l + 2};
            u64 a = 0, b = 0;
            int cnt = 0;
            for (u64 v : vals) {
                if (v != missing) {
                    if (cnt == 0) a = v;
                    else b = v;
                    ++cnt;
                }
            }
            return {a, b};
        }

        Node lo, hi;
        split_node(cur, lo, hi);

        if (node_size(lo) == 0) {
            cur = hi;
            continue;
        }
        if (node_size(hi) == 0) {
            cur = lo;
            continue;
        }

        bool xbit = (x >> cur.bit) & 1ULL;

        if (xbit) {
            Node q = node_size(lo) <= node_size(hi) ? lo : hi;
            u64 h;
            if (node_size(q) == 1) h = q.l;
            else h = ask(q.l, q.r);
            return {h, x ^ h};
        }

        bool take_lo = node_size(lo) <= node_size(hi);
        Node q = take_lo ? lo : hi;
        Node o = take_lo ? hi : lo;

        u64 y;
        if (node_size(q) < 2) {
            y = 0;
        } else if (node_size(q) == 2 && node_size(o) < 2) {
            y = range_xor(q.l, q.r);
        } else {
            y = ask(q.l, q.r);
        }

        if (y == 0) cur = o;
        else cur = q;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    long long input_n;
    if (!(cin >> input_n) || input_n < 3) return 0;
    u64 n = static_cast<u64>(input_n);

    int top = 63 - __builtin_clzll(n);
    u64 total_xor = ask(1, n);

    Node cur{1, n, 0, top};
    u64 hidden = 0;
    u64 pair_xor = 0;
    Node pair_node{1, n, 0, top};

    while (true) {
        u64 len = node_size(cur);

        if (len == 3) {
            print_answer(cur.l, cur.l + 1, cur.l + 2);
            return 0;
        }

        if (len == 4) {
            u64 missing = range_xor(cur.l, cur.r) ^ total_xor;
            u64 vals[4] = {cur.l, cur.l + 1, cur.l + 2, cur.l + 3};
            u64 out[3];
            int cnt = 0;
            for (u64 v : vals) {
                if (v != missing) out[cnt++] = v;
            }
            print_answer(out[0], out[1], out[2]);
            return 0;
        }

        Node lo, hi;
        split_node(cur, lo, hi);

        if (node_size(lo) == 0) {
            cur = hi;
            continue;
        }
        if (node_size(hi) == 0) {
            cur = lo;
            continue;
        }

        bool sbit = (total_xor >> cur.bit) & 1ULL;
        bool lo_even = sbit;
        bool hi_even = !sbit;

        bool take_lo;
        if (node_size(lo) != node_size(hi)) {
            take_lo = node_size(lo) < node_size(hi);
        } else {
            take_lo = lo_even;
        }

        Node q = take_lo ? lo : hi;
        Node o = take_lo ? hi : lo;
        bool q_even = take_lo ? lo_even : hi_even;

        u64 y;
        if (q_even) {
            if (node_size(q) < 2) {
                y = 0;
            } else if (node_size(q) == 2 && node_size(o) < 3) {
                y = range_xor(q.l, q.r);
            } else {
                y = ask(q.l, q.r);
            }

            if (y == 0) {
                cur = o;
            } else {
                hidden = total_xor ^ y;
                pair_xor = y;
                pair_node = q;
                break;
            }
        } else {
            if (node_size(q) == 1) {
                y = q.l;
            } else if (node_size(q) == 3 && node_size(o) < 2) {
                y = total_xor;
            } else {
                y = ask(q.l, q.r);
            }

            if (y == total_xor) {
                cur = q;
            } else {
                hidden = y;
                pair_xor = total_xor ^ y;
                pair_node = o;
                break;
            }
        }
    }

    pair<u64, u64> rest = solve_pair(pair_node, pair_xor);
    print_answer(hidden, rest.first, rest.second);
    return 0;
}
