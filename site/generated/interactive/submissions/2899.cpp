#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ld = long double;
using Point = pair<ll, ll>;

static ll cross(const Point& o, const Point& a, const Point& b) {
    return (a.first - o.first) * (b.second - o.second)
         - (a.second - o.second) * (b.first - o.first);
}

static vector<Point> convexHull(vector<Point> points) {
    sort(points.begin(), points.end());
    points.erase(unique(points.begin(), points.end()), points.end());

    if (points.size() <= 1) return points;

    vector<Point> hull;
    for (const Point& p : points) {
        while (hull.size() >= 2 &&
               cross(hull[hull.size() - 2], hull.back(), p) <= 0) {
            hull.pop_back();
        }
        hull.push_back(p);
    }

    size_t lowerSize = hull.size();
    for (int i = (int)points.size() - 2; i >= 0; --i) {
        while (hull.size() > lowerSize &&
               cross(hull[hull.size() - 2], hull.back(), points[i]) <= 0) {
            hull.pop_back();
        }
        hull.push_back(points[i]);
    }

    hull.pop_back();
    return hull;
}

static bool onSegment(const Point& p, const Point& a, const Point& b) {
    if (cross(a, b, p) != 0) return false;
    return min(a.first, b.first) <= p.first &&
           p.first <= max(a.first, b.first) &&
           min(a.second, b.second) <= p.second &&
           p.second <= max(a.second, b.second);
}

static void answerTwiceArea(ll twiceArea) {
    if (twiceArea % 2 == 0) {
        cout << "! " << twiceArea / 2 << " 1" << endl;
    } else {
        cout << "! " << twiceArea << " 2" << endl;
    }
}

static pair<ld, int> mantissaExponent(const string& value) {
    int first = 0;
    while (first + 1 < (int)value.size() && value[first] == '0') {
        ++first;
    }

    int digits = (int)value.size() - first;
    int take = min(digits, 25);
    ld mantissa = 0;

    for (int i = 0; i < take; ++i) {
        mantissa = mantissa * 10 + (value[first + i] - '0');
    }

    return {mantissa, digits - take};
}

