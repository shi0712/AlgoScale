#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

using namespace std;

struct FastInput {
    static constexpr int BUF_SIZE = 1 << 16;
    char buf[BUF_SIZE];
    int pos = 0, len = 0;

    inline int nextChar() {
        if (pos == len) {
            len = (int)fread(buf, 1, BUF_SIZE, stdin);
            pos = 0;
            if (len == 0) return EOF;
        }
        return (unsigned char)buf[pos++];
    }

    inline int readInt() {
        int c = nextChar();
        while (c <= ' ') {
            if (c == EOF) return 0;
            c = nextChar();
        }
        int x = 0;
        while (c > ' ') {
            x = x * 10 + (c - '0');
            c = nextChar();
        }
        return x;
    }
} fin;

struct FastOutput {
    static constexpr int BUF_SIZE = 1 << 16;
    char buf[BUF_SIZE];
    int pos = 0;

    ~FastOutput() { flush(); }

    inline void flush() {
        if (pos > 0) {
            fwrite(buf, 1, pos, stdout);
            pos = 0;
        }
    }

    inline void putChar(char c) {
        if (pos == BUF_SIZE) flush();
        buf[pos++] = c;
    }

    inline void writeLL(long long x) {
        if (pos > BUF_SIZE - 32) flush();
        if (x == 0) {
            buf[pos++] = '0';
            return;
        }
        char tmp[24];
        int n = 0;
        while (x > 0) {
            tmp[n++] = (char)('0' + (x % 10));
            x /= 10;
        }
        while (n > 0) {
            buf[pos++] = tmp[--n];
        }
    }
} fout;

struct Adj {
    int16_t to;
    int16_t e;
    int8_t dir;
};

constexpr int MAXV = 505;
constexpr int MAXE = 1005;
constexpr int MAX2E = 2010;
constexpr int MAXK = 105;
constexpr long long INF_LL = (1LL << 60);

int r_w[MAXV], c_w[MAXV];
long long out_r[MAXV], out_c[MAXV];

int eu[MAXE], ev[MAXE], ew[MAXE];
int8_t flow_e[MAXE];

int deg[MAXV], head_start[MAXV + 2], head_end[MAXV];
Adj adj[MAX2E];

long long pi[MAXV];
int level_arr[MAXV], cur_arc[MAXV], bfs_q[MAXV];

int vis_id[MAXV], dial_dist[MAXV], done_list[MAXV];
int cur_dial_id = 0;
vector<int> bucket[MAXK];
vector<pair<long long, int>> pq;

bool dfs_zero(int u, int T) {
    if (u == T) return true;
    for (int &i = cur_arc[u]; i < head_end[u]; ++i) {
        int e = adj[i].e;
        int8_t dir = adj[i].dir;
        if (flow_e[e] == dir) continue;
        int v = adj[i].to;
        if (level_arr[v] != level_arr[u] + 1) continue;
        long long cost = (flow_e[e] == 0 ? (long long)ew[e] : -(long long)ew[e]);
        if (cost + pi[u] - pi[v] != 0) continue;
        if (dfs_zero(v, T)) {
            flow_e[e] += dir;
            ++i;
            return true;
        }
    }
    level_arr[u] = -1;
    return false;
}

