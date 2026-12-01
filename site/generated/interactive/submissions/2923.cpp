#include <bits/stdc++.h>
using namespace std;

int n;

long long ask(int i, int j, int k) {
    cout << "? " << i << ' ' << j << ' ' << k << '\n' << flush;

    long long result;
    if (!(cin >> result) || result == -1) {
        exit(0);
    }
    return result;
}

[[noreturn]] void answer(int i, int j) {
    cout << "! " << i << ' ' << j << '\n' << flush;
    exit(0);
}

int otherIndex(int i) {
    return i == 1 ? 2 : 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) {
        return 0;
    }

    vector<int> remaining(n);
    iota(remaining.begin(), remaining.end(), 1);

    uint64_t seed =
        static_cast<uint64_t>(
            chrono::steady_clock::now().time_since_epoch().count());
    mt19937_64 rng(seed);
    shuffle(remaining.begin(), remaining.end(), rng);

    vector<int> knownNonzero;

    int x = -1;
    int y = -1;
    int middle = -1;
    long long currentRange = -1;

    while (x == -1) {
        int count = static_cast<int>(remaining.size());

        if (count == 1) {
            answer(remaining[0], otherIndex(remaining[0]));
        }

        if (count == 2) {
            answer(remaining[0], remaining[1]);
        }

        bool usesFiller = (count == 3);

        int group[4];
        group[0] = remaining[0];
        group[1] = remaining[1];
        group[2] = remaining[2];

        if (usesFiller) {
            group[3] = knownNonzero.back();
        } else {
            group[3] = remaining[3];
        }

        long long without[4];

        for (int omitted = 0; omitted < 3; ++omitted) {
            int triple[3];
            int size = 0;

            for (int i = 0; i < 4; ++i) {
                if (i != omitted) {
                    triple[size++] = group[i];
                }
            }

            without[omitted] =
                ask(triple[0], triple[1], triple[2]);
        }

        long long fullRange =
            max({without[0], without[1], without[2]});

        vector<int> reduced;
        for (int i = 0; i < 3; ++i) {
            if (without[i] < fullRange) {
                reduced.push_back(i);
            }
        }

        if (usesFiller) {
            if (reduced.size() == 2) {
                answer(group[reduced[0]], group[reduced[1]]);
            }

            if (reduced.size() == 1) {
                int zero = group[reduced[0]];
                answer(zero, otherIndex(zero));
            }

            exit(0);
        }

        if (reduced.size() == 2) {
            x = group[reduced[0]];
            y = group[reduced[1]];
            currentRange = fullRange;

            for (int i = 0; i < 4; ++i) {
                if (i != reduced[0] && i != reduced[1]) {
                    middle = group[i];
                    break;
                }
            }

            remaining.erase(remaining.begin(), remaining.begin() + 4);
            break;
        }

        if (reduced.size() == 1) {
            int omitted = 3;
            int triple[3];
            int size = 0;

            for (int i = 0; i < 4; ++i) {
                if (i != omitted) {
                    triple[size++] = group[i];
                }
            }

            without[3] = ask(triple[0], triple[1], triple[2]);

            if (without[3] < fullRange) {
                x = group[reduced[0]];
                y = group[3];
                currentRange = fullRange;

                for (int i = 0; i < 4; ++i) {
                    if (i != reduced[0] && i != 3) {
                        middle = group[i];
                        break;
                    }
                }

                remaining.erase(
                    remaining.begin(), remaining.begin() + 4);
                break;
            }

            int keep = reduced[0];
            for (int i = 0; i < 4; ++i) {
                if (i != keep) {
                    knownNonzero.push_back(group[i]);
                }
            }

            vector<int> next;
            next.reserve(count - 3);
            next.push_back(group[keep]);

            for (int i = 4; i < count; ++i) {
                next.push_back(remaining[i]);
            }

            remaining.swap(next);
            continue;
        }

        knownNonzero.push_back(group[0]);
        knownNonzero.push_back(group[1]);
        knownNonzero.push_back(group[2]);

        vector<int> next;
        next.reserve(count - 3);
        next.push_back(group[3]);

        for (int i = 4; i < count; ++i) {
            next.push_back(remaining[i]);
        }

        remaining.swap(next);
    }

    size_t position = 0;

    while (position + 1 < remaining.size()) {
        int u = remaining[position];
        int v = remaining[position + 1];
        position += 2;

        long long withX = ask(x, u, v);
        long long withY = ask(y, u, v);
        long long newRange = max(withX, withY);

        if (newRange <= currentRange) {
            continue;
        }

        if (withX == withY) {
            x = u;
            y = v;
            currentRange = newRange;
            continue;
        }

        if (withX > withY) {
            long long discriminator = ask(x, u, middle);

            if (discriminator == newRange) {
                y = u;
            } else {
                y = v;
            }
        } else {
            long long discriminator = ask(y, u, middle);

            if (discriminator == newRange) {
                x = u;
            } else {
                x = v;
            }
        }

        currentRange = newRange;
    }

    if (position < remaining.size()) {
        int index = remaining[position];
        long long newRange = ask(x, y, index);

        if (newRange > currentRange) {
            long long discriminator = ask(x, index, middle);

            if (discriminator == newRange) {
                y = index;
            } else {
                x = index;
            }

            currentRange = newRange;
        }
    }

    answer(x, y);
}
