#include <bits/stdc++.h>
using namespace std;

struct Comparator {
    unordered_map<unsigned long long, unsigned char> cache;

    Comparator() {
        cache.reserve(1 << 16);
    }

    bool less(int a, int b) {
        if (a == b) return false;

        unsigned long long key =
            (static_cast<unsigned long long>(static_cast<unsigned int>(a)) << 32) |
            static_cast<unsigned int>(b);

        auto it = cache.find(key);
        if (it != cache.end()) return it->second != 0;

        cout << "? " << a << ' ' << b << '\n' << flush;
        int response;
        if (!(cin >> response)) exit(0);
        if (response == -1) exit(0);

        bool result = response != 0;
        cache.emplace(key, result ? 1 : 0);

        if (result) {
            unsigned long long reverseKey =
                (static_cast<unsigned long long>(static_cast<unsigned int>(b)) << 32) |
                static_cast<unsigned int>(a);
            cache.emplace(reverseKey, 0);
        }

        return result;
    }
};

int addValues(int a, int b) {
    cout << "+ " << a << ' ' << b << '\n' << flush;
    int label;
    if (!(cin >> label)) exit(0);
    if (label == -1) exit(0);
    return label;
}

void mergeRuns(vector<int>& a, vector<int>& tmp,
               int l1, int r1, int l2, int r2,
               Comparator& cmp) {
    int len1 = r1 - l1;
    int len2 = r2 - l2;
    if (len1 == 0 || len2 == 0) return;

    int lenSmall = min(len1, len2);
    int lenLarge = max(len1, len2);

    int bits = 0;
    while ((1LL << bits) < lenLarge + 1) ++bits;

    // For very unbalanced runs, binary insertion is cheaper than merging.
    if (lenSmall < lenLarge && lenSmall * bits < len1 + len2 - 1) {
        vector<int> base, small;

        if (len1 <= len2) {
            base.assign(a.begin() + l2, a.begin() + r2);
            small.assign(a.begin() + l1, a.begin() + r1);
        } else {
            base.assign(a.begin() + l1, a.begin() + r1);
            small.assign(a.begin() + l2, a.begin() + r2);
        }

        for (int x : small) {
            int lo = 0, hi = static_cast<int>(base.size());
            while (lo < hi) {
                int mid = lo + (hi - lo) / 2;
                if (cmp.less(x, base[mid])) hi = mid;
                else lo = mid + 1;
            }
            base.insert(base.begin() + lo, x);
        }

        copy(base.begin(), base.end(), a.begin() + l1);
        return;
    }

    int i = l1, j = l2, k = l1;
    while (i < r1 && j < r2) {
        if (cmp.less(a[j], a[i])) tmp[k++] = a[j++];
        else tmp[k++] = a[i++];
    }
    while (i < r1) tmp[k++] = a[i++];
    while (j < r2) tmp[k++] = a[j++];

    copy(tmp.begin() + l1, tmp.begin() + k, a.begin() + l1);
}

void naturalMergeSort(vector<int>& a, Comparator& cmp) {
    int n = static_cast<int>(a.size());
    if (n < 2) return;

    vector<pair<int, int>> runs;
    int i = 0;

    while (i < n) {
        if (i + 1 == n) {
            runs.push_back({i, n});
            break;
        }

        if (cmp.less(a[i], a[i + 1])) {
            int j = i + 1;
            while (j + 1 < n && cmp.less(a[j], a[j + 1])) ++j;
            runs.push_back({i, j + 1});
            i = j + 1;
        } else {
            int j = i + 1;
            while (j + 1 < n && !cmp.less(a[j], a[j + 1])) ++j;
            reverse(a.begin() + i, a.begin() + j + 1);
            runs.push_back({i, j + 1});
            i = j + 1;
        }
    }

    vector<int> tmp(n);

    while (runs.size() > 1) {
        vector<pair<int, int>> nextRuns;
        nextRuns.reserve((runs.size() + 1) / 2);

        for (size_t k = 0; k < runs.size(); k += 2) {
            if (k + 1 == runs.size()) {
                nextRuns.push_back(runs[k]);
                continue;
            }

            auto [l1, r1] = runs[k];
            auto [l2, r2] = runs[k + 1];
            mergeRuns(a, tmp, l1, r1, l2, r2, cmp);
            nextRuns.push_back({l1, r2});
        }

        runs.swap(nextRuns);
    }
}

