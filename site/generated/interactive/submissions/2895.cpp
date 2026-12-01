#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, t;
    if (!(cin >> n >> t)) return 0;

    vector<int> originalPrefix(n + 1, 0);
    vector<char> known(n + 1, false);
    vector<int> fenwick(n + 1, 0);
    set<int> knownPoints;

    known[0] = true;
    knownPoints.insert(0);

    auto addSelected = [&](int position) {
        for (int i = position; i <= n; i += i & -i) {
            ++fenwick[i];
        }
    };

    auto selectedPrefix = [&](int position) {
        int result = 0;
        for (int i = position; i > 0; i -= i & -i) {
            result += fenwick[i];
        }
        return result;
    };

    auto availablePrefix = [&](int position) {
        return position - selectedPrefix(position);
    };

    auto kthAvailable = [&](int rank) {
        int low = 1, high = n;
        while (low < high) {
            int mid = low + (high - low) / 2;
            if (availablePrefix(mid) >= rank) {
                high = mid;
            } else {
                low = mid + 1;
            }
        }
        return low;
    };

    auto addKnown = [&](int position, int value) {
        if (!known[position]) {
            known[position] = true;
            originalPrefix[position] = value;
            knownPoints.insert(position);
        }
    };

    auto inferHomogeneous = [&](int position) {
        if (known[position]) return;

        auto rightIt = knownPoints.lower_bound(position);
        if (rightIt == knownPoints.end() || rightIt == knownPoints.begin()) {
            return;
        }

        int right = *rightIt;
        int left = *prev(rightIt);
        int difference = originalPrefix[right] - originalPrefix[left];

        if (difference == 0) {
            addKnown(position, originalPrefix[left]);
        } else if (difference == right - left) {
            addKnown(position, originalPrefix[left] + position - left);
        }
    };

    int upperBoundOnOriginalOnes = n;

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k) || k == -1) return 0;

        upperBoundOnOriginalOnes =
            min(upperBoundOnOriginalOnes, n - round - k);

        if (!known[n]) {
            int greatestKnown = *knownPoints.rbegin();
            if (originalPrefix[greatestKnown] == upperBoundOnOriginalOnes) {
                addKnown(n, upperBoundOnOriginalOnes);
            }
        }

        int low = 0;
        int high = n;
        int answer = -1;

        while (true) {
            if (known[low] && known[high] &&
                originalPrefix[low] == originalPrefix[high]) {
                int zerosBeforeLow =
                    low - originalPrefix[low] - selectedPrefix(low);
                int localRank = k - zerosBeforeLow;
                answer = kthAvailable(availablePrefix(low) + localRank);
                break;
            }

            if (high - low == 1) {
                answer = high;
                break;
            }

            int mid = low + (high - low) / 2;
            inferHomogeneous(mid);

            if (known[mid]) {
                int currentZeros =
                    mid - originalPrefix[mid] - selectedPrefix(mid);

                if (currentZeros >= k) {
                    high = mid;
                } else {
                    low = mid;
                }
                continue;
            }

            int unselectedInPrefix = mid - selectedPrefix(mid);

            if (unselectedInPrefix < k) {
                low = mid;
                continue;
            }

            if (unselectedInPrefix - upperBoundOnOriginalOnes >= k) {
                high = mid;
                continue;
            }

            cout << "? 1 " << mid << '\n' << flush;

            int currentSum;
            if (!(cin >> currentSum) || currentSum < 0) return 0;

            addKnown(mid, currentSum - selectedPrefix(mid));

            if (!known[n]) {
                int greatestKnown = *knownPoints.rbegin();
                if (originalPrefix[greatestKnown] ==
                    upperBoundOnOriginalOnes) {
                    addKnown(n, upperBoundOnOriginalOnes);
                }
            }

            int currentZeros =
                mid - originalPrefix[mid] - selectedPrefix(mid);

            if (currentZeros >= k) {
                high = mid;
            } else {
                low = mid;
            }
        }

        cout << "! " << answer << '\n' << flush;
        addSelected(answer);
    }

    return 0;
}
