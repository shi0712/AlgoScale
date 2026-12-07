#include <bits/stdc++.h>
using namespace std;

static inline int outcome(int player, int opponent) {
    if (player == opponent) return 0;
    if (player == (opponent + 1) % 3) return 1;
    return 2;
}

struct Model {
    int kind = 0;
    int feature = 0;
    int init = 0;
    array<int, 9> function{};
    vector<int> pattern;
    int contextFeature = 0;
    int contextLength = 0;
    double prior = 1.0;

    int featureAt(int f, int k, const vector<int>& p, const vector<int>& a) const {
        if (f == 0) return p[k];
        if (f == 1) return a[k];
        int o = outcome(p[k], a[k]);
        if (f == 2) return o;
        if (f == 3) return p[k] * 3 + a[k];
        if (f == 4) return p[k] * 3 + o;
        return a[k] * 3 + o;
    }

    int step(const vector<int>& p, const vector<int>& a, int i) const {
        if (kind == 0) return init;
        if (kind == 1) return pattern[i % (int)pattern.size()];
        if (kind == 2) {
            if (i == 0) return init;
            int x;
            if (feature == 0) x = p[i - 1];
            else if (feature == 1) x = a[i - 1];
            else x = outcome(p[i - 1], a[i - 1]);
            return function[x];
        }

        if (i < contextLength) return init;
        for (int j = i - 1; j >= contextLength; --j) {
            bool same = true;
            for (int q = 0; q < contextLength; ++q) {
                if (featureAt(contextFeature, i - contextLength + q, p, a) !=
                    featureAt(contextFeature, j - contextLength + q, p, a)) {
                    same = false;
                    break;
                }
            }
            if (same) return a[j];
        }
        return init;
    }

    int predict(const vector<int>& p) const {
        vector<int> a;
        a.reserve(p.size());
        for (int i = 0; i < (int)p.size(); ++i) {
            a.push_back(step(p, a, i));
        }
        return step(p, a, (int)p.size());
    }
};

struct Solver {
    vector<Model> models;
    vector<double> weights;
    map<vector<int>, vector<int>> predictionCache;

    void add(Model m) {
        models.push_back(std::move(m));
    }

    void build() {
        for (int c = 0; c < 3; ++c) {
            Model m;
            m.kind = 0;
            m.init = c;
            m.prior = 1.0;
            add(m);
        }

        int pw[6] = {1, 3, 9, 27, 81, 243};
        for (int feature = 0; feature < 3; ++feature) {
            for (int init = 0; init < 3; ++init) {
                for (int code = 0; code < 27; ++code) {
                    Model m;
                    m.kind = 2;
                    m.feature = feature;
                    m.init = init;
                    for (int j = 0; j < 3; ++j) {
                        m.function[j] = (code / pw[j]) % 3;
                    }

                    bool identity = m.function[0] == 0 && m.function[1] == 1 && m.function[2] == 2;
                    bool beat = m.function[0] == 1 && m.function[1] == 2 && m.function[2] == 0;
                    bool lose = m.function[0] == 2 && m.function[1] == 0 && m.function[2] == 1;

                    if (feature == 0) {
                        if (identity || beat) m.prior = (init == 0 ? 2.0 : 0.7);
                        else if (lose) m.prior = (init == 0 ? 1.0 : 0.4);
                        else m.prior = 0.01;
                    } else if (feature == 1) {
                        if (identity || beat || lose) m.prior = (init == 0 ? 0.5 : 0.2);
                        else m.prior = 0.01;
                    } else {
                        m.prior = 0.02;
                    }
                    add(m);
                }
            }
        }

        for (int len = 2; len <= 5; ++len) {
            int total = 1;
            for (int i = 0; i < len; ++i) total *= 3;
            for (int code = 0; code < total; ++code) {
                Model m;
                m.kind = 1;
                int x = code;
                for (int i = 0; i < len; ++i) {
                    m.pattern.push_back(x % 3);
                    x /= 3;
                }
                m.prior = (len == 2 ? 0.01 : (len == 3 ? 0.01 : (len == 4 ? 0.005 : 0.003)));

                if (len == 3) {
                    bool standard = false;
                    for (int shift = 0; shift < 3; ++shift) {
                        if (m.pattern[0] == shift && m.pattern[1] == (shift + 1) % 3 &&
                            m.pattern[2] == (shift + 2) % 3) standard = true;
                        if (m.pattern[0] == shift && m.pattern[1] == (shift + 2) % 3 &&
                            m.pattern[2] == (shift + 1) % 3) standard = true;
                    }
                    if (standard) m.prior = 0.8;
                }
                add(m);
            }
        }

        for (int feature = 0; feature < 6; ++feature) {
            for (int len = 1; len <= 6; ++len) {
                for (int init = 0; init < 3; ++init) {
                    Model m;
                    m.kind = 3;
                    m.contextFeature = feature;
                    m.contextLength = len;
                    m.init = init;
                    m.prior = 0.005;
                    if ((feature == 0 || feature == 1) && len == 1) m.prior = 0.02;
                    add(m);
                }
            }
        }

        weights.resize(models.size());
        double sum = 0;
        for (size_t i = 0; i < models.size(); ++i) {
            weights[i] = models[i].prior;
            sum += weights[i];
        }
        for (double& w : weights) w /= sum;
    }