void sortLabels(vector<int>& a, Comparator& cmp) {
    int n = static_cast<int>(a.size());
    if (n < 2) return;

    constexpr int EARLY = 32;

    // Fast path for an already nondecreasing array.
    int firstDescent = -1;
    for (int i = 0; i + 1 < n; ++i) {
        if (cmp.less(a[i + 1], a[i])) {
            firstDescent = i;
            break;
        }
    }

    if (firstDescent == -1) return;

    // A long nondecreasing prefix is handled better by natural mergesort.
    if (firstDescent > EARLY) {
        naturalMergeSort(a, cmp);
        return;
    }

    // Check whether the whole array is nonincreasing.
    int firstAscent = -1;
    for (int i = 0; i + 1 < n; ++i) {
        if (cmp.less(a[i], a[i + 1])) {
            firstAscent = i;
            break;
        }
    }

    if (firstAscent == -1) {
        reverse(a.begin(), a.end());
        return;
    }

    if (max(firstDescent, firstAscent) <= EARLY) {
        sort(a.begin(), a.end(), [&](int x, int y) {
            return cmp.less(x, y);
        });
    } else {
        naturalMergeSort(a, cmp);
    }
}

enum Hint {
    HINT_NONE,
    HINT_BACK,
    HINT_FRONT,
    HINT_INTERIOR
};

int lowerBoundPosition(const vector<int>& v, int x,
                       int lo, int hi, Comparator& cmp) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (cmp.less(x, v[mid])) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

Hint insertSorted(vector<int>& v, int x, Hint hint, Comparator& cmp) {
    int n = static_cast<int>(v.size());
    if (n == 0) {
        v.push_back(x);
        return HINT_NONE;
    }

    auto insertAt = [&](int lo, int hi) -> Hint {
        int pos = lowerBoundPosition(v, x, lo, hi, cmp);
        v.insert(v.begin() + pos, x);

        if (pos == n) return HINT_BACK;
        if (pos == 0) return HINT_FRONT;
        return HINT_INTERIOR;
    };

    if (hint == HINT_INTERIOR) {
        return insertAt(0, n);
    }

    if (hint == HINT_FRONT) {
        if (!cmp.less(v.front(), x)) {
            v.insert(v.begin(), x);
            return HINT_FRONT;
        }
        if (!cmp.less(x, v.back())) {
            v.push_back(x);
            return HINT_BACK;
        }
    } else {
        if (!cmp.less(x, v.back())) {
            v.push_back(x);
            return HINT_BACK;
        }
        if (!cmp.less(v.front(), x)) {
            v.insert(v.begin(), x);
            return HINT_FRONT;
        }
    }

    return insertAt(1, n - 1);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    if (N == 2) {
        addValues(1, 2);
        cout << "!\n" << flush;
        return 0;
    }

    Comparator cmp;

    if (N == 3) {
        int a = 1, b = 2, c = 3;
        int mn, mx;

        if (cmp.less(a, b)) {
            if (cmp.less(b, c)) {
                mn = a;
                mx = c;
            } else {
                if (cmp.less(a, c)) {
                    mn = a;
                    mx = b;
                } else {
                    mn = c;
                    mx = b;
                }
            }
        } else {
            if (cmp.less(b, c)) {
                if (cmp.less(a, c)) {
                    mn = b;
                    mx = c;
                } else {
                    mn = b;
                    mx = a;
                }
            } else {
                mn = c;
                mx = a;
            }
        }

        int sum = addValues(mn, mx);
        int remaining = 6 - mn - mx;
        addValues(remaining, sum);

        cout << "!\n" << flush;
        return 0;
    }

    vector<int> values(N);
    iota(values.begin(), values.end(), 1);

    sortLabels(values, cmp);

    Hint hint = HINT_NONE;

    while (values.size() > 1) {
        int size = static_cast<int>(values.size());

        if (size == 2) {
            int result = addValues(values[0], values[1]);
            values.clear();
            values.push_back(result);
            break;
        }

        if (size == 3) {
            int sum = addValues(values.front(), values.back());
            int result = addValues(values[1], sum);
            values.clear();
            values.push_back(result);
            break;
        }

        int sum = addValues(values.front(), values.back());

        values.erase(values.begin());
        values.pop_back();

        hint = insertSorted(values, sum, hint, cmp);
    }

    cout << "!\n" << flush;
    return 0;
}
