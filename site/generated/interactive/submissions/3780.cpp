#include <bits/stdc++.h>
using namespace std;

static int triangleResponse(int a, int b, int c) {
    int x = -a + b + c;
    int y = a - b + c;
    int z = a + b - c;
    if (x <= 0 || y <= 0 || z <= 0) return 0;
    return (a + b + c) * x * y * z;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    unordered_map<unsigned long long, int> cache;
    cache.reserve(30000);

    auto makeKey = [](int a, int b, int c) -> unsigned long long {
        if (a > b) swap(a, b);
        if (b > c) swap(b, c);
        if (a > b) swap(a, b);
        return (static_cast<unsigned long long>(a) << 26) |
               (static_cast<unsigned long long>(b) << 13) |
               static_cast<unsigned long long>(c);
    };

    auto query = [&](int a, int b, int c) -> int {
        if (a > b) swap(a, b);
        if (b > c) swap(b, c);
        if (a > b) swap(a, b);

        unsigned long long key = makeKey(a, b, c);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        cout << "? " << a + 1 << ' ' << b + 1 << ' ' << c + 1 << '\n' << flush;
        int r;
        if (!(cin >> r)) exit(0);
        if (r == -1) exit(0);

        cache.emplace(key, r);
        return r;
    };

    auto isStrongPair = [&](int u, int v) -> bool {
        int vals[4];
        for (int x = 1; x <= 4; ++x) {
            vals[x - 1] = triangleResponse(u, v, x);
        }
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                if (vals[i] == vals[j]) return false;
            }
        }
        return true;
    };

    auto printAnswer = [&](const vector<int>& ans) {
        cout << '!';
        for (int x : ans) cout << ' ' << x;
        cout << '\n' << flush;
    };

    auto printImpossible = [&]() {
        cout << "! -1\n" << flush;
    };

    static int sampleReply[21][21][21];
    memset(sampleReply, 0, sizeof(sampleReply));

    const int MAX_SAMPLE = 12;

    int sampleSize = 3;
    sampleReply[0][1][2] = query(0, 1, 2);

    vector<int> fixedValue;
    long long candidateCount = 0;
    int assigned[21];

    while (true) {
        fixedValue.assign(sampleSize, -2);
        candidateCount = 0;
        bool haveCandidate = false;

        function<void(int)> dfs = [&](int pos) {
            if (pos == sampleSize) {
                ++candidateCount;
                if (!haveCandidate) {
                    haveCandidate = true;
                    for (int i = 0; i < sampleSize; ++i) {
                        fixedValue[i] = assigned[i];
                    }
                } else {
                    for (int i = 0; i < sampleSize; ++i) {
                        if (fixedValue[i] != -1 && fixedValue[i] != assigned[i]) {
                            fixedValue[i] = -1;
                        }
                    }
                }
                return;
            }

            for (int v = 1; v <= 4; ++v) {
                assigned[pos] = v;
                bool ok = true;
                for (int i = 0; i < pos && ok; ++i) {
                    for (int j = i + 1; j < pos; ++j) {
                        if (triangleResponse(assigned[i], assigned[j], v) !=
                            sampleReply[i][j][pos]) {
                            ok = false;
                            break;
                        }
                    }
                }
                if (ok) dfs(pos + 1);
            }
        };

        dfs(0);

        if (sampleSize == n) {
            if (candidateCount == 1) {
                vector<int> ans(n);
                for (int i = 0; i < n; ++i) {
                    ans[i] = fixedValue[i];
                }
                printAnswer(ans);
            } else {
                printImpossible();
            }
            return 0;
        }

        int anchorA = -1, anchorB = -1;
        int anchorU = 0, anchorV = 0;

        for (int i = 0; i < sampleSize && anchorA == -1; ++i) {
            if (fixedValue[i] <= 0) continue;
            for (int j = i + 1; j < sampleSize; ++j) {
                if (fixedValue[j] <= 0) continue;
                if (isStrongPair(fixedValue[i], fixedValue[j])) {
                    anchorA = i;
                    anchorB = j;
                    anchorU = fixedValue[i];
                    anchorV = fixedValue[j];
                    break;
                }
            }
        }

        vector<int> knownOnes;
        if (anchorA == -1) {
            for (int i = 0; i < sampleSize; ++i) {
                if (fixedValue[i] == 1) knownOnes.push_back(i);
            }
        }

        if (anchorA != -1 || knownOnes.size() >= 2) {
            vector<int> knownValue(n, 0);

            if (anchorA != -1) {
                for (int i = 0; i < sampleSize; ++i) {
                    if (fixedValue[i] > 0) knownValue[i] = fixedValue[i];
                }
                knownValue[anchorA] = anchorU;
                knownValue[anchorB] = anchorV;

                int expected[5];
                for (int x = 1; x <= 4; ++x) {
                    expected[x] = triangleResponse(anchorU, anchorV, x);
                }

                for (int i = 0; i < n; ++i) {
                    if (knownValue[i] != 0) continue;
                    int r = query(anchorA, anchorB, i);
                    int value = -1;
                    for (int x = 1; x <= 4; ++x) {
                        if (expected[x] == r) {
                            value = x;
                            break;
                        }
                    }
                    if (value == -1) {
                        printImpossible();
                        return 0;
                    }
                    knownValue[i] = value;
                }

                printAnswer(knownValue);
                return 0;
            }

            int oneA = knownOnes[0];
            int oneB = knownOnes[1];

            vector<char> processed(n, 0);
            knownValue[oneA] = knownValue[oneB] = 1;
            processed[oneA] = processed[oneB] = 1;

            vector<int> nonOnes;
            bool foundAnchor = false;
            int finalAnchorA = -1, finalAnchorB = -1, finalAnchorValue = 0;

            auto responseToEqualNonOne = [&](int r) -> int {
                if (r == 15) return 2;
                if (r == 35) return 3;
                if (r == 63) return 4;
                return 0;
            };

            auto addNonOne = [&](int idx) {
                if (foundAnchor) return;
                for (int y : nonOnes) {
                    int r = query(oneA, y, idx);
                    if (r != 0) {
                        int d = responseToEqualNonOne(r);
                        if (d != 0) {
                            foundAnchor = true;
                            finalAnchorA = y;
                            finalAnchorB = idx;
                            finalAnchorValue = d;
                            knownValue[y] = d;
                            knownValue[idx] = d;
                            return;
                        }
                    }
                }
                nonOnes.push_back(idx);
            };

            for (int i = 0; i < sampleSize; ++i) {
                if (knownValue[i] != 0) continue;
                processed[i] = 1;
                int r = query(oneA, oneB, i);
                if (r == 3) {
                    knownValue[i] = 1;
                } else {
                    addNonOne(i);
                }
                if (foundAnchor) break;
            }

            int pos = sampleSize;

            while (!foundAnchor && pos < n) {
                int remaining = n - pos;

                if (remaining >= 3) {
                    int a = pos, b = pos + 1, c = pos + 2;
                    int r = query(a, b, c);

                    if (r == 3) {
                        knownValue[a] = knownValue[b] = knownValue[c] = 1;
                        processed[a] = processed[b] = processed[c] = 1;
                        pos += 3;
                        continue;
                    }

                    if (r == 48 || r == 243 || r == 768) {
                        int d = (r == 48 ? 2 : (r == 243 ? 3 : 4));
                        knownValue[a] = knownValue[b] = knownValue[c] = d;
                        processed[a] = processed[b] = processed[c] = 1;
                        foundAnchor = true;
                        finalAnchorA = a;
                        finalAnchorB = b;
                        finalAnchorValue = d;
                        break;
                    }

                    if (r == 15 || r == 35) {
                        int d = (r == 15 ? 2 : 3);
                        int r1 = query(oneA, oneB, a);
                        if (r1 == 3) {
                            knownValue[a] = 1;
                            knownValue[b] = knownValue[c] = d;
                            processed[a] = processed[b] = processed[c] = 1;
                            foundAnchor = true;
                            finalAnchorA = b;
                            finalAnchorB = c;
                            finalAnchorValue = d;
                            break;
                        } else {
                            knownValue[a] = d;
                            int r2 = query(oneA, oneB, b);
                            if (r2 == 3) {
                                knownValue[b] = 1;
                                knownValue[c] = d;
                                processed[a] = processed[b] = processed[c] = 1;
                                foundAnchor = true;
                                finalAnchorA = a;
                                finalAnchorB = c;
                                finalAnchorValue = d;
                                break;
                            } else {
                                knownValue[b] = d;
                                knownValue[c] = 1;
                                processed[a] = processed[b] = processed[c] = 1;
                                foundAnchor = true;
                                finalAnchorA = a;
                                finalAnchorB = b;
                                finalAnchorValue = d;
                                break;
                            }
                        }
                    }

                    if (r == 128 || r == 135 || r == 240 ||
                        r == 320 || r == 495) {
                        int arr[3] = {a, b, c};
                        for (int idx : arr) {
                            processed[idx] = 1;
                            addNonOne(idx);
                            if (foundAnchor) break;
                        }
                        if (foundAnchor) break;
                        pos += 3;
                        continue;
                    }

                    int arr[3] = {a, b, c};
                    for (int idx : arr) {
                        processed[idx] = 1;
                        int rr = query(oneA, oneB, idx);
                        if (rr == 3) {
                            knownValue[idx] = 1;
                        } else {
                            addNonOne(idx);
                        }
                        if (foundAnchor) break;
                    }
                    if (foundAnchor) break;
                    pos += 3;
                    continue;
                }

                if (remaining == 2) {
                    int a = pos, b = pos + 1;
                    int r = query(oneA, a, b);

                    if (r == 3) {
                        knownValue[a] = knownValue[b] = 1;
                        processed[a] = processed[b] = 1;
                        pos += 2;
                        continue;
                    }

                    if (r == 15 || r == 35 || r == 63) {
                        int d = (r == 15 ? 2 : (r == 35 ? 3 : 4));
                        knownValue[a] = knownValue[b] = d;
                        processed[a] = processed[b] = 1;
                        foundAnchor = true;
                        finalAnchorA = a;
                        finalAnchorB = b;
                        finalAnchorValue = d;
                        break;
                    }

                    int arr[2] = {a, b};
                    for (int idx : arr) {
                        processed[idx] = 1;
                        int rr = query(oneA, oneB, idx);
                        if (rr == 3) {
                            knownValue[idx] = 1;
                        } else {
                            addNonOne(idx);
                        }
                        if (foundAnchor) break;
                    }
                    if (foundAnchor) break;
                    pos += 2;
                    continue;
                }

                int a = pos;
                processed[a] = 1;
                int r = query(oneA, oneB, a);
                if (r == 3) {
                    knownValue[a] = 1;
                } else {
                    addNonOne(a);
                }
                ++pos;
            }

            if (foundAnchor) {
                int expected[5];
                for (int x = 1; x <= 4; ++x) {
                    expected[x] = triangleResponse(finalAnchorValue,
                                                   finalAnchorValue, x);
                }

                knownValue[finalAnchorA] = finalAnchorValue;
                knownValue[finalAnchorB] = finalAnchorValue;

                for (int i = 0; i < n; ++i) {
                    if (knownValue[i] != 0) continue;
                    int r = query(finalAnchorA, finalAnchorB, i);
                    int value = -1;
                    for (int x = 1; x <= 4; ++x) {
                        if (expected[x] == r) {
                            value = x;
                            break;
                        }
                    }
                    if (value == -1) {
                        printImpossible();
                        return 0;
                    }
                    knownValue[i] = value;
                }

                printAnswer(knownValue);
                return 0;
            }

            if (nonOnes.empty()) {
                for (int i = 0; i < n; ++i) knownValue[i] = 1;
                printAnswer(knownValue);
            } else {
                printImpossible();
            }
            return 0;
        }

        if (sampleSize >= MAX_SAMPLE) {
            printImpossible();
            return 0;
        }

        int newIndex = sampleSize;
        for (int i = 0; i < sampleSize; ++i) {
            for (int j = i + 1; j < sampleSize; ++j) {
                sampleReply[i][j][newIndex] = query(i, j, newIndex);
            }
        }
        ++sampleSize;
    }
}