    static void normalize(vector<double>& w) {
        double sum = 0;
        for (double x : w) sum += x;
        if (sum <= 0) return;
        for (double& x : w) x /= sum;
    }

    const vector<int>& predictions(const vector<int>& p) {
        auto it = predictionCache.find(p);
        if (it != predictionCache.end()) return it->second;
        vector<int> result;
        result.reserve(models.size());
        for (const Model& m : models) result.push_back(m.predict(p));
        return predictionCache.emplace(p, std::move(result)).first->second;
    }

    double evaluate(const vector<int>& p, const vector<double>& w, const vector<int>& pred,
                    int action, int depth, int streak, int wins) {
        vector<double> winWeights(w.size(), 0.0), otherWeights(w.size(), 0.0);
        double winSum = 0, otherSum = 0;
        for (size_t i = 0; i < w.size(); ++i) {
            if (w[i] <= 0) continue;
            if (action == (pred[i] + 1) % 3) {
                winWeights[i] = w[i];
                winSum += w[i];
            } else {
                otherWeights[i] = w[i];
                otherSum += w[i];
            }
        }

        vector<int> next = p;
        next.push_back(action);
        double result = 0;
        double total = winSum + otherSum;
        if (total <= 0) return 0;

        if (winSum > 0) {
            normalize(winWeights);
            result += winSum / total *
                      value(next, winWeights, depth - 1, streak + 1, wins + 1);
        }
        if (otherSum > 0) {
            normalize(otherWeights);
            result += otherSum / total * value(next, otherWeights, depth - 1, 0, wins);
        }
        return result;
    }

    double value(const vector<int>& p, const vector<double>& w, int depth, int streak, int wins) {
        if (streak >= 10) return 10.0 + 1e-3 * wins;
        if (depth == 0) return streak + 1e-3 * wins;
        const vector<int>& pred = predictions(p);
        double best = -1e100;
        for (int action : {1, 0, 2}) {
            best = max(best, evaluate(p, w, pred, action, depth, streak, wins));
        }
        return best;
    }

    int choose(const vector<int>& p, int streak) {
        predictionCache.clear();
        const vector<int>& pred = predictions(p);
        double best = -1e100;
        int bestAction = 1;
        for (int action : {1, 0, 2}) {
            double score = evaluate(p, weights, pred, action, 3, streak, 0);
            if (score > best) {
                best = score;
                bestAction = action;
            }
        }
        return bestAction;
    }

    void update(const vector<int>& pred, int action, bool won) {
        for (size_t i = 0; i < weights.size(); ++i) {
            bool predictedWin = action == (pred[i] + 1) % 3;
            if (predictedWin != won) weights[i] *= 0.1;
        }
        normalize(weights);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Solver solver;
    solver.build();

    vector<int> playerHistory;
    int streak = 0;
    const double wrongFactor = 0.1;
    (void)wrongFactor;

    while (streak < 10) {
        int action = solver.choose(playerHistory, streak);
        const vector<int>& pred = solver.predictions(playerHistory);

        cout << char('R' + action) << '\n' << flush;

        string response;
        if (!(cin >> response)) return 0;
        if (response == "-1") return 0;

        bool won = response == "player";
        if (response != "player" && response != "ai") return 0;

        solver.update(pred, action, won);
        playerHistory.push_back(action);
        streak = won ? streak + 1 : 0;
    }
    return 0;
}
