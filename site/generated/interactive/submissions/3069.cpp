#include <bits/stdc++.h>
using namespace std;

int n;
vector<long long> pref;
vector<bool> queried;

long long get_pref(int i) {
    if (i == 0) return 0;
    if (queried[i]) return pref[i];
    printf("? 1 %d\n", i);
    fflush(stdout);
    long long res;
    if (scanf("%lld", &res) != 1) exit(0);
    if (res == -1) exit(0);
    queried[i] = true;
    pref[i] = res;
    return res;
}

bool check(long long M, long long S) {
    if (M == 1) return true;
    long long p = M / 2;
    long long current_sum = 0;
    int current_index = 0;
    while (current_sum < S) {
        long long target = current_sum + p;
        int low = current_index + 1, high = n;
        while (low < high) {
            int mid = (low + high) / 2;
            if (get_pref(mid) >= target) high = mid;
            else low = mid + 1;
        }
        int i = low;
        if (get_pref(i) == target) {
            current_index = i;
            current_sum = target;
        } else {
            return true;
        }
    }
    return false;
}

int main() {
    scanf("%d", &n);
    pref.assign(n + 1, 0);
    queried.assign(n + 1, false);
    long long S = get_pref(n);
    if (S == n) {
        printf("! 1\n");
        fflush(stdout);
        return 0;
    }
    int K = 0;
    while ((1LL << (K + 1)) <= S) K++;
    int low = 0, high = K;
    while (low < high) {
        int mid = (low + high + 1) / 2;
        long long M = 1LL << mid;
        if (check(M, S)) low = mid;
        else high = mid - 1;
    }
    long long ans = 1LL << low;
    printf("! %lld\n", ans);
    fflush(stdout);
    return 0;
}
