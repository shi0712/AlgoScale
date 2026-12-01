#include <bits/stdc++.h>
using namespace std;

static int n, k;
static constexpr int MAX_RUNS = 25000;

struct Design {
    int blockSize = 1;
    vector<vector<int>> runs;
    long long cost = LLONG_MAX;
};

static long long totalVisits(const vector<vector<int>>& runs) {
    long long result = 0;
    for (const auto& run : runs) result += (long long)run.size();
    return result;
}

static bool verifyDesign(const Design& design) {
    if (design.runs.empty()) return false;

    int s = design.blockSize;
    if (s <= 0 || s > k || n % s != 0) return false;
    if ((int)design.runs.size() > MAX_RUNS) return false;

    int blocks = n / s;
    vector<unsigned char> covered((size_t)blocks * blocks, 0);
    vector<unsigned char> seen(blocks, 0);

    for (const auto& run : design.runs) {
        if (run.empty()) return false;

        for (int i = 0; i < (int)run.size(); ++i) {
            if (run[i] < 0 || run[i] >= blocks) return false;
            if (i > 0 && run[i - 1] >= run[i]) return false;
            seen[run[i]] = 1;
        }

        for (int i = 0; i < (int)run.size(); ++i) {
            for (int j = i + 1; j < (int)run.size(); ++j) {
                if (1LL * (j - i + 1) * s > k + 1LL) break;
                covered[(size_t)run[i] * blocks + run[j]] = 1;
            }
        }
    }

    for (int i = 0; i < blocks; ++i) {
        if (!seen[i]) return false;
        for (int j = i + 1; j < blocks; ++j) {
            if (!covered[(size_t)i * blocks + j]) return false;
        }
    }

    return true;
}

static Design buildTripleDesign() {
    Design design;
    int s = (k == 1 ? 1 : k / 2);

    if (n % s != 0) return design;

    int blocks = n / s;
    if (blocks < 2 || (blocks & 1)) return design;

    int half = blocks / 2;
    vector<vector<int>> runs;

    for (int middle = 0; middle < half; ++middle) {
        for (int left = 0; left < middle; ++left) {
            runs.push_back({
                left,
                middle,
                half + (half - middle + left)
            });
        }
    }

    for (int a = 0; a < half; ++a) {
        for (int b = a + 1; b < half; ++b) {
            runs.push_back({
                b - a - 1,
                half + a,
                half + b
            });
        }
    }

    for (int i = 0; i < half; ++i) {
        runs.push_back({i, half + (half - 1 - i)});
    }

    design.blockSize = s;
    design.runs = move(runs);
    design.cost = totalVisits(design.runs) * s;
    return design;
}

static int polynomialDegree(unsigned x) {
    return x == 0 ? -1 : 31 - __builtin_clz(x);
}

static unsigned polynomialRemainder(unsigned a, unsigned b) {
    int db = polynomialDegree(b);
    while (polynomialDegree(a) >= db) {
        a ^= b << (polynomialDegree(a) - db);
    }
    return a;
}

static bool isIrreducible(unsigned polynomial, int degree) {
    for (int d = 1; d <= degree / 2; ++d) {
        int middleBits = max(0, d - 1);
        for (int mask = 0; mask < (1 << middleBits); ++mask) {
            unsigned divisor = (1u << d) | 1u | ((unsigned)mask << 1);
            if (polynomialRemainder(polynomial, divisor) == 0) return false;
        }
    }
    return true;
}

static unsigned findIrreduciblePolynomial(int degree) {
    int middleBits = max(0, degree - 1);
    for (int mask = 0; mask < (1 << middleBits); ++mask) {
        unsigned polynomial =
            (1u << degree) | 1u | ((unsigned)mask << 1);
        if (isIrreducible(polynomial, degree)) return polynomial;
    }
    return 0;
}

struct BinaryField {
    int size;
    int degree;
    unsigned modulus;

    explicit BinaryField(int fieldSize) : size(fieldSize), degree(0), modulus(0) {
        while ((1 << degree) < size) ++degree;
        modulus = findIrreduciblePolynomial(degree);
    }

