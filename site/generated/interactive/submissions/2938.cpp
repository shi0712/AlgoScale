#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

map<int, int64> prefixSum;

[[noreturn]] void terminateProgram() {
    exit(0);
}

int64 query(int left, int right) {
    cout << "? " << left << ' ' << right << '\n' << flush;

    int64 result;
    if (!(cin >> result) || result == -1) terminateProgram();
    return result;
}

int64 getPrefix(int index) {
    auto it = prefixSum.find(index);
    if (it != prefixSum.end()) return it->second;

    int64 result = query(1, index);
    prefixSum[index] = result;
    return result;
}

int64 floorPowerOfTwo(int64 value) {
    int64 result = 1;
    while (result <= value / 2) result *= 2;
    return result;
}

int64 ceilPowerOfTwo(int64 value) {
    int64 result = 1;
    while (result < value) result *= 2;
    return result;
}

int64 maximumPossibleElement(int64 sum, int64 count) {
    int64 limit = min<int64>(1LL << 30, sum - count + 1);
    if (count > 1) limit = min(limit, sum / 2);
    return floorPowerOfTwo(limit);
}

int64 minimumPossibleMaximum(int64 sum, int64 count) {
    return ceilPowerOfTwo((sum + count - 1) / count);
}

int64 minimumDyadicBlocks(int64 left, int64 right) {
    int64 count = 0;

    while (left < right) {
        int64 remaining = right - left;
        int64 block = 1;

        while (block <= remaining / 2) block *= 2;
        if (left != 0) block = min(block, left & -left);

        left += block;
        ++count;
    }

    return count;
}

int findHalfBoundary(int64 target, int left, int right, int64 elementCap) {
    int lo = left;
    int hi = right;

    for (auto it = prefixSum.lower_bound(left);
         it != prefixSum.end() && it->first <= right; ++it) {
        if (it->second < target) {
            lo = it->first;
        } else {
            hi = it->first;
            break;
        }
    }

    int64 sumLo = prefixSum[lo];
    int64 sumHi = prefixSum[hi];

    if (sumHi == target) return hi;

    bool useInterpolation = true;
    int previousWidth = hi - lo;

    while (true) {
        int64 leftAmount = target - sumLo;
        int64 rightAmount = sumHi - target;

        int64 needLeft = max(
            minimumDyadicBlocks(sumLo, target),
            (leftAmount + elementCap - 1) / elementCap
        );

        int64 needRight = max(
            minimumDyadicBlocks(target, sumHi),
            (rightAmount + elementCap - 1) / elementCap
        );

        int64 first = max({
            static_cast<int64>(lo + 1),
            static_cast<int64>(lo) + needLeft,
            static_cast<int64>(hi) - rightAmount
        });

        int64 last = min({
            static_cast<int64>(hi - 1),
            static_cast<int64>(hi) - needRight,
            static_cast<int64>(lo) + leftAmount
        });

        if (first == last) {
            prefixSum[static_cast<int>(first)] = target;
            return static_cast<int>(first);
        }

        int position;

        if (useInterpolation) {
            i128 numerator =
                static_cast<i128>(target - sumLo) * (hi - lo);
            int64 offset =
                static_cast<int64>(numerator / (sumHi - sumLo));

            int64 candidate = static_cast<int64>(lo) + offset;
            candidate = max(candidate, first);
            candidate = min(candidate, last);
            position = static_cast<int>(candidate);
        } else {
            position = static_cast<int>(first + (last - first) / 2);
        }

        int64 value = getPrefix(position);

        if (value == target) return position;

        if (value < target) {
            lo = position;
            sumLo = value;
        } else {
            hi = position;
            sumHi = value;
        }

        int width = hi - lo;
        if (useInterpolation && 2 * width > previousWidth) {
            useInterpolation = false;
        }
        previousWidth = width;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    prefixSum[0] = 0;

    int64 total = query(1, n);
    prefixSum[n] = total;

    int left = 0;
    int right = n;
    int64 blockSum = total;

    while (true) {
        int64 blockLength = right - left;

        if (blockLength == 1) {
            cout << "! " << blockSum << '\n' << flush;
            return 0;
        }

        int64 lowerMaximum =
            minimumPossibleMaximum(blockSum, blockLength);
        int64 upperMaximum =
            maximumPossibleElement(blockSum, blockLength);

        if (lowerMaximum == upperMaximum) {
            cout << "! " << lowerMaximum << '\n' << flush;
            return 0;
        }

        int64 target = prefixSum[left] + blockSum / 2;
        int middle = findHalfBoundary(
            target, left, right, upperMaximum
        );

        if (middle - left <= right - middle) {
            right = middle;
        } else {
            left = middle;
        }

        blockSum /= 2;
    }
}
