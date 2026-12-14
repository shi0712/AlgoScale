#include <bits/stdc++.h>
using namespace std;

struct Point {
    long long x, y;
    bool operator<(const Point& other) const {
        if (x != other.x) return x < other.x;
        return y < other.y;
    }
    bool operator==(const Point& other) const {
        return x == other.x && y == other.y;
    }
};

static long long cross(const Point& a, const Point& b, const Point& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

static vector<Point> convexHull(vector<Point> p) {
    sort(p.begin(), p.end());
    p.erase(unique(p.begin(), p.end()), p.end());
    if (p.size() <= 1) return p;

    vector<Point> lower, upper;
    for (const Point& pt : p) {
        while (lower.size() >= 2 &&
               cross(lower[lower.size() - 2], lower.back(), pt) <= 0) {
            lower.pop_back();
        }
        lower.push_back(pt);
    }
    for (int i = (int)p.size() - 1; i >= 0; --i) {
        const Point& pt = p[i];
        while (upper.size() >= 2 &&
               cross(upper[upper.size() - 2], upper.back(), pt) <= 0) {
            upper.pop_back();
        }
        upper.push_back(pt);
    }

    lower.pop_back();
    upper.pop_back();
    lower.insert(lower.end(), upper.begin(), upper.end());
    return lower;
}

static long long twicePolygonArea(const vector<Point>& poly) {
    long long sum = 0;
    int m = (int)poly.size();
    for (int i = 0; i < m; ++i) {
        const Point& a = poly[i];
        const Point& b = poly[(i + 1) % m];
        sum += a.x * b.y - a.y * b.x;
    }
    return llabs(sum);
}

static void printAnswer(long long twiceArea) {
    twiceArea = llabs(twiceArea);
    if (twiceArea % 2 == 0) {
        cout << "! " << twiceArea / 2 << " 1\n";
    } else {
        cout << "! " << twiceArea << " 2\n";
    }
    cout.flush();
}

struct MantExp {
    long double mantissa;
    long long exponent;
};

static MantExp decimalMantissa(const string& token) {
    int n = (int)token.size();
    int pos = 0;
    while (pos < n && token[pos] == '+') ++pos;

    while (pos < n && token[pos] == '0') ++pos;
    if (pos == n) return {0.0L, 0};

    int len = n - pos;
    int take = min(len, 30);

    long double value = 0.0L;
    for (int i = 0; i < take; ++i) {
        value = value * 10.0L + (token[pos + i] - '0');
    }
    value /= powl(10.0L, (long double)(take - 1));

    return {value, (long long)len - 1};
}

static long double ratioFromStrings(const string& num, const string& den) {
    MantExp a = decimalMantissa(num);
    if (a.mantissa == 0.0L) return 0.0L;
    MantExp b = decimalMantissa(den);

    long long expDiff = a.exponent - b.exponent;
    return (a.mantissa / b.mantissa) *
           powl(10.0L, (long double)expDiff);
}

static long double queryLength(long long p, long long q) {
    long long g = std::gcd(llabs(p), llabs(q));
    if (g > 0) {
        p /= g;
        q /= g;
    }

    cout << "? " << p << ' ' << q << endl;

    string num, den;
    if (!(cin >> num)) exit(0);
    if (!num.empty() && num[0] == '-') exit(0);
    if (!(cin >> den)) exit(0);
    if (!den.empty() && den[0] == '-') exit(0);

    return ratioFromStrings(num, den);
}

static long double sliceLength(const vector<Point>& poly, long double x) {
    vector<long double> ys;
    int m = (int)poly.size();

    for (int i = 0; i < m; ++i) {
        const Point& a = poly[i];
        const Point& b = poly[(i + 1) % m];

        long double x1 = (long double)a.x;
        long double x2 = (long double)b.x;

        if (x1 == x2) continue;
        if ((x > min(x1, x2)) && (x < max(x1, x2))) {
            long double t = (x - x1) / (x2 - x1);
            long double y = (long double)a.y +
                            t * ((long double)b.y - a.y);
            ys.push_back(y);
        }
    }

    sort(ys.begin(), ys.end());

    long double result = 0.0L;
    for (size_t i = 0; i + 1 < ys.size(); i += 2) {
        result += ys[i + 1] - ys[i];
    }
    return result;
}

static long double runBaseline(const vector<int>& sortedX,
                               const vector<int>& counts) {
    int d = (int)sortedX.size();
    if (d <= 1) return 0.0L;

    long double area = 0.0L;

    bool allSingle = true;
    for (int c : counts) {
        if (c != 1) {
            allSingle = false;
            break;
        }
    }

    if (allSingle) {
        long double previousLength = 0.0L;
        long long previousX = sortedX[0];

        for (int i = 1; i + 1 < d; ++i) {
            long double currentLength = queryLength(sortedX[i], 1);
            long double width = (long double)(sortedX[i] - previousX);
            area += width * (previousLength + currentLength) / 2.0L;
            previousLength = currentLength;
            previousX = sortedX[i];
        }

        long double width = (long double)(sortedX[d - 1] - previousX);
        area += width * previousLength / 2.0L;
    } else {
        for (int i = 0; i + 1 < d; ++i) {
            long long a = sortedX[i];
            long long b = sortedX[i + 1];

            long double length;
            if ((a + b) % 2 == 0) {
                length = queryLength((a + b) / 2, 1);
            } else {
                length = queryLength(a + b, 2);
            }

            area += (long double)(b - a) * length;
        }
    }

    return area;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<Point> points(n);
    for (int i = 0; i < n; ++i) {
        cin >> points[i].x >> points[i].y;
    }

    if (n == 3) {
        long long twiceArea = llabs(cross(points[0], points[1], points[2]));
        printAnswer(twiceArea);
        return 0;
    }

    vector<Point> hull = convexHull(points);

    if (hull.size() <= 2) {
        printAnswer(0);
        return 0;
    }

    if (n == 4) {
        if (hull.size() == 4) {
            printAnswer(twicePolygonArea(hull));
            return 0;
        }

        if (hull.size() == 3) {
            Point inner{};
            bool foundInner = false;
            for (const Point& p : points) {
                bool onHull = false;
                for (const Point& h : hull) {
                    if (p == h) {
                        onHull = true;
                        break;
                    }
                }
                if (!onHull) {
                    inner = p;
                    foundInner = true;
                    break;
                }
            }

            if (foundInner) {
                bool onBoundary = false;
                for (int i = 0; i < 3; ++i) {
                    const Point& a = hull[i];
                    const Point& b = hull[(i + 1) % 3];
                    if (cross(a, b, inner) == 0 &&
                        min(a.x, b.x) <= inner.x && inner.x <= max(a.x, b.x) &&
                        min(a.y, b.y) <= inner.y && inner.y <= max(a.y, b.y)) {
                        onBoundary = true;
                        break;
                    }
                }

                if (onBoundary) {
                    printAnswer(twicePolygonArea(hull));
                    return 0;
                }

                vector<vector<Point>> candidates;
                vector<long long> candidateAreas;

                for (int i = 0; i < 3; ++i) {
                    const Point& a = hull[i];
                    const Point& b = hull[(i + 1) % 3];
                    const Point& c = hull[(i + 2) % 3];

                    vector<Point> poly = {a, inner, b, c};
                    candidates.push_back(poly);
                    candidateAreas.push_back(twicePolygonArea(poly));
                }

                if (candidateAreas[0] == candidateAreas[1] &&
                    candidateAreas[1] == candidateAreas[2]) {
                    printAnswer(candidateAreas[0]);
                    return 0;
                }

                vector<int> distinctX;
                for (const Point& p : points) distinctX.push_back((int)p.x);
                sort(distinctX.begin(), distinctX.end());
                distinctX.erase(unique(distinctX.begin(), distinctX.end()),
                                distinctX.end());

                long double bestSeparation = -1.0L;
                long long bestP = 0, bestQ = 8;

                for (int i = 0; i + 1 < (int)distinctX.size(); ++i) {
                    long long left = distinctX[i];
                    long long right = distinctX[i + 1];
                    if (left == right) continue;

                    for (int k = 1; k <= 7; ++k) {
                        long long pInt = 8 * left + (right - left) * k;
                        long double x = (long double)pInt / 8.0L;

                        vector<long double> vals(3);
                        for (int j = 0; j < 3; ++j) {
                            vals[j] = sliceLength(candidates[j], x);
                        }

                        long double sep = 1e100L;
                        for (int a = 0; a < 3; ++a) {
                            for (int b = a + 1; b < 3; ++b) {
                                if (candidateAreas[a] != candidateAreas[b]) {
                                    sep = min(sep, fabsl(vals[a] - vals[b]));
                                }
                            }
                        }

                        if (sep > bestSeparation) {
                            bestSeparation = sep;
                            bestP = pInt;
                            bestQ = 8;
                        }
                    }
                }

                if (bestSeparation > 1e-12L) {
                    long double x = (long double)bestP / (long double)bestQ;
                    long double response = queryLength(bestP, bestQ);

                    long double minDist = 1e100L;
                    int bestIndex = -1;
                    for (int j = 0; j < 3; ++j) {
                        long double expected = sliceLength(candidates[j], x);
                        long double dist = fabsl(response - expected);
                        if (dist < minDist) {
                            minDist = dist;
                            bestIndex = j;
                        }
                    }

                    if (bestIndex != -1 && minDist < 1e-7L) {
                        long long chosenArea = candidateAreas[bestIndex];
                        bool ambiguous = false;

                        for (int j = 0; j < 3; ++j) {
                            if (candidateAreas[j] != chosenArea) {
                                long double expected = sliceLength(candidates[j], x);
                                if (fabsl(response - expected) < 1e-9L) {
                                    ambiguous = true;
                                    break;
                                }
                            }
                        }

                        if (!ambiguous) {
                            printAnswer(chosenArea);
                            return 0;
                        }
                    }
                }
            }
        }
    }

    map<int, int> xCountMap;
    for (const Point& p : points) {
        ++xCountMap[(int)p.x];
    }

    vector<int> sortedX;
    vector<int> counts;
    for (const auto& [x, cnt] : xCountMap) {
        sortedX.push_back(x);
        counts.push_back(cnt);
    }

    long double area = runBaseline(sortedX, counts);
    long long twiceArea = llroundl(area * 2.0L);
    if (twiceArea < 0) twiceArea = -twiceArea;

    printAnswer(twiceArea);
    return 0;
}
