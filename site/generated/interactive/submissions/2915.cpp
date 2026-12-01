#include <bits/stdc++.h>
using namespace std;

static int query_count = 0;

static int ask(int parent, int edge) {
    ++query_count;
    printf("? %d %d\n", parent, edge);
    fflush(stdout);

    int answer;
    if (scanf("%d", &answer) != 1) exit(0);
    if (answer == -1) exit(0);
    if (answer != 0 && answer != 1) exit(0);
    return answer;
}

int main() {
    int m;
    if (scanf("%d", &m) != 1) return 0;

    vector<int> edge_rank(m + 1, -1);

    int level_head[16] = {};
    int level_count[17] = {};
    int max_level = 0;

    for (int edge = 1; edge <= m; ++edge) {
        int D = max_level;

        // Outcomes 0..D are the number of previously processed edges
        // on the same cycle. D+1 denotes a bridge.
        int low = 0;
        int high = D + 1;
        int query_at_boundary[17] = {};

        while (low < high) {
            int boundary = low + (high - low + 1) / 2;
            int parent = (boundary == D + 1)
                       ? 0
                       : level_head[boundary];

            int answer = ask(parent, edge);

            if (answer == 1) {
                query_at_boundary[boundary] = query_count;
                high = boundary - 1;
            } else {
                low = boundary;
            }
        }

        if (low == D + 1) {
            edge_rank[edge] = -1;
            continue;
        }

        int previous_on_cycle = low;

        if (previous_on_cycle >= 15) {
            edge_rank[edge] = 16;
            continue;
        }

        int level = previous_on_cycle + 1;
        if (query_at_boundary[level] == 0) return 0;

        edge_rank[edge] = level;
        level_head[level] = query_at_boundary[level];
        ++level_count[level];
        max_level = max(max_level, level);
    }

    int cycles_of_size[16] = {};

    for (int size = 1; size <= 14; ++size) {
        cycles_of_size[size] =
            level_count[size] - level_count[size + 1];
    }
    cycles_of_size[15] = level_count[15];

    // Size 15 represents all cycle lengths of at least 15.
    int remaining[15][16] = {};

    for (int rank = 1; rank <= 14; ++rank) {
        for (int size = rank; size <= 15; ++size) {
            remaining[rank][size] = cycles_of_size[size];
        }
    }

    vector<int> result(m + 1, -1);

    for (int edge = 1; edge <= m; ++edge) {
        int rank = edge_rank[edge];

        if (rank == -1) {
            result[edge] = -1;
            continue;
        }

        if (rank >= 15) {
            result[edge] = 0;
            continue;
        }

        vector<int> candidates;
        vector<long long> weights;

        for (int size = rank; size <= 15; ++size) {
            if (remaining[rank][size] > 0) {
                candidates.push_back(size);
                weights.push_back(remaining[rank][size]);
            }
        }

        int k = static_cast<int>(candidates.size());
        if (k == 0) return 0;

        int chosen = 0;

        if (k > 1) {
            long long prefix[17] = {};
            long long dp[16][16] = {};
            int split[16][16] = {};

            for (int i = 0; i < k; ++i) {
                prefix[i + 1] = prefix[i] + weights[i];
            }

            for (int length = 2; length <= k; ++length) {
                for (int left = 0; left + length <= k; ++left) {
                    int right = left + length - 1;
                    long long total =
                        prefix[right + 1] - prefix[left];

                    dp[left][right] = LLONG_MAX / 4;

                    for (int middle = left; middle < right; ++middle) {
                        long long cost =
                            dp[left][middle] +
                            dp[middle + 1][right] +
                            total;

                        if (cost < dp[left][right]) {
                            dp[left][right] = cost;
                            split[left][right] = middle;
                        }
                    }
                }
            }

            int left = 0;
            int right = k - 1;

            while (left < right) {
                int middle = split[left][right];
                int level = candidates[middle + 1];

                int answer = ask(level_head[level], edge);

                if (answer == 0) {
                    left = middle + 1;
                } else {
                    right = middle;
                }
            }

            chosen = left;
        }

        int size = candidates[chosen];
        --remaining[rank][size];
        result[edge] = (size == 15 ? 0 : size);
    }

    printf("!");
    for (int edge = 1; edge <= m; ++edge) {
        printf(" %d", result[edge]);
    }
    printf("\n");
    fflush(stdout);

    int confirmation;
    if (scanf("%d", &confirmation) != 1) return 0;
    if (confirmation == -1) return 0;

    return 0;
}
