#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](const vector<int>& d) -> string {
        cout << "?";
        for (int i = 1; i <= n; ++i) {
            cout << " " << d[i];
        }
        cout << "\n" << flush;
        string res;
        if (!(cin >> res) || res == "-1" || (int)res.size() != n) {
            exit(0);
        }
        return res;
    };

    vector<int> lo(n + 1, 1), hi(n + 1, n - 1);
    lo[1] = hi[1] = 0;

    // Phase 1a: Exponential search from root 1
    for (int t = 1; ; ++t) {
        int r = (1 << t) - 1;
        bool need = false;
        for (int v = 2; v <= n; ++v) {
            if (lo[v] <= r && r < hi[v]) {
                need = true;
                break;
            }
        }
        if (!need) break;

        vector<int> d(n + 1, 0);
        d[1] = r;
        string res = ask(d);
        for (int v = 2; v <= n; ++v) {
            if (res[v - 1] == '1') {
                hi[v] = min(hi[v], r);
            } else {
                lo[v] = max(lo[v], r + 1);
            }
        }
    }

    int max_hi = 0;
    for (int v = 1; v <= n; ++v) max_hi = max(max_hi, hi[v]);
    int t_max = 0;
    while ((1 << t_max) <= max_hi) ++t_max;

    // Phase 1b: Top-down parallel binary search for exact depths
    for (int j = t_max - 1; j >= 1; --j) {
        int step = 1 << j;
        int block = step << 1;

        for (int parity = 0; parity < 2; ++parity) {
            // Query 1: d_u = step - 1 for u at depth base = k * block
            {
                vector<int> active_k;
                for (int k = parity; k * block <= max_hi; k += 2) {
                    int base = k * block;
                    int mid = base + step;
                    bool need = false;
                    for (int v = 1; v <= n; ++v) {
                        if (base < lo[v] && hi[v] < base + block && lo[v] <= mid - 1 && mid - 1 < hi[v]) {
                            need = true;
                            break;
                        }
                    }
                    if (need) active_k.push_back(k);
                }

                if (!active_k.empty()) {
                    vector<int> d(n + 1, 0);
                    for (int k : active_k) {
                        int base = k * block;
                        for (int u = 1; u <= n; ++u) {
                            if (lo[u] == base && hi[u] == base) {
                                d[u] = step - 1;
                            }
                        }
                    }
                    string res = ask(d);
                    for (int k : active_k) {
                        int base = k * block;
                        int mid = base + step;
                        for (int v = 1; v <= n; ++v) {
                            if (base < lo[v] && hi[v] < base + block) {
                                if (res[v - 1] == '1') {
                                    hi[v] = min(hi[v], mid - 1);
                                } else {
                                    lo[v] = max(lo[v], mid);
                                }
                            }
                        }
                    }
                }
            }

            // Query 2: d_u = step for u at depth base = k * block
            {
                vector<int> active_k;
                for (int k = parity; k * block <= max_hi; k += 2) {
                    int base = k * block;
                    int mid = base + step;
                    bool need = false;
                    for (int v = 1; v <= n; ++v) {
                        if (base < lo[v] && hi[v] < base + block && lo[v] <= mid && mid < hi[v]) {
                            need = true;
                            break;
                        }
                    }
                    if (need) active_k.push_back(k);
                }

                if (!active_k.empty()) {
                    vector<int> d(n + 1, 0);
                    for (int k : active_k) {
                        int base = k * block;
                        for (int u = 1; u <= n; ++u) {
                            if (lo[u] == base && hi[u] == base) {
                                d[u] = step;
                            }
                        }
                    }
                    string res = ask(d);
                    for (int k : active_k) {
                        int base = k * block;
                        int mid = base + step;
                        for (int v = 1; v <= n; ++v) {
                            if (base < lo[v] && hi[v] < base + block) {
                                if (res[v - 1] == '1') {
                                    hi[v] = min(hi[v], mid);
                                } else {
                                    lo[v] = max(lo[v], mid + 1);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    int max_d = 0;
    for (int v = 1; v <= n; ++v) max_d = max(max_d, lo[v]);
    vector<vector<int>> layers(max_d + 1);
    for (int v = 1; v <= n; ++v) {
        layers[lo[v]].push_back(v);
    }

    // Phase 2: Find parent of each vertex grouped by depth mod 3
    vector<int> parent(n + 1, 0);
    for (int rem = 0; rem < 3; ++rem) {
        int max_bits = 0;
        for (int dep = rem; dep < max_d; dep += 3) {
            int sz = (int)layers[dep].size();
            int bits = 0;
            while ((1 << bits) < sz) ++bits;
            max_bits = max(max_bits, bits);
        }

        vector<int> parent_idx(n + 1, 0);
        for (int b = 0; b < max_bits; ++b) {
            vector<int> d(n + 1, 0);
            for (int dep = rem; dep < max_d; dep += 3) {
                int sz = (int)layers[dep].size();
                if (sz <= 1) continue;
                for (int i = 0; i < sz; ++i) {
                    if ((i >> b) & 1) {
                        d[layers[dep][i]] = 1;
                    }
                }
            }
            string res = ask(d);
            for (int dep = rem; dep < max_d; dep += 3) {
                if (layers[dep].size() <= 1) continue;
                for (int v : layers[dep + 1]) {
                    if (res[v - 1] == '1') {
                        parent_idx[v] |= (1 << b);
                    }
                }
            }
        }

        for (int dep = rem; dep < max_d; dep += 3) {
            for (int v : layers[dep + 1]) {
                parent[v] = layers[dep][parent_idx[v]];
            }
        }
    }

    cout << "!\n";
    for (int v = 2; v <= n; ++v) {
        cout << parent[v] << " " << v << "\n";
    }
    cout << flush;

    return 0;
}
