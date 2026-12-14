#include <bits/stdc++.h>
using namespace std;

class FastScanner {
    static constexpr int BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    int idx = 0, size = 0;

    inline char getChar() {
        if (idx >= size) {
            size = (int)fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }

public:
    int nextInt() {
        char c;
        do {
            c = getChar();
        } while (c <= ' ' && c);

        int x = 0;
        while (c >= '0' && c <= '9') {
            x = x * 10 + (c - '0');
            c = getChar();
        }
        return x;
    }
};

struct DynamicFoldingTree {
    int n;
    int active;

    vector<int> dsu, sz;
    vector<int> par;
    vector<int> height;
    vector<int> heapRoot;

    // Leftist max-heap nodes. Index 0 is null.
    vector<int> hpChild, hpKey, hpLeft, hpRight, hpDist;
    vector<int> freeNodes;

    DynamicFoldingTree(int n_) : n(n_), active(n_) {
        dsu.resize(n + 1);
        sz.assign(n + 1, 1);
        par.assign(n + 1, 0);
        height.assign(n + 1, 0);
        heapRoot.assign(n + 1, 0);

        int cap = 3 * n + 100;
        hpChild.reserve(cap);
        hpKey.reserve(cap);
        hpLeft.reserve(cap);
        hpRight.reserve(cap);
        hpDist.reserve(cap);
        freeNodes.reserve(n + 100);

        // Null node.
        hpChild.push_back(0);
        hpKey.push_back(0);
        hpLeft.push_back(0);
        hpRight.push_back(0);
        hpDist.push_back(0);
    }

    inline int findRoot(int x) {
        int r = x;
        while (dsu[r] != r) r = dsu[r];
        while (dsu[x] != x) {
            int nx = dsu[x];
            dsu[x] = r;
            x = nx;
        }
        return r;
    }

    inline int meld(int a, int b) {
        if (!a) return b;
        if (!b) return a;
        if (hpKey[a] < hpKey[b]) swap(a, b);

        hpRight[a] = meld(hpRight[a], b);

        if (hpDist[hpLeft[a]] < hpDist[hpRight[a]]) {
            swap(hpLeft[a], hpRight[a]);
        }
        hpDist[a] = hpDist[hpRight[a]] + 1;
        return a;
    }

    inline int allocNode(int child, int key) {
        int id;
        if (!freeNodes.empty()) {
            id = freeNodes.back();
            freeNodes.pop_back();
            hpChild[id] = child;
            hpKey[id] = key;
            hpLeft[id] = hpRight[id] = 0;
            hpDist[id] = 1;
        } else {
            id = (int)hpChild.size();
            hpChild.push_back(child);
            hpKey.push_back(key);
            hpLeft.push_back(0);
            hpRight.push_back(0);
            hpDist.push_back(1);
        }
        return id;
    }

    inline void releaseNode(int id) {
        freeNodes.push_back(id);
    }

    inline void pushChildEntry(int v, int child, int key) {
        int id = allocNode(child, key);
        heapRoot[v] = meld(heapRoot[v], id);
    }

    // Removes invalid entries from the top until the top is valid.
    // Returns node index, or 0 if empty.
    inline int cleanTop(int v) {
        while (heapRoot[v]) {
            int id = heapRoot[v];
            int w = findRoot(hpChild[id]);

            bool ok = (w != v);
            if (ok) {
                int p = par[w];
                if (p == 0) {
                    ok = false;
                } else if (findRoot(p) != v) {
                    ok = false;
                } else if (height[w] != hpKey[id]) {
                    ok = false;
                }
            }

            if (ok) return id;

            int l = hpLeft[id];
            int r = hpRight[id];
            heapRoot[v] = meld(l, r);
            releaseNode(id);
        }
        return 0;
    }

    // Gets the best valid child, optionally discarding every entry of `discard`.
    // Returns false if no such child exists.
    inline bool getBestChild(int v, int discard, int &child, int &childHeight) {
        while (true) {
            int id = cleanTop(v);
            if (!id) return false;

            int w = findRoot(hpChild[id]);
            if (discard != -1 && w == discard) {
                int l = hpLeft[id];
                int r = hpRight[id];
                heapRoot[v] = meld(l, r);
                releaseNode(id);
                continue;
            }

            child = w;
            childHeight = hpKey[id];
            return true;
        }
    }

