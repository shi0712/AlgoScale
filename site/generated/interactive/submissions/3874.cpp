#include <bits/stdc++.h>
using namespace std;

static int N;

// Ask the judge whether value(idA) < value(idB).
static bool lessThan(int idA, int idB) {
    if (idA == idB) return false;
    cout << "? " << idA << " " << idB << '\n' << flush;
    int ans;
    if (!(cin >> ans)) exit(0);
    if (ans == -1) exit(0);
    return ans == 1;
}

// Ford-Johnson merge-insertion sort using judge comparisons.
static vector<int> fjSort(const vector<int> &elems) {
    int n = (int)elems.size();
    if (n <= 1) return elems;

    vector<int> winners;
    winners.reserve(n / 2);
    vector<int> loserOf(N + 1, -1);

    int i = 0;
    for (; i + 1 < n; i += 2) {
        int a = elems[i], b = elems[i + 1];
        if (lessThan(a, b)) {
            winners.push_back(b);
            loserOf[b] = a;
        } else {
            winners.push_back(a);
            loserOf[a] = b;
        }
    }
    int leftover = (i < n ? elems[i] : -1);

    vector<int> sw = fjSort(winners);
    int m = (int)sw.size();

    vector<int> chain;
    chain.reserve(n);
    chain.push_back(loserOf[sw[0]]);
    for (int w : sw) chain.push_back(w);

    int totalLosers = m + (leftover != -1 ? 1 : 0);

    long long prevJ = 1, curJ = 3, prevPrevJ = 1;
    while (prevJ < totalLosers) {
        int hi = (int)min<long long>(curJ, totalLosers);
        for (int idx = hi; idx > prevJ; --idx) {
            int loserId, posA;
            if (leftover != -1 && idx == m + 1) {
                loserId = leftover;
                posA = (int)chain.size();
            } else {
                int winnerId = sw[idx - 1];
                loserId = loserOf[winnerId];
                posA = 0;
                while (chain[posA] != winnerId) ++posA;
            }

            int lo = 0, hi2 = posA;
            while (lo < hi2) {
                int mid = lo + (hi2 - lo) / 2;
                if (lessThan(chain[mid], loserId)) lo = mid + 1;
                else hi2 = mid;
            }
            chain.insert(chain.begin() + lo, loserId);
        }
        prevJ = curJ;
        long long nxt = curJ + 2 * prevPrevJ;
        prevPrevJ = curJ;
        curJ = nxt;
    }

    return chain;
}

static vector<int> mergeSortVec(const vector<int> &a) {
    int n = (int)a.size();
    if (n <= 1) return a;
    int m = n / 2;
    vector<int> left(a.begin(), a.begin() + m);
    vector<int> right(a.begin() + m, a.end());
    left = mergeSortVec(left);
    right = mergeSortVec(right);
    vector<int> res;
    res.reserve(n);
    size_t i = 0, j = 0;
    while (i < left.size() && j < right.size()) {
        if (lessThan(left[i], right[j])) res.push_back(left[i++]);
        else res.push_back(right[j++]);
    }
    while (i < left.size()) res.push_back(left[i++]);
    while (j < right.size()) res.push_back(right[j++]);
    return res;
}

// Choose between merge sort and Ford-Johnson based on a small duplicate sample.
static vector<int> fallbackSort(const vector<int> &arr) {
    int n = (int)arr.size();
    const int SAMPLES = 16;
    unsigned long long seed = 88172645463325252ULL;
    bool useMerge = false;
    for (int s = 0; s < SAMPLES; ++s) {
        seed ^= seed << 7;
        seed ^= seed >> 9;
        int x = (int)(seed % (unsigned long long)n);
        seed ^= seed << 7;
        seed ^= seed >> 9;
        int y = (int)(seed % (unsigned long long)n);
        if (y == x) y = (y + 1) % n;
        int a = arr[x], b = arr[y];
        if (lessThan(a, b)) continue; // strictly different
        if (!lessThan(b, a)) { // equal
            useMerge = true;
            break;
        }
    }
    if (useMerge) return mergeSortVec(arr);
    return fjSort(arr);
}

