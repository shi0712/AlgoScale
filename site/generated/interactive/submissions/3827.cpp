#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto queryGreater = [&](int i, int j) -> bool {
        cout << "? " << i << ' ' << j << '\n' << flush;
        char c;
        if (!(cin >> c)) exit(0);
        if (c == '>') return true;
        if (c == '<') return false;
        exit(0);
    };

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    vector<int> answer(n + 1, 0);

    if (n == 2) {
        if (queryGreater(1, 2)) {
            answer[1] = 2;
            answer[2] = 1;
        } else {
            answer[1] = 1;
            answer[2] = 2;
        }
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
        cout << '\n' << flush;
        return 0;
    }

    // Insert x into a descending vector v. Only positions [0, hi) are searched,
    // meaning the insertion position is guaranteed to be at most hi.
    auto insertDescending = [&](vector<int>& v, int x, int hi) {
        int l = 0, r = hi;
        while (l < r) {
            int mid = (l + r) >> 1;
            if (queryGreater(v[mid], x)) {
                l = mid + 1;
            } else {
                r = mid;
            }
        }
        v.insert(v.begin() + l, x);
    };

    // Initialize using the last three positions. Value n must be among them.
    int A = n - 2, B = n - 1, C = n;
    int w, l;
    if (queryGreater(A, B)) {
        w = A;
        l = B;
    } else {
        w = B;
        l = A;
    }

    int hi, lo;
    if (queryGreater(C, w)) {
        answer[C] = n;
        hi = w;
        lo = l;
    } else {
        answer[w] = n;
        if (queryGreater(l, C)) {
            hi = l;
            lo = C;
        } else {
            hi = C;
            lo = l;
        }
    }

    int nextValue = n - 1; // Next value to assign.
    int nextPos = n - 3;   // Next position to insert; equals nextValue - 2 normally.

    // Fast mode is activated after observing a long descending sequence between
    // a persistent small leftover and newly inserted positions. It batches
    // comparisons in a chain and greatly reduces work on such instances.
    bool fastMode = false;
    int descendingCount = 0;
    constexpr int TRIGGER = 6;
    constexpr int CHAIN_LIMIT = 24;

    while (nextPos >= 1 && !fastMode) {
        int p = nextPos;
        int cur = nextValue;

        if (queryGreater(lo, p)) {
            // hi > lo > p
            answer[hi] = cur;
            int newHi = lo;
            int newLo = p;
            hi = newHi;
            lo = newLo;
            descendingCount = 0;
        } else {
            // p > lo; compare p with hi.
            if (queryGreater(hi, p)) {
                // hi > p > lo
                answer[hi] = cur;
                hi = p;
                lo = lo;
                ++descendingCount;
            } else {
                // p > hi > lo
                answer[p] = cur;
                descendingCount = 0;
            }
        }

        --nextValue;
        --nextPos;

        if (descendingCount >= TRIGGER) {
            fastMode = true;
            descendingCount = 0;
        }
    }

    while (nextPos >= 1 && fastMode) {
        int p = nextPos;
        int cur = nextValue;

        if (queryGreater(p, hi)) {
            // p > hi > lo
            answer[p] = cur;
            --nextValue;
            --nextPos;
            continue;
        }

        // hi > p, so hi is definitely the current maximum.
        answer[hi] = cur;
        --nextValue;
        --nextPos;

        // We now have an unknown-order pair (lo, p). Put p into a descending
        // chain while keeping lo as the special unresolved item.
        int special = lo;
        vector<int> chain;
        chain.push_back(p);

        bool chainActive = true;
        while (chainActive && nextPos >= 1) {
            int x = nextPos;
            int tail = chain.back();

            if (queryGreater(tail, x)) {
                // Extend the descending chain.
                chain.push_back(x);
                --nextPos;

                if ((int)chain.size() == CHAIN_LIMIT) {
                    int last = chain.back();
                    if (queryGreater(last, special)) {
                        // Entire chain > special. Assign all but the last one.
                        int toAssign = (int)chain.size() - 1;
                        for (int i = 0; i < toAssign; ++i) {
                            answer[chain[i]] = nextValue--;
                        }
                        hi = chain.back();
                        lo = special;
                        chainActive = false;
                        // Stay in fast mode.
                    } else {
                        // special > last. Insert special into the chain.
                        vector<int> ordered = chain;
                        int sizeBefore = (int)ordered.size();
                        insertDescending(ordered, special, sizeBefore - 1);

                        int toAssign = sizeBefore - 1;
                        for (int i = 0; i < toAssign; ++i) {
                            answer[ordered[i]] = nextValue--;
                        }
                        hi = ordered[toAssign];
                        lo = ordered[toAssign + 1];

                        chainActive = false;
                        fastMode = false;
                        descendingCount = 0;
                    }
                }
            } else {
                // x > tail: the descending chain is broken.
                // x is known to be greater than the last chain element.
                vector<int> ordered = chain;
                int oldSize = (int)ordered.size();
                insertDescending(ordered, x, oldSize - 1);
                --nextPos;

                // Insert the special unresolved item.
                int currentSize = (int)ordered.size();
                insertDescending(ordered, special, currentSize);

                // Active size is oldSize + 2; assign oldSize largest items.
                int toAssign = oldSize;
                for (int i = 0; i < toAssign; ++i) {
                    answer[ordered[i]] = nextValue--;
                }

                hi = ordered[toAssign];
                lo = ordered[toAssign + 1];

                chainActive = false;
                fastMode = false;
                descendingCount = 0;
            }
        }

        if (chainActive) {
            // No more positions to insert. Sort special into the chain and
            // assign all remaining values.
            vector<int> ordered = chain;
            int currentSize = (int)ordered.size();
            insertDescending(ordered, special, currentSize);

            int remaining = (int)ordered.size();
            for (int i = 0; i < remaining; ++i) {
                answer[ordered[i]] = nextValue--;
            }
            nextPos = 0;
            break;
        }
    }

    if (nextPos < 1 && nextValue > 0) {
        if (nextValue == 2) {
            // The two leftovers are already ordered: hi > lo.
            answer[hi] = 2;
            answer[lo] = 1;
            nextValue = 0;
        } else {
            // This case can only occur if the loop ended in an unexpected
            // state; handle defensively by comparing the two leftovers.
            if (queryGreater(hi, lo)) {
                answer[hi] = nextValue;
                answer[lo] = nextValue - 1;
            } else {
                answer[lo] = nextValue;
                answer[hi] = nextValue - 1;
            }
            nextValue = 0;
        }
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << answer[i];
    }
    cout << '\n' << flush;

    return 0;
}
