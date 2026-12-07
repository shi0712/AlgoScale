#include <bits/stdc++.h>
using namespace std;

using Key = array<unsigned long long, 4>;

struct KeyHash {
    size_t operator()(const Key& k) const noexcept {
        unsigned long long h = 0x9E3779B97F4A7C15ULL;
        for (unsigned long long x : k) {
            h ^= x + 0x9E3779B97F4A7C15ULL + (h << 6) + (h >> 2);
            h *= 0xBF58476D1CE4E5B9ULL;
            h ^= h >> 31;
        }
        return static_cast<size_t>(h);
    }
};

int n;
unordered_map<Key, int, KeyHash> memo;

Key makeKey(const vector<int>& v, int l, int r) {
    Key k{};
    for (int i = l; i < r; ++i) {
        int x = v[i];
        k[x >> 6] |= 1ULL << (x & 63);
    }
    return k;
}

Key uniteKey(const Key& a, const Key& b) {
    Key k{};
    for (int i = 0; i < 4; ++i) k[i] = a[i] | b[i];
    return k;
}

int ask(const Key& k) {
    auto it = memo.find(k);
    if (it != memo.end()) return it->second;

    string s(n, '0');
    for (int i = 0; i < n; ++i) {
        if ((k[i >> 6] >> (i & 63)) & 1ULL) s[i] = '1';
    }

    cout << "? " << s << '\n' << flush;
    int ans;
    if (!(cin >> ans) || ans < 0) exit(0);
    memo.emplace(k, ans);
    return ans;
}

void expand(const vector<int>& cand, int l, int r, const Key& sKey, int qS,
            vector<int>& added) {
    if (l >= r) return;

    Key tKey = makeKey(cand, l, r);
    int qT = ask(tKey);
    Key uKey = uniteKey(sKey, tKey);
    int qU = ask(uKey);

    if (qU == qS + qT) return;

    if (r - l == 1) {
        added.push_back(cand[l]);
        return;
    }

    int mid = (l + r) / 2;
    expand(cand, l, mid, sKey, qS, added);
    expand(cand, mid, r, sKey, qS, added);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (n <= 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    Key empty{};
    Key all{};
    for (int i = 0; i < n; ++i) all[i >> 6] |= 1ULL << (i & 63);
    memo.reserve(1 << 16);
    memo[empty] = 0;
    memo[all] = 0;

    vector<int> perm(n);
    iota(perm.begin(), perm.end(), 0);
    mt19937 rng(0xC0FFEE1234ULL);
    shuffle(perm.begin(), perm.end(), rng);

    int pivot = perm[0];
    Key sKey{};
    sKey[pivot >> 6] |= 1ULL << (pivot & 63);
    vector<int> cand(perm.begin() + 1, perm.end());

    int qS = ask(sKey);
    if (qS == 0) {
        cout << "! 0\n" << flush;
        return 0;
    }

    while (true) {
        vector<int> added;
        expand(cand, 0, static_cast<int>(cand.size()), sKey, qS, added);

        if (added.empty()) {
            for (int x : cand) {
                Key one{};
                one[x >> 6] |= 1ULL << (x & 63);
                int qT = ask(one);
                int qU = ask(uniteKey(sKey, one));
                if (qU < qS + qT) added.push_back(x);
            }
        }

        vector<char> take(n, 0);
        for (int x : added) {
            take[x] = 1;
            sKey[x >> 6] |= 1ULL << (x & 63);
        }

        vector<int> next;
        next.reserve(cand.size());
        for (int x : cand) {
            if (!take[x]) next.push_back(x);
        }
        cand.swap(next);

        if (cand.empty()) {
            cout << "! 1\n" << flush;
            return 0;
        }

        qS = ask(sKey);
        if (qS == 0) {
            cout << "! 0\n" << flush;
            return 0;
        }
    }
}