    int multiply(int a, int b) const {
        unsigned x = (unsigned)a;
        unsigned y = (unsigned)b;
        unsigned result = 0;

        for (int bit = 0; bit < degree; ++bit) {
            if (y & 1u) result ^= x;
            y >>= 1u;
            x <<= 1u;
            if (x & (1u << degree)) x ^= modulus;
        }

        return (int)(result & (size - 1));
    }
};

static Design buildAffineDesign(int s, int fieldSize, long long limit) {
    Design design;
    design.blockSize = s;

    if (s <= 0 || n % s != 0 || fieldSize < 2) return design;

    int blocks = n / s;

    if (blocks == 1) {
        design.runs = {{0}};
        design.cost = s;
        return design;
    }

    if (blocks <= fieldSize) {
        vector<int> run(blocks);
        iota(run.begin(), run.end(), 0);
        design.runs.push_back(move(run));
        design.cost = n;
        return design;
    }

    long long spaceSize = fieldSize;
    int dimension = 1;
    while (spaceSize < blocks) {
        spaceSize *= fieldSize;
        ++dimension;
    }

    BinaryField field(fieldSize);
    int coordinateBits = field.degree;

    vector<unsigned char> covered((size_t)blocks * blocks, 0);
    vector<vector<int>> runs;
    long long visits = 0;

    for (int a = 0; a < blocks; ++a) {
        for (int b = a + 1; b < blocks; ++b) {
            if (covered[(size_t)a * blocks + b]) continue;

            int difference = a ^ b;
            vector<int> points;
            points.reserve(fieldSize);

            for (int t = 0; t < fieldSize; ++t) {
                int displacement = 0;

                for (int coordinate = 0; coordinate < dimension; ++coordinate) {
                    int component =
                        (difference >> (coordinate * coordinateBits))
                        & (fieldSize - 1);

                    displacement |=
                        field.multiply(component, t)
                        << (coordinate * coordinateBits);
                }

                int point = a ^ displacement;
                if (point < blocks) points.push_back(point);
            }

            sort(points.begin(), points.end());
            points.erase(unique(points.begin(), points.end()), points.end());

            if (points.size() < 2) return Design();

            for (int i = 0; i < (int)points.size(); ++i) {
                for (int j = i + 1; j < (int)points.size(); ++j) {
                    int x = points[i];
                    int y = points[j];
                    covered[(size_t)x * blocks + y] = 1;
                    covered[(size_t)y * blocks + x] = 1;
                }
            }

            visits += (long long)points.size();
            runs.push_back(move(points));

            if ((int)runs.size() > MAX_RUNS) return Design();
            if (visits * s >= limit) return Design();
        }
    }

    design.runs = move(runs);
    design.cost = visits * s;
    return design;
}

