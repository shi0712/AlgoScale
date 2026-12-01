#include <bits/stdc++.h>
using namespace std;

static int read_int() {
    int value;
    if (scanf("%d", &value) != 1 || value < 0) {
        exit(0);
    }
    return value;
}

static int ask(const vector<int>& sequence) {
    printf("? %d", static_cast<int>(sequence.size()));
    for (int label : sequence) {
        printf(" %d", label);
    }
    printf("\n");
    fflush(stdout);
    return read_int();
}

static void add_balanced(int& a, int& b, int count) {
    int best_x = 0;
    pair<int, int> best_score = {INT_MAX, INT_MAX};

    for (int x = 0; x <= count; ++x) {
        int new_a = a + x;
        int new_b = b + count - x;
        pair<int, int> score = {
            max(new_a, new_b),
            abs(new_a - new_b)
        };

        if (score < best_score) {
            best_score = score;
            best_x = x;
        }
    }

    a += best_x;
    b += count - best_x;
}

static int simulate_threshold(int a, int b, int remaining, int threshold) {
    int queries = 0;

    while (remaining > 0) {
        int largest = max(a, b);

        if (largest >= 2 && largest < threshold && remaining >= 2) {
            remaining -= 2;
            add_balanced(a, b, 2);
        } else {
            int take = min(largest, remaining);
            remaining -= take;

            if (take <= 2) {
                add_balanced(a, b, take);
            } else {
                add_balanced(a, b, 1);
            }
        }

        ++queries;
    }

    return queries;
}

int main() {
    int n = read_int();

    vector<int> species_a{0};
    vector<int> species_b;

    long long answer_a = 1;
    int next_label = 1;

    while (next_label < n) {
        int a = static_cast<int>(species_a.size());
        int b = static_cast<int>(species_b.size());
        int remaining = n - next_label;

        bool reference_is_a = (a >= b);
        vector<int>& reference = reference_is_a ? species_a : species_b;
        vector<int>& opposite = reference_is_a ? species_b : species_a;

        int largest = static_cast<int>(reference.size());
        int take;

        if (largest >= 2 && remaining >= 2) {
            int best_threshold = 2;
            int best_cost = INT_MAX;

            for (int threshold = 2; threshold <= largest + 400; ++threshold) {
                int cost = simulate_threshold(a, b, remaining, threshold);
                if (cost < best_cost) {
                    best_cost = cost;
                    best_threshold = threshold;
                }
            }

            if (best_threshold > largest) {
                take = 2;
            } else {
                take = min(largest, remaining);
            }
        } else {
            take = min(largest, remaining);
        }

        vector<int> query;
        query.reserve(2 * take);

        for (int i = 0; i < take; ++i) {
            query.push_back(reference[i]);
            query.push_back(next_label + i);
        }

        int result = ask(query);

        int last_differs = result & 1;
        int earlier_differing = (result - last_differs) / 2;

        if (take >= 2) {
            if (earlier_differing == 0) {
                for (int i = 0; i < take - 1; ++i) {
                    reference.push_back(next_label + i);
                }
            } else if (earlier_differing == take - 1) {
                for (int i = 0; i < take - 1; ++i) {
                    opposite.push_back(next_label + i);
                }
            }
        }

        int last_label = next_label + take - 1;
        if (last_differs == 0) {
            reference.push_back(last_label);
        } else {
            opposite.push_back(last_label);
        }

        int differing_from_reference = earlier_differing + last_differs;

        if (reference_is_a) {
            answer_a += take - differing_from_reference;
        } else {
            answer_a += differing_from_reference;
        }

        next_label += take;
    }

    printf("! %lld\n", answer_a);
    fflush(stdout);
    return 0;
}
