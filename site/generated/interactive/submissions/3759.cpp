#include <bits/stdc++.h>
using namespace std;

static vector<int> ordv, tempv;

static void terminate_now() {
    exit(0);
}

static int ask_less(int a, int b) {
    printf("? %d %d\n", a, b);
    fflush(stdout);

    int response;
    if (scanf("%d", &response) != 1 || response == -1) {
        terminate_now();
    }
    return response;
}

static int perform_add(int a, int b) {
    printf("+ %d %d\n", a, b);
    fflush(stdout);

    int label;
    if (scanf("%d", &label) != 1 || label == -1) {
        terminate_now();
    }
    return label;
}

static void merge_sort(int left, int right) {
    if (right - left <= 1) return;

    int mid = (left + right) / 2;
    merge_sort(left, mid);
    merge_sort(mid, right);

    int i = left, j = mid, k = left;

    while (i < mid && j < right) {
        // Stable merge: take right only if ordv[j] < ordv[i].
        if (ask_less(ordv[j], ordv[i])) {
            tempv[k++] = ordv[j++];
        } else {
            tempv[k++] = ordv[i++];
        }
    }

    while (i < mid) tempv[k++] = ordv[i++];
    while (j < right) tempv[k++] = ordv[j++];

    for (int p = left; p < right; ++p) {
        ordv[p] = tempv[p];
    }
}

int main() {
    int N;
    if (scanf("%d", &N) != 1) return 0;

    ordv.resize(N);
    tempv.resize(N);

    for (int i = 0; i < N; ++i) {
        ordv[i] = i + 1;
    }

    // For N = 2 the final addition is immediately safe and no comparison is needed.
    if (N > 2) {
        merge_sort(0, N);
    }

    vector<int> current(ordv.begin(), ordv.end());
    current.reserve(N + 5);

    // -1: repeated new values tend to be prepended
    //  1: repeated new values tend to be appended
    //  0: no strong tendency, use ordinary binary search
    int mode = 0;

    while (current.size() > 2) {
        int smallest_label = current.front();
        int largest_label = current.back();

        int sum_label = perform_add(smallest_label, largest_label);

        current.erase(current.begin());
        current.pop_back();

        if (current.size() == 1) {
            // Only two values will remain; their order is irrelevant.
            current.push_back(sum_label);
            continue;
        }

        int k = static_cast<int>(current.size());
        int pos = 0;

        if (mode > 0) {
            // Usually appended. Test the upper end first.
            if (!ask_less(sum_label, current[k - 1])) {
                pos = k;
                mode = 1;
            } else {
                // Known: sum_label < current[k - 1].
                int lo = 0, hi = k - 1;
                while (lo < hi) {
                    int mid = (lo + hi) / 2;
                    if (ask_less(sum_label, current[mid])) {
                        hi = mid;
                    } else {
                        lo = mid + 1;
                    }
                }
                pos = lo;
                mode = (pos == 0 ? -1 : 0);
            }
        } else if (mode < 0) {
            // Usually prepended. Test the lower end first.
            if (!ask_less(current[0], sum_label)) {
                pos = 0;
                mode = -1;
            } else {
                // Known: current[0] < sum_label.
                int lo = 1, hi = k;
                while (lo < hi) {
                    int mid = (lo + hi) / 2;
                    if (ask_less(sum_label, current[mid])) {
                        hi = mid;
                    } else {
                        lo = mid + 1;
                    }
                }
                pos = lo;
                mode = (pos == k ? 1 : 0);
            }
        } else {
            // Ordinary binary insertion among all k+1 possible positions.
            int lo = 0, hi = k;
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                if (ask_less(sum_label, current[mid])) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            }
            pos = lo;
            if (pos == 0) mode = -1;
            else if (pos == k) mode = 1;
            else mode = 0;
        }

        current.insert(current.begin() + pos, sum_label);
    }

    // Exactly two values remain; their sum is the required total.
    perform_add(current[0], current[1]);

    printf("!\n");
    fflush(stdout);
    return 0;
}