static Design buildGreedyDesign(
    int s,
    int cliqueSize,
    long long limit,
    bool startWithSequentialRun
) {
    Design design;
    design.blockSize = s;

    if (s <= 0 || n % s != 0) return design;

    int blocks = n / s;

    if (blocks == 1) {
        design.runs = {{0}};
        design.cost = s;
        return design;
    }

    vector<unsigned char> covered((size_t)blocks * blocks, 0);
    vector<int> degree(blocks, blocks - 1);
    vector<vector<int>> runs;
    long long remaining = 1LL * blocks * (blocks - 1) / 2;
    long long visits = 0;

    if (startWithSequentialRun) {
        vector<int> initial(blocks);
        iota(initial.begin(), initial.end(), 0);
        runs.push_back(move(initial));
        visits += blocks;

        for (int i = 0; i < blocks; ++i) {
            for (int j = i + 1; j < blocks; ++j) {
                if (1LL * (j - i + 1) * s > k + 1LL) break;
                covered[(size_t)i * blocks + j] = 1;
                covered[(size_t)j * blocks + i] = 1;
                --degree[i];
                --degree[j];
                --remaining;
            }
        }

        if (remaining == 0) {
            design.runs = move(runs);
            design.cost = visits * s;
            return design;
        }

        if (visits * s >= limit) return Design();
    }

    if (cliqueSize < 2) return Design();
    cliqueSize = min(cliqueSize, blocks);

    vector<int> gain(blocks);
    vector<unsigned char> selected(blocks);
    vector<int> run;

    while (remaining > 0) {
        run.clear();
        fill(gain.begin(), gain.end(), 0);
        fill(selected.begin(), selected.end(), 0);

        int first = 0;
        for (int i = 1; i < blocks; ++i) {
            if (degree[i] > degree[first]) first = i;
        }

        if (degree[first] == 0) return Design();

        run.push_back(first);
        selected[first] = 1;

        for (int i = 0; i < blocks; ++i) {
            if (!selected[i] && !covered[(size_t)first * blocks + i]) {
                ++gain[i];
            }
        }

        while ((int)run.size() < cliqueSize) {
            int best = -1;
            long long bestValue = -1;

            for (int i = 0; i < blocks; ++i) {
                if (selected[i] || gain[i] == 0) continue;

                long long value =
                    1LL * gain[i] * (blocks + 1) + degree[i];

                if (value > bestValue) {
                    bestValue = value;
                    best = i;
                }
            }

            if (best == -1) break;

            run.push_back(best);
            selected[best] = 1;

            for (int i = 0; i < blocks; ++i) {
                if (!selected[i] && !covered[(size_t)best * blocks + i]) {
                    ++gain[i];
                }
            }
        }

        if (run.size() < 2) return Design();

        for (int i = 0; i < (int)run.size(); ++i) {
            for (int j = i + 1; j < (int)run.size(); ++j) {
                int x = run[i];
                int y = run[j];

                if (!covered[(size_t)x * blocks + y]) {
                    covered[(size_t)x * blocks + y] = 1;
                    covered[(size_t)y * blocks + x] = 1;
                    --degree[x];
                    --degree[y];
                    --remaining;
                }
            }
        }

        sort(run.begin(), run.end());
        visits += (long long)run.size();
        runs.push_back(run);

        if ((int)runs.size() > MAX_RUNS) return Design();
        if (visits * s >= limit) return Design();
    }

    design.runs = move(runs);
    design.cost = visits * s;
    return design;
}

static void considerDesign(Design candidate, Design& best) {
    if (candidate.cost < best.cost && verifyDesign(candidate)) {
        best = move(candidate);
    }
}

static void resetMemory() {
    cout << "R" << endl;
}

static bool tasteCafe(int zeroBasedIndex) {
    cout << "? " << zeroBasedIndex + 1 << endl;

    string response;
    if (!(cin >> response)) exit(0);

    if (response == "Y") return true;
    if (response == "N") return false;

    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << "! 1" << endl;
        return 0;
    }

    Design best;

    considerDesign(buildTripleDesign(), best);

    for (int s = 1; s <= k; s <<= 1) {
        if (n % s != 0) continue;

        int blocks = n / s;
        int cliqueSize = (s == 1 ? k + 1 : k / s);
        cliqueSize = min(cliqueSize, blocks);

        if (cliqueSize >= 2) {
            considerDesign(
                buildGreedyDesign(s, cliqueSize, best.cost, false),
                best
            );
            considerDesign(
                buildGreedyDesign(s, cliqueSize, best.cost, true),
                best
            );
        }

        int fieldSize = (s == 1 ? k : k / s);
        if (fieldSize >= 2) {
            considerDesign(
                buildAffineDesign(s, fieldSize, best.cost),
                best
            );
        }
    }

    if (best.runs.empty()) {
        best = buildTripleDesign();
        if (!verifyDesign(best)) return 0;
    }

    vector<unsigned char> marked(n, 0);
    bool memoryHasBeenUsed = false;

    for (const auto& blockRun : best.runs) {
        vector<int> cafes;

        for (int block : blockRun) {
            int first = block * best.blockSize;
            int last = first + best.blockSize;

            for (int cafe = first; cafe < last; ++cafe) {
                if (!marked[cafe]) cafes.push_back(cafe);
            }
        }

        if (cafes.size() < 2) continue;

        if (memoryHasBeenUsed) resetMemory();
        memoryHasBeenUsed = true;

        for (int cafe : cafes) {
            if (tasteCafe(cafe)) marked[cafe] = 1;
        }
    }

    int diversity = 0;
    for (int cafe = 0; cafe < n; ++cafe) {
        if (!marked[cafe]) ++diversity;
    }

    cout << "! " << diversity << endl;
    return 0;
}