// Adaptive initial sorting: quickly finish monotone inputs, otherwise use Ford-Johnson.
static vector<int> adaptiveSort(vector<int> arr) {
    int n = (int)arr.size();
    if (n <= 1) return arr;

    const int THRESH = 16;
    vector<pair<int, int>> runs;
    int i = 0;
    bool committed = false;

    while (i < n) {
        int start = i;
        if (i + 1 == n) {
            i = n;
        } else if (lessThan(arr[i], arr[i + 1])) {
            // Nondecreasing run.
            int j = i + 2;
            while (j < n && !lessThan(arr[j], arr[j - 1])) ++j;
            i = j;
        } else {
            // Nonincreasing run (includes equals); reverse it.
            int j = i + 2;
            while (j < n && !lessThan(arr[j - 1], arr[j])) ++j;
            reverse(arr.begin() + start, arr.begin() + j);
            i = j;
        }
        runs.push_back({start, i});

        if (!committed) {
            if (i - start >= THRESH) {
                committed = true;
            } else if (i >= 16) {
                // Choose an efficient fallback based on duplicate density.
                return fallbackSort(arr);
            }
        }
    }

    if (runs.size() == 1) return arr;

    // Merge the sorted runs in balanced adjacent pairs.
    vector<int> tmp(n);
    vector<pair<int, int>> cur = runs;
    while (cur.size() > 1) {
        vector<pair<int, int>> nxt;
        nxt.reserve((cur.size() + 1) / 2);
        for (size_t k = 0; k < cur.size(); k += 2) {
            if (k + 1 == cur.size()) {
                nxt.push_back(cur[k]);
                continue;
            }
            int l = cur[k].first;
            int m = cur[k].second;
            int r = cur[k + 1].second;
            int p = l, q = m, t = l;
            while (p < m && q < r) {
                if (lessThan(arr[p], arr[q])) tmp[t++] = arr[p++];
                else tmp[t++] = arr[q++];
            }
            while (p < m) tmp[t++] = arr[p++];
            while (q < r) tmp[t++] = arr[q++];
            for (int x = l; x < r; ++x) arr[x] = tmp[x];
            nxt.push_back({l, r});
        }
        cur.swap(nxt);
    }
    return arr;
}

// lower_bound position in v[lo..hi): first index with !(v[index] < newId).
static int lowerBoundInsert(const vector<int> &v, int lo, int hi, int newId) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (lessThan(newId, v[mid])) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    vector<int> arr(N);
    for (int i = 0; i < N; ++i) arr[i] = i + 1;

    vector<int> active = adaptiveSort(arr);

    int lastSide = 0; // -1: inserted at minimum, +1: at maximum, 0: internal/none
    int streak = 0;

    while (active.size() > 1) {
        int a = active.front();
        int b = active.back();

        active.erase(active.begin());
        active.pop_back();

        cout << "+ " << a << " " << b << '\n' << flush;
        int newId;
        if (!(cin >> newId)) exit(0);
        if (newId == -1) exit(0);

        if (active.empty()) break;

        int m = (int)active.size();
        int pos;

        if (m == 1) {
            if (lessThan(newId, active[0])) {
                pos = 0;
                lastSide = -1;
                streak = 1;
            } else {
                pos = 1;
                lastSide = +1;
                streak = 1;
            }
        } else if (lastSide == +1 && streak >= 2) {
            if (!lessThan(newId, active[m - 1])) {
                pos = m;
                ++streak;
            } else {
                pos = lowerBoundInsert(active, 0, m - 1, newId);
                if (pos == 0) { lastSide = -1; streak = 1; }
                else { lastSide = 0; streak = 0; }
            }
        } else if (lastSide == -1 && streak >= 2) {
            if (lessThan(newId, active[0])) {
                pos = 0;
                ++streak;
            } else {
                pos = lowerBoundInsert(active, 1, m, newId);
                if (pos == m) { lastSide = +1; streak = 1; }
                else { lastSide = 0; streak = 0; }
            }
        } else {
            pos = lowerBoundInsert(active, 0, m, newId);
            if (pos == 0) {
                if (lastSide == -1) ++streak; else { lastSide = -1; streak = 1; }
            } else if (pos == m) {
                if (lastSide == +1) ++streak; else { lastSide = +1; streak = 1; }
            } else {
                lastSide = 0;
                streak = 0;
            }
        }

        active.insert(active.begin() + pos, newId);
    }

    cout << "!\n" << flush;
    return 0;
}