static ld fractionValue(const string& numerator,
                        const string& denominator) {
    auto a = mantissaExponent(numerator);
    auto b = mantissaExponent(denominator);

    if (a.first == 0) return 0;

    ld result = a.first / b.first;
    int exponent = a.second - b.second;
    if (exponent != 0) {
        result *= powl(10.0L, exponent);
    }
    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<Point> points(n);
    for (Point& p : points) {
        cin >> p.first >> p.second;
    }

    vector<Point> hull = convexHull(points);

    if (hull.size() >= 3) {
        bool allOnHullBoundary = true;

        for (const Point& p : points) {
            bool found = false;
            for (int i = 0; i < (int)hull.size(); ++i) {
                if (onSegment(p, hull[i], hull[(i + 1) % hull.size()])) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                allOnHullBoundary = false;
                break;
            }
        }

        if (allOnHullBoundary) {
            ll twiceArea = 0;
            for (int i = 0; i < (int)hull.size(); ++i) {
                const Point& a = hull[i];
                const Point& b = hull[(i + 1) % hull.size()];
                twiceArea += a.first * b.second - a.second * b.first;
            }
            answerTwiceArea(llabs(twiceArea));
            return 0;
        }
    }

    map<ll, int> frequency;
    for (const Point& p : points) {
        ++frequency[p.first];
    }

    int distinctX = (int)frequency.size();
    if (distinctX < 2) {
        cout << "! 0 1" << endl;
        return 0;
    }

    vector<ll> x(distinctX + 1);
    vector<int> count(distinctX + 1);

    int position = 1;
    for (const auto& [coordinate, occurrences] : frequency) {
        x[position] = coordinate;
        count[position] = occurrences;
        ++position;
    }

    int intervals = distinctX - 1;
    vector<ll> width(intervals + 1);
    for (int i = 1; i <= intervals; ++i) {
        width[i] = x[i + 1] - x[i];
    }

    auto coefficients = [&](int i, int leftRemoved, int rightRemoved) {
        ll leftCoefficient =
            (i == 1 && count[1] == 1) ? 0 : width[i];
        ll rightCoefficient =
            (i == intervals && count[distinctX] == 1) ? 0 : width[i];

        if (leftRemoved) {
            leftCoefficient += width[i - 1];
        }
        if (rightRemoved) {
            rightCoefficient += width[i + 1];
        }

        if (leftCoefficient == 0 && rightCoefficient > 0) {
            leftCoefficient = rightCoefficient;
        }
        if (rightCoefficient == 0 && leftCoefficient > 0) {
            rightCoefficient = leftCoefficient;
        }

        return pair<ll, ll>{leftCoefficient, rightCoefficient};
    };

    auto validConfiguration = [&](int i,
                                  int leftRemoved,
                                  int removed,
                                  int rightRemoved) {
        if (removed) {
            return !leftRemoved &&
                   !rightRemoved &&
                   count[i] == 1 &&
                   count[i + 1] == 1;
        }

        auto [leftCoefficient, rightCoefficient] =
            coefficients(i, leftRemoved, rightRemoved);

        ll denominator = leftCoefficient + rightCoefficient;
        if (denominator == 0) return true;

        ll numerator =
            x[i] * denominator + width[i] * rightCoefficient;
        ll divisor = gcd(numerator, denominator);

        return denominator / divisor <= 1000;
    };

    const int NEGATIVE_INFINITY = -1000000000;

    vector<array<array<int, 2>, 2>> parent(intervals + 1);
    for (auto& layer : parent) {
        for (auto& row : layer) {
            row.fill(-1);
        }
    }

    int current[2][2] = {
        {NEGATIVE_INFINITY, NEGATIVE_INFINITY},
        {NEGATIVE_INFINITY, NEGATIVE_INFINITY}
    };
    current[0][0] = 0;
    current[0][1] = 1;

    for (int i = 1; i < intervals; ++i) {
        int next[2][2] = {
            {NEGATIVE_INFINITY, NEGATIVE_INFINITY},
            {NEGATIVE_INFINITY, NEGATIVE_INFINITY}
        };

        for (int leftRemoved = 0; leftRemoved <= 1; ++leftRemoved) {
            for (int removed = 0; removed <= 1; ++removed) {
                if (current[leftRemoved][removed] ==
                    NEGATIVE_INFINITY) {
                    continue;
                }

                for (int rightRemoved = 0;
                     rightRemoved <= 1;
                     ++rightRemoved) {
                    if (!validConfiguration(
                            i, leftRemoved, removed, rightRemoved)) {
                        continue;
                    }

                    int candidate =
                        current[leftRemoved][removed] + rightRemoved;

                    if (candidate > next[removed][rightRemoved]) {
                        next[removed][rightRemoved] = candidate;
                        parent[i + 1][removed][rightRemoved] =
                            leftRemoved;
                    }
                }
            }
        }

        memcpy(current, next, sizeof(current));
    }

    int best = NEGATIVE_INFINITY;
    int finalLeftRemoved = 0;
    int finalRemoved = 0;

    for (int leftRemoved = 0; leftRemoved <= 1; ++leftRemoved) {
        for (int removed = 0; removed <= 1; ++removed) {
            if (current[leftRemoved][removed] ==
                NEGATIVE_INFINITY) {
                continue;
            }

            if (!validConfiguration(
                    intervals, leftRemoved, removed, 0)) {
                continue;
            }

            if (current[leftRemoved][removed] > best) {
                best = current[leftRemoved][removed];
                finalLeftRemoved = leftRemoved;
                finalRemoved = removed;
            }
        }
    }

    vector<int> removed(intervals + 2, 0);

    if (intervals == 1) {
        removed[1] = finalRemoved;
    } else {
        int leftRemoved = finalLeftRemoved;
        int currentRemoved = finalRemoved;

        for (int i = intervals; i >= 2; --i) {
            removed[i] = currentRemoved;
            int previous =
                parent[i][leftRemoved][currentRemoved];
            currentRemoved = leftRemoved;
            leftRemoved = previous;
        }
        removed[1] = currentRemoved;
    }

    ld twiceAreaApproximation = 0;

    for (int i = 1; i <= intervals; ++i) {
        if (removed[i]) continue;

        auto [leftCoefficient, rightCoefficient] =
            coefficients(i, removed[i - 1], removed[i + 1]);

        ll totalCoefficient =
            leftCoefficient + rightCoefficient;
        if (totalCoefficient == 0) continue;

        ll numerator =
            x[i] * totalCoefficient +
            width[i] * rightCoefficient;
        ll denominator = totalCoefficient;

        ll divisor = gcd(numerator, denominator);
        numerator /= divisor;
        denominator /= divisor;

        cout << "? " << numerator << ' ' << denominator << endl;

        string responseNumerator, responseDenominator;
        if (!(cin >> responseNumerator)) return 0;
        if (responseNumerator == "-1") return 0;
        if (!(cin >> responseDenominator)) return 0;
        if (responseDenominator == "-1") return 0;

        ld sliceLength =
            fractionValue(responseNumerator, responseDenominator);

        twiceAreaApproximation +=
            (ld)totalCoefficient * sliceLength;
    }

    ll twiceArea = llroundl(twiceAreaApproximation);
    answerTwiceArea(twiceArea);
    return 0;
}