void solve() {
    int n = fin.readInt();
    int m = fin.readInt();
    int k = fin.readInt();

    int r_cnt = n * (m - 1);
    for (int i = 0; i < r_cnt; ++i) r_w[i] = fin.readInt();
    int c_cnt = (n - 1) * m;
    for (int i = 0; i < c_cnt; ++i) c_w[i] = fin.readInt();

    if (m == 2) {
        int d0 = r_w[0];
        for (int i = 1; i < n; ++i) {
            if (r_w[i] < d0) d0 = r_w[i];
        }
        long long D = (long long)d0 + k;
        long long total_ops = 0;
        for (int i = 0; i < n; ++i) {
            if (r_w[i] < D) {
                total_ops += D - r_w[i];
                out_r[i] = D;
            } else {
                out_r[i] = r_w[i];
            }
        }
        fout.writeLL(total_ops);
        fout.putChar('\n');
        for (int i = 0; i < n; ++i) {
            fout.writeLL(out_r[i]);
            fout.putChar('\n');
        }
        for (int i = 0; i < n - 1; ++i) {
            fout.writeLL(c_w[2 * i]);
            fout.putChar(' ');
            fout.writeLL(c_w[2 * i + 1]);
            fout.putChar('\n');
        }
        return;
    }

    const int S = 0;
    const int T = n * (m - 2) + 1;
    const int V = T + 1;

    auto vid = [&](int i, int j) -> int {
        return 1 + i * (m - 2) + (j - 1);
    };

    for (int i = 0; i < V; ++i) deg[i] = 0;

    int E = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m - 1; ++j) {
            int u = (j == 0) ? S : vid(i, j);
            int v = (j + 1 == m - 1) ? T : vid(i, j + 1);
            eu[E] = u;
            ev[E] = v;
            ew[E] = r_w[i * (m - 1) + j];
            ++deg[u];
            ++deg[v];
            ++E;
        }
    }
    for (int i = 0; i < n - 1; ++i) {
        for (int j = 1; j < m - 1; ++j) {
            int u = vid(i, j);
            int v = vid(i + 1, j);
            eu[E] = u;
            ev[E] = v;
            ew[E] = c_w[i * m + j];
            ++deg[u];
            ++deg[v];
            ++E;
        }
    }

    head_start[0] = 0;
    for (int i = 0; i < V; ++i) {
        head_end[i] = head_start[i];
        head_start[i + 1] = head_start[i] + deg[i];
    }
    for (int e = 0; e < E; ++e) {
        int u = eu[e], v = ev[e];
        adj[head_end[u]++] = {(int16_t)v, (int16_t)e, 1};
        adj[head_end[v]++] = {(int16_t)u, (int16_t)e, -1};
        flow_e[e] = 0;
    }

    // Step 0: Initial Dijkstra from S
    for (int i = 0; i < V; ++i) pi[i] = INF_LL;
    pi[S] = 0;
    pq.clear();
    pq.push_back({0LL, S});
    auto cmp = [](const pair<long long, int>& a, const pair<long long, int>& b) {
        return a.first > b.first;
    };
    while (!pq.empty()) {
        pop_heap(pq.begin(), pq.end(), cmp);
        auto [d, u] = pq.back();
        pq.pop_back();
        if (d != pi[u]) continue;
        for (int i = head_start[u]; i < head_end[u]; ++i) {
            int v = adj[i].to;
            long long nd = d + ew[adj[i].e];
            if (nd < pi[v]) {
                pi[v] = nd;
                pq.push_back({nd, v});
                push_heap(pq.begin(), pq.end(), cmp);
            }
        }
    }

    long long D = pi[T] + k;

    // Primal-Dual main loop: Dinic on 0-rc graph + Dial's algorithm for potential updates
    while (true) {
        while (true) {
            for (int i = 0; i < V; ++i) level_arr[i] = -1;
            int qh = 0, qt = 0;
            level_arr[S] = 0;
            bfs_q[qt++] = S;
            while (qh < qt) {
                int u = bfs_q[qh++];
                if (level_arr[T] != -1 && level_arr[u] >= level_arr[T]) break;
                for (int i = head_start[u]; i < head_end[u]; ++i) {
                    int e = adj[i].e;
                    int8_t dir = adj[i].dir;
                    if (flow_e[e] == dir) continue;
                    int v = adj[i].to;
                    if (level_arr[v] != -1) continue;
                    long long cost = (flow_e[e] == 0 ? (long long)ew[e] : -(long long)ew[e]);
                    if (cost + pi[u] - pi[v] == 0) {
                        level_arr[v] = level_arr[u] + 1;
                        bfs_q[qt++] = v;
                    }
                }
            }
            if (level_arr[T] == -1) break;
            for (int i = 0; i < V; ++i) cur_arc[i] = head_start[i];
            while (dfs_zero(S, T)) {}
        }

        long long rem_ll = D - (pi[T] - pi[S]);
        if (rem_ll <= 0) break;
        int orig_rem = (int)rem_ll;
        int limit = orig_rem;

        ++cur_dial_id;
        int done_cnt = 0;
        vis_id[S] = cur_dial_id;
        dial_dist[S] = 0;
        bucket[0].push_back(S);
        int active_count = 1;

        for (int d = 0; d < limit && active_count > 0; ++d) {
            while (!bucket[d].empty() && d < limit) {
                int u = bucket[d].back();
                bucket[d].pop_back();
                --active_count;
                if (dial_dist[u] != d) continue;
                done_list[done_cnt++] = u;
                for (int i = head_start[u]; i < head_end[u]; ++i) {
                    int e = adj[i].e;
                    int8_t dir = adj[i].dir;
                    if (flow_e[e] == dir) continue;
                    int v = adj[i].to;
                    long long cost = (flow_e[e] == 0 ? (long long)ew[e] : -(long long)ew[e]);
                    long long rc = cost + pi[u] - pi[v];
                    if (rc >= limit - d) continue;
                    int nd = d + (int)rc;
                    if (vis_id[v] != cur_dial_id || nd < dial_dist[v]) {
                        vis_id[v] = cur_dial_id;
                        dial_dist[v] = nd;
                        if (v == T) {
                            limit = nd;
                            if (limit == d) break;
                        } else {
                            bucket[nd].push_back(v);
                            ++active_count;
                        }
                    }
                }
            }
        }

        for (int d = 0; d < orig_rem; ++d) bucket[d].clear();
        for (int i = 0; i < done_cnt; ++i) {
            int u = done_list[i];
            pi[u] += dial_dist[u] - limit;
        }
        if (limit == orig_rem) break;
    }

    auto get_pi = [&](int i, int j) -> long long {
        if (j == 0) return pi[S];
        if (j == m - 1) return pi[T];
        return pi[vid(i, j)];
    };

    long long total_ops = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m - 1; ++j) {
            int idx = i * (m - 1) + j;
            long long pu = get_pi(i, j);
            long long pv = get_pi(i, j + 1);
            long long diff = (pu >= pv) ? (pu - pv) : (pv - pu);
            long long nw = max((long long)r_w[idx], diff);
            total_ops += nw - r_w[idx];
            out_r[idx] = nw;
        }
    }
    for (int i = 0; i < n - 1; ++i) {
        for (int j = 0; j < m; ++j) {
            int idx = i * m + j;
            long long pu = get_pi(i, j);
            long long pv = get_pi(i + 1, j);
            long long diff = (pu >= pv) ? (pu - pv) : (pv - pu);
            long long nw = max((long long)c_w[idx], diff);
            total_ops += nw - c_w[idx];
            out_c[idx] = nw;
        }
    }

    fout.writeLL(total_ops);
    fout.putChar('\n');
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m - 1; ++j) {
            if (j > 0) fout.putChar(' ');
            fout.writeLL(out_r[i * (m - 1) + j]);
        }
        fout.putChar('\n');
    }
    for (int i = 0; i < n - 1; ++i) {
        for (int j = 0; j < m; ++j) {
            if (j > 0) fout.putChar(' ');
            fout.writeLL(out_c[i * m + j]);
        }
        fout.putChar('\n');
    }
}

int main() {
    pq.reserve(MAXE);
    int T = fin.readInt();
    while (T--) {
        solve();
    }
    return 0;
}