    // Gets the best two distinct valid children.
    inline bool getTopTwo(int v, int &c1, int &h1, int &c2, int &h2, bool &has2) {
        int id1 = cleanTop(v);
        if (!id1) return false;

        c1 = findRoot(hpChild[id1]);
        h1 = hpKey[id1];

        int l1 = hpLeft[id1];
        int r1 = hpRight[id1];
        heapRoot[v] = meld(l1, r1);

        has2 = false;
        while (true) {
            int id2 = cleanTop(v);
            if (!id2) break;

            int w = findRoot(hpChild[id2]);
            if (w == c1) {
                int l = hpLeft[id2];
                int r = hpRight[id2];
                heapRoot[v] = meld(l, r);
                releaseNode(id2);
                continue;
            }

            c2 = w;
            h2 = hpKey[id2];
            has2 = true;
            break;
        }

        // Reinsert the first entry.
        hpLeft[id1] = hpRight[id1] = 0;
        hpDist[id1] = 1;
        heapRoot[v] = meld(heapRoot[v], id1);
        return true;
    }

    // Makes child u the new root, assuming v is currently the root and u is a child of v.
    void rotateRoot(int v, int u) {
        v = findRoot(v);
        u = findRoot(u);

        int dummyChild, hViaOthers;
        bool hasOther = getBestChild(v, u, dummyChild, hViaOthers);
        int newHeightV = hasOther ? hViaOthers + 1 : 0;

        // Edge v-u reverses.
        par[u] = 0;
        par[v] = u;
        height[v] = newHeightV;

        pushChildEntry(u, v, newHeightV);

        int bestChildU, bestHeightU;
        bool hasU = getBestChild(u, -1, bestChildU, bestHeightU);
        height[u] = hasU ? bestHeightU + 1 : 0;
    }

    // Merges two symmetric vertices at the same depth along a diameter.
    void mergeNormal(int u, int v) {
        int ru = findRoot(u);
        int rv = findRoot(v);
        if (ru == rv) return;

        int newHeight = height[ru];
        int p = (par[ru] == 0 ? 0 : findRoot(par[ru]));

        if (sz[ru] < sz[rv]) swap(ru, rv);

        dsu[rv] = ru;
        sz[ru] += sz[rv];

        heapRoot[ru] = meld(heapRoot[ru], heapRoot[rv]);
        heapRoot[rv] = 0;

        par[ru] = p;
        height[ru] = newHeight;

        --active;
    }

    // Merges the two middle vertices of an odd-length diameter.
    int mergeCentral(int root, int child) {
        int ru = findRoot(root);
        int rv = findRoot(child);
        if (ru == rv) return ru;

        if (sz[ru] < sz[rv]) swap(ru, rv);

        dsu[rv] = ru;
        sz[ru] += sz[rv];

        heapRoot[ru] = meld(heapRoot[ru], heapRoot[rv]);
        heapRoot[rv] = 0;

        par[ru] = 0;

        int bestChild, bestHeight;
        bool hasBest = getBestChild(ru, -1, bestChild, bestHeight);
        height[ru] = hasBest ? bestHeight + 1 : 0;

        --active;
        return ru;
    }

    void collectPath(int first, int len, vector<int> &path) {
        path.resize(len + 1);
        int cur = first;

        for (int d = 1; d <= len; ++d) {
            cur = findRoot(cur);
            path[d] = cur;

            if (d < len) {
                int nxt, kh;
                getBestChild(cur, -1, nxt, kh);
                cur = nxt;
            }
        }
    }

