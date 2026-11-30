#include <bits/stdc++.h>
using namespace std;

int N, K;
vector<vector<int>> beaten;
unordered_map<int, int> cache;

int query(int a, int b) {
    if (a > b) swap(a, b);
    int key = a * 15001 + b;
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
    cout << "? " << a << " " << b << endl;
    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    cache[key] = res;
    return res;
}

bool stronger(int a, int b) {
    return query(a, b) == a;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    if (!(cin >> N >> K)) return 0;
    
    beaten.assign(N + 1, {});
    vector<int> active;
    active.reserve(N);
    for (int i = 1; i <= N; ++i) active.push_back(i);
    
    while (active.size() > 1) {
        vector<int> next;
        next.reserve((active.size() + 1) / 2);
        for (size_t i = 0; i < active.size(); i += 2) {
            if (i + 1 < active.size()) {
                int a = active[i];
                int b = active[i + 1];
                int w = query(a, b);
                int l = (w == a) ? b : a;
                beaten[w].push_back(l);
                next.push_back(w);
            } else {
                next.push_back(active[i]);
            }
        }
        active.swap(next);
    }
    
    int max_player = active[0];
    vector<int> result;
    result.push_back(max_player);
    
    vector<int> candidates = beaten[max_player];
    
    while ((int)result.size() < K) {
        int best = candidates[0];
        for (size_t i = 1; i < candidates.size(); ++i) {
            if (stronger(candidates[i], best)) {
                best = candidates[i];
            }
        }
        for (size_t i = 0; i < candidates.size(); ++i) {
            if (candidates[i] == best) {
                candidates[i] = candidates.back();
                candidates.pop_back();
                break;
            }
        }
        result.push_back(best);
        candidates.insert(candidates.end(), beaten[best].begin(), beaten[best].end());
    }
    
    cout << "!";
    for (int x : result) cout << " " << x;
    cout << endl;
    
    return 0;
}
