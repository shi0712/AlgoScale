#include <algorithm>
#include <array>
#include <iostream>
#include <map>
#include <utility>
#include <vector>

using namespace std;

static inline void add_val(map<long long, int>& D, long long key, int delta) {
    auto it = D.find(key);
    if (it == D.end()) {
        D.emplace(key, delta);
    } else {
        it->second += delta;
        if (it->second == 0) {
            D.erase(it);
        }
    }
}

void solve() {
    int n, m;
    cin >> n >> m;
    vector<pair<long long, long long>> all;
    all.reserve(n + m);
    for (int i = 0; i < n; ++i) {
        long long l, r;
        cin >> l >> r;
        all.emplace_back(l, r);
    }
    for (int i = 0; i < m; ++i) {
        long long l, r;
        cin >> l >> r;
        all.emplace_back(l, r);
    }

    sort(all.begin(), all.end(), [](const auto& a, const auto& b) {
        if (a.first != b.first) return a.first < b.first;
        return a.second > b.second;
    });

    // Keep only inclusion-maximal intervals.
    vector<pair<long long, long long>> kept;
    kept.reserve(n + m);
    for (const auto& iv : all) {
        if (kept.empty() || iv.second > kept.back().second) {
            kept.push_back(iv);
        }
    }

    vector<long long> ans;
    ans.reserve(kept.size());

    int K = static_cast<int>(kept.size());
    int idx = 0;
    while (idx < K) {
        int j = idx;
        while (j + 1 < K && kept[j + 1].first <= kept[j].second) {
            ++j;
        }
        int p = j - idx + 1;
        if (p == 1) {
            ans.push_back(kept[idx].second - kept[idx].first + 1);
        } else {
            vector<long long> mid(p), ov(p - 1);
            for (int k = 0; k < p - 1; ++k) {
                ov[k] = kept[idx + k].second - kept[idx + k + 1].first + 1;
            }
            mid[0] = kept[idx + 1].first - kept[idx].first;
            for (int k = 1; k < p - 1; ++k) {
                mid[k] = kept[idx + k + 1].first - kept[idx + k - 1].second - 1;
            }
            mid[p - 1] = kept[idx + p - 1].second - kept[idx + p - 2].second;

            // S0 - S1 == sign * D
            map<long long, int> D;
            int sign = 1;
            D[mid[0] + ov[0]] = 1;
            D[mid[0]] = -1;

            // Returns true iff S0 + {a} >= S1 + {b}.
            auto cmp = [&](long long a, long long b) -> bool {
                if (a == b) {
                    return D.empty() || (sign * D.rbegin()->second > 0);
                }
                long long cands[5];
                int sz = 0;
                cands[sz++] = a;
                cands[sz++] = b;
                auto it = D.rbegin();
                for (int t = 0; t < 3 && it != D.rend(); ++t, ++it) {
                    cands[sz++] = it->first;
                }
                sort(cands, cands + sz, greater<long long>());
                sz = static_cast<int>(unique(cands, cands + sz) - cands);
                for (int t = 0; t < sz; ++t) {
                    long long key = cands[t];
                    int val = 0;
                    auto dit = D.find(key);
                    if (dit != D.end()) val = dit->second;
                    if (key == a) val += sign;
                    if (key == b) val -= sign;
                    if (val != 0) {
                        return sign * val > 0;
                    }
                }
                return true;
            };

            vector<array<int, 2>> par(p);
            for (int k = 1; k <= p - 2; ++k) {
                long long a0 = mid[k] + ov[k];
                long long b0 = mid[k] + ov[k - 1] + ov[k];
                long long a1 = mid[k];
                long long b1 = mid[k] + ov[k - 1];

                int p0 = cmp(a0, b0) ? 0 : 1;
                int p1 = cmp(a1, b1) ? 0 : 1;
                par[k][0] = p0;
                par[k][1] = p1;

                if (p0 == 0 && p1 == 0) {
                    D.clear();
                    sign = 1;
                    if (a0 != a1) {
                        D[a0] = 1;
                        D[a1] = -1;
                    }
                } else if (p0 == 1 && p1 == 1) {
                    D.clear();
                    sign = 1;
                    if (b0 != b1) {
                        D[b0] = 1;
                        D[b1] = -1;
                    }
                } else if (p0 == 0 && p1 == 1) {
                    if (a0 != b1) {
                        add_val(D, a0, sign);
                        add_val(D, b1, -sign);
                    }
                } else {  // p0 == 1 && p1 == 0
                    sign = -sign;
                    if (b0 != a1) {
                        add_val(D, b0, sign);
                        add_val(D, a1, -sign);
                    }
                }
            }

            vector<int> dir(p - 1);
            dir[p - 2] = cmp(mid[p - 1], mid[p - 1] + ov[p - 2]) ? 0 : 1;
            for (int k = p - 2; k >= 1; --k) {
                dir[k - 1] = par[k][dir[k]];
            }

            for (int k = 0; k < p; ++k) {
                long long len = mid[k];
                if (k > 0 && dir[k - 1] == 1) len += ov[k - 1];
                if (k < p - 1 && dir[k] == 0) len += ov[k];
                ans.push_back(len);
            }
        }
        idx = j + 1;
    }

    sort(ans.begin(), ans.end(), greater<long long>());
    cout << ans.size() << '\n';
    for (size_t i = 0; i < ans.size(); ++i) {
        if (i) cout << ' ';
        cout << ans[i];
    }
    cout << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int t;
    if (cin >> t) {
        while (t--) {
            solve();
        }
    }
    return 0;
}