    long long solve(vector<int> initialParent, vector<int> initialHeight) {
        par = std::move(initialParent);
        height = std::move(initialHeight);

        for (int i = 1; i <= n; ++i) dsu[i] = i;

        // Build initial child heaps.
        for (int v = 2; v <= n; ++v) {
            pushChildEntry(par[v], v, height[v]);
        }

        long long folds = 0;
        int root = 1;

        vector<int> pathA, pathB;

        while (active > 1) {
            int c1 = -1, h1 = -1;
            int c2 = -1, h2 = -1;
            bool has2 = false;

            // Move the root toward a tree center.
            while (true) {
                root = findRoot(root);
                bool has1 = getTopTwo(root, c1, h1, c2, h2, has2);

                if (!has1) break;

                int b1 = h1 + 1;
                int b2 = has2 ? (h2 + 1) : 0;

                if (b1 >= b2 + 2) {
                    rotateRoot(root, c1);
                    root = findRoot(c1);
                } else {
                    break;
                }
            }

            if (active == 1) break;

            // Re-read the two best branches at the center.
            getTopTwo(root, c1, h1, c2, h2, has2);

            int b1 = (c1 != -1 ? h1 + 1 : 0);
            int b2 = (has2 ? h2 + 1 : 0);

            ++folds;

            if (b1 == b2) {
                // Even diameter, unique center `root`.
                int radius = b1;
                if (radius == 0) break;

                // Both c1 and c2 exist.
                collectPath(c1, radius, pathA);
                collectPath(c2, radius, pathB);

                for (int d = 1; d <= radius; ++d) {
                    mergeNormal(pathA[d], pathB[d]);
                }

                root = findRoot(root);
            } else {
                // b1 == b2 + 1: odd diameter, central edge (root, c1).
                int radius = b2;

                if (radius > 0) {
                    // Arm on the old root side is the second-best branch c2.
                    collectPath(c2, radius, pathA);

                    // Arm on the c1 side starts at c1's best child.
                    int firstB, kh;
                    getBestChild(c1, -1, firstB, kh);
                    collectPath(firstB, radius, pathB);
                }

                int newRoot = mergeCentral(root, c1);

                if (radius > 0) {
                    for (int d = 1; d <= radius; ++d) {
                        mergeNormal(pathA[d], pathB[d]);
                    }
                }

                root = findRoot(newRoot);
            }
        }

        return folds;
    }
};

int main() {
    FastScanner fs;

    int T = fs.nextInt();
    string output;
    output.reserve(T * 8);

    while (T--) {
        int N = fs.nextInt();

        if (N == 1) {
            output += "0\n";
            continue;
        }

        int Ecnt = N - 1;
        vector<int> head(N + 1, -1);
        vector<int> to(2 * Ecnt);
        vector<int> nxt(2 * Ecnt);
        int ptr = 0;

        auto addEdge = [&](int u, int v) {
            to[ptr] = v;
            nxt[ptr] = head[u];
            head[u] = ptr++;
        };

        for (int i = 0; i < Ecnt; ++i) {
            int x = fs.nextInt();
            int y = fs.nextInt();
            addEdge(x, y);
            addEdge(y, x);
        }

        // Root initially at vertex 1.
        vector<int> parent(N + 1, 0);
        vector<int> order;
        order.reserve(N);
        order.push_back(1);

        for (int i = 0; i < (int)order.size(); ++i) {
            int v = order[i];
            for (int e = head[v]; e != -1; e = nxt[e]) {
                int w = to[e];
                if (w == parent[v]) continue;
                parent[w] = v;
                order.push_back(w);
            }
        }

        vector<int> height(N + 1, 0);

        for (int i = N - 1; i >= 1; --i) {
            int v = order[i];
            int p = parent[v];
            if (height[p] < height[v] + 1) {
                height[p] = height[v] + 1;
            }
        }

        // Release adjacency memory before creating the heap pool.
        vector<int>().swap(head);
        vector<int>().swap(to);
        vector<int>().swap(nxt);
        vector<int>().swap(order);

        DynamicFoldingTree solver(N);
        long long answer = solver.solve(std::move(parent), std::move(height));

        output += to_string(answer);
        output.push_back('\n');
    }

    fwrite(output.c_str(), 1, output.size(), stdout);
    return 0;
}
