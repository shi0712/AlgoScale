#include <bits/stdc++.h>
using namespace std;

using i64 = long long;
using u64 = unsigned long long;

class FastInput {
    static constexpr size_t BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    size_t pos = 0, len = 0;

    char getChar() {
        if (pos == len) {
            len = fread(buf, 1, BUFSIZE, stdin);
            pos = 0;
            if (len == 0) return 0;
        }
        return buf[pos++];
    }

public:
    template <class T>
    bool read(T &out) {
        char c = getChar();
        while (c <= ' ') {
            if (c == 0) return false;
            c = getChar();
        }

        bool neg = false;
        if (c == '-') {
            neg = true;
            c = getChar();
        }

        T value = 0;
        while (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            c = getChar();
        }

        out = neg ? -value : value;
        return true;
    }
};

struct Circle {
    int32_t x, y, r, v;
};

static inline i64 dist2(const Circle &a, const Circle &b) {
    i64 dx = (i64)a.x - b.x;
    i64 dy = (i64)a.y - b.y;
    return dx * dx + dy * dy;
}

/*
   Arc 2*i is the lower arc of circle i, and arc 2*i+1 is the upper arc.

   Non-crossing circles have either nested or disjoint disks. Therefore,
   their vertical slices are nested or disjoint, which gives a sweep-line
   order without evaluating any square roots.
*/
struct ArcLess {
    const vector<Circle> *circles;

    static bool contains(const Circle &outer, const Circle &inner, i64 d2) {
        if (outer.r <= inner.r) return false;
        i64 dr = (i64)outer.r - inner.r;
        return d2 <= dr * dr;
    }

    bool operator()(int a, int b) const {
        if (a == b) return false;

        int ia = a >> 1;
        int ib = b >> 1;
        bool lowerA = (a & 1) == 0;
        bool lowerB = (b & 1) == 0;

        if (ia == ib) return lowerA && !lowerB;

        const Circle &A = (*circles)[ia];
        const Circle &B = (*circles)[ib];
        i64 d2 = dist2(A, B);

        if (contains(A, B, d2)) {
            // Outer lower < inner lower < inner upper < outer upper.
            return lowerA;
        }
        if (contains(B, A, d2)) {
            return !lowerB;
        }

        // Disjoint disks. If their x-projections overlap, their vertical
        // slices are ordered by center y. Equal y can only occur at a
        // horizontal external tangency, where center x provides a tie-break.
        if (A.y != B.y) return A.y < B.y;
        if (A.x != B.x) return A.x < B.x;
        if (A.r != B.r) return A.r < B.r;
        return ia < ib;
    }
};

/*
   Intrusive treap storing the currently active circular arcs.
*/
class ArcTreap {
    struct Node {
        int32_t left, right, parent;
        uint32_t priority;
    };

    const ArcLess less;
    vector<Node> nodes;
    int root = -1;
    uint32_t randomState = 0x9E3779B9u;

    uint32_t nextRandom() {
        randomState ^= randomState << 13;
        randomState ^= randomState >> 17;
        randomState ^= randomState << 5;
        return randomState;
    }

    bool higher(int a, int b) const {
        const Node &A = nodes[a];
        const Node &B = nodes[b];
        if (A.priority != B.priority) return A.priority > B.priority;
        return a > b;
    }

    void rotateUp(int x) {
        int p = nodes[x].parent;
        int g = nodes[p].parent;

        if (nodes[p].left == x) {
            int middle = nodes[x].right;
            nodes[p].left = middle;
            if (middle != -1) nodes[middle].parent = p;
            nodes[x].right = p;
        } else {
            int middle = nodes[x].left;
            nodes[p].right = middle;
            if (middle != -1) nodes[middle].parent = p;
            nodes[x].left = p;
        }

        nodes[p].parent = x;
        nodes[x].parent = g;

        if (g == -1) {
            root = x;
        } else if (nodes[g].left == p) {
            nodes[g].left = x;
        } else {
            nodes[g].right = x;
        }
    }

public:
    ArcTreap(const vector<Circle> &circles, int nodeCount)
        : less{&circles}, nodes(nodeCount) {
        for (Node &node : nodes) {
            node.left = node.right = node.parent = -1;
            node.priority = nextRandom();
        }
    }

    void insert(int x) {
        nodes[x].left = nodes[x].right = nodes[x].parent = -1;

        int cur = root;
        int p = -1;
        while (cur != -1) {
            p = cur;
            if (less(x, cur)) {
                cur = nodes[cur].left;
            } else {
                cur = nodes[cur].right;
            }
        }

        nodes[x].parent = p;
        if (p == -1) {
            root = x;
        } else if (less(x, p)) {
            nodes[p].left = x;
        } else {
            nodes[p].right = x;
        }

        while (nodes[x].parent != -1 &&
               higher(x, nodes[x].parent)) {
            rotateUp(x);
        }
    }

    void erase(int x) {
        while (nodes[x].left != -1 || nodes[x].right != -1) {
            int child;
            if (nodes[x].left == -1) {
                child = nodes[x].right;
            } else if (nodes[x].right == -1) {
                child = nodes[x].left;
            } else {
                child = higher(nodes[x].left, nodes[x].right)
                            ? nodes[x].left
                            : nodes[x].right;
            }
            rotateUp(child);
        }

        int p = nodes[x].parent;
        if (p == -1) {
            root = -1;
        } else if (nodes[p].left == x) {
            nodes[p].left = -1;
        } else {
            nodes[p].right = -1;
        }
        nodes[x].parent = -1;
    }

    int predecessor(int x) const {
        if (nodes[x].left != -1) {
            int cur = nodes[x].left;
            while (nodes[cur].right != -1) cur = nodes[cur].right;
            return cur;
        }

        int p = nodes[x].parent;
        while (p != -1 && nodes[p].left == x) {
            x = p;
            p = nodes[p].parent;
        }
        return p;
    }

    int successor(int x) const {
        if (nodes[x].right != -1) {
            int cur = nodes[x].right;
            while (nodes[cur].left != -1) cur = nodes[cur].left;
            return cur;
        }

        int p = nodes[x].parent;
        while (p != -1 && nodes[p].right == x) {
            x = p;
            p = nodes[p].parent;
        }
        return p;
    }
};

/*
   DSU whose components are also represented as circular singly linked lists.
   This lets Dijkstra contract all zero-cost tangent transfers without storing
   explicit zero-cost graph edges.
*/
struct ComponentDSU {
    vector<int32_t> parent;
    vector<uint32_t> memberNext;

    explicit ComponentDSU(uint32_t n) : parent(n, -1), memberNext(n) {
        iota(memberNext.begin(), memberNext.end(), 0u);
    }

    int find(int x) {
        int r = x;
        while (parent[r] >= 0) r = parent[r];
        while (parent[x] >= 0) {
            int p = parent[x];
            parent[x] = r;
            x = p;
        }
        return r;
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;

        if (parent[a] > parent[b]) swap(a, b);
        parent[a] += parent[b];
        parent[b] = a;

        // Joining two circular lists.
        swap(memberNext[a], memberNext[b]);
    }
};

struct EventRecord {
    int32_t x, y;       // Primitive radial direction.
    uint32_t circle;
    uint32_t original;
};

static inline int halfPlane(int32_t x, int32_t y) {
    return (y > 0 || (y == 0 && x > 0)) ? 0 : 1;
}

int main() {
    FastInput input;

    int n;
    i64 sx, sy, tx, ty;
    if (!input.read(n)) return 0;
    input.read(sx);
    input.read(sy);
    input.read(tx);
    input.read(ty);

    vector<Circle> circles(n);
    vector<uint32_t> sCircles, tCircles;

    for (int i = 0; i < n; ++i) {
        i64 x, y, r, v;
        input.read(x);
        input.read(y);
        input.read(r);
        input.read(v);

        circles[i] = {
            (int32_t)x,
            (int32_t)y,
            (int32_t)r,
            (int32_t)v
        };

        i64 dx = sx - x;
        i64 dy = sy - y;
        if (dx * dx + dy * dy == r * r) sCircles.push_back(i);

        dx = tx - x;
        dy = ty - y;
        if (dx * dx + dy * dy == r * r) tCircles.push_back(i);
    }

    if (sx == tx && sy == ty) {
        cout << "0\n";
        return 0;
    }

    /*
       Sweep from left to right. Only circle extrema are sweep events.
       Insertions are processed before deletions at equal x so that circles
       tangent at a vertical extremum are simultaneously active.
    */
    vector<u64> tangentLinks;
    tangentLinks.reserve((size_t)2 * n);

    {
        vector<u64> events;
        events.reserve((size_t)2 * n);

        auto encode = [](i64 x, uint32_t id, bool deletion) -> u64 {
            u64 shifted = (u64)(x + 2000000000LL);
            uint32_t low = id | (deletion ? 0x80000000u : 0u);
            return (shifted << 32) | low;
        };

        for (int i = 0; i < n; ++i) {
            i64 left = (i64)circles[i].x - circles[i].r;
            i64 right = (i64)circles[i].x + circles[i].r;
            events.push_back(encode(left, (uint32_t)i, false));
            events.push_back(encode(right, (uint32_t)i, true));
        }
        sort(events.begin(), events.end());

        ArcTreap active(circles, 2 * n);

        auto tangent = [&](int a, int b) {
            int i = a >> 1;
            int j = b >> 1;
            if (i == j) return;

            i64 d2 = dist2(circles[i], circles[j]);
            i64 sum = (i64)circles[i].r + circles[j].r;
            i64 diff = llabs((i64)circles[i].r - circles[j].r);

            if (d2 == sum * sum || d2 == diff * diff) {
                uint32_t lo = (uint32_t)min(i, j);
                uint32_t hi = (uint32_t)max(i, j);
                tangentLinks.push_back(((u64)lo << 32) | hi);
            }
        };

        auto testNeighbors = [&](int x) {
            int p = active.predecessor(x);
            if (p != -1) tangent(p, x);
            int s = active.successor(x);
            if (s != -1) tangent(x, s);
        };

        for (u64 event : events) {
            uint32_t low = (uint32_t)event;
            bool deletion = (low >> 31) != 0;
            int id = (int)(low & 0x7fffffffu);

            if (!deletion) {
                int lowerArc = 2 * id;
                int upperArc = lowerArc + 1;

                active.insert(lowerArc);
                testNeighbors(lowerArc);

                active.insert(upperArc);
                testNeighbors(upperArc);
            } else {
                int lowerArc = 2 * id;
                int upperArc = lowerArc + 1;

                int p = active.predecessor(lowerArc);
                int s = active.successor(lowerArc);
                active.erase(lowerArc);
                if (p != -1 && s != -1) tangent(p, s);

                p = active.predecessor(upperArc);
                s = active.successor(upperArc);
                active.erase(upperArc);
                if (p != -1 && s != -1) tangent(p, s);
            }
        }
    }

    sort(tangentLinks.begin(), tangentLinks.end());
    tangentLinks.erase(unique(tangentLinks.begin(), tangentLinks.end()),
                       tangentLinks.end());

    /*
       Create event records on circles. A contact is represented by the
       primitive radial direction from the circle center to the tangent point.
       Thus all contacts at one point on one circle have identical records.
    */
    vector<EventRecord> records;
    records.reserve(2 * tangentLinks.size() + sCircles.size() + tCircles.size());

    auto addRecord = [&](uint32_t circle, i64 dx, i64 dy) {
        i64 g = std::gcd(std::abs(dx), std::abs(dy));
        dx /= g;
        dy /= g;

        EventRecord rec{
            (int32_t)dx,
            (int32_t)dy,
            circle,
            (uint32_t)records.size()
        };
        records.push_back(rec);
    };

    for (u64 link : tangentLinks) {
        uint32_t a = (uint32_t)(link >> 32);
        uint32_t b = (uint32_t)(link & 0xffffffffu);

        i64 dx = (i64)circles[b].x - circles[a].x;
        i64 dy = (i64)circles[b].y - circles[a].y;
        i64 d2 = dx * dx + dy * dy;
        i64 sum = (i64)circles[a].r + circles[b].r;
        i64 diff = llabs((i64)circles[a].r - circles[b].r);

        if (d2 == sum * sum) {
            // External tangency: the radial directions are opposite.
            addRecord(a, dx, dy);
            addRecord(b, -dx, -dy);
        } else {
            // Internal tangency: both radial directions point from the
            // larger center through the smaller center.
            uint32_t big = circles[a].r > circles[b].r ? a : b;
            uint32_t small = big == a ? b : a;
            i64 ux = (i64)circles[small].x - circles[big].x;
            i64 uy = (i64)circles[small].y - circles[big].y;
            addRecord(a, ux, uy);
            addRecord(b, ux, uy);
        }
    }

    vector<uint32_t> sRecords, tRecords;

    for (uint32_t id : sCircles) {
        sRecords.push_back((uint32_t)records.size());
        addRecord(id, sx - circles[id].x, sy - circles[id].y);
    }
    for (uint32_t id : tCircles) {
        tRecords.push_back((uint32_t)records.size());
        addRecord(id, tx - circles[id].x, ty - circles[id].y);
    }

    vector<u64>().swap(tangentLinks);
    vector<uint32_t>().swap(sCircles);
    vector<uint32_t>().swap(tCircles);

    /*
       Sort all events by circle and exact polar angle.
    */
    sort(records.begin(), records.end(),
         [](const EventRecord &a, const EventRecord &b) {
             if (a.circle != b.circle) return a.circle < b.circle;

             int ha = halfPlane(a.x, a.y);
             int hb = halfPlane(b.x, b.y);
             if (ha != hb) return ha < hb;

             __int128 cross =
                 (__int128)a.x * b.y - (__int128)a.y * b.x;
             return cross > 0;
         });

    vector<uint32_t> recordNode(records.size());
    uint32_t nodeCount = 0;

    for (size_t i = 0; i < records.size(); ++i) {
        const EventRecord &rec = records[i];
        bool isNew =
            i == 0 ||
            records[i - 1].circle != rec.circle ||
            records[i - 1].x != rec.x ||
            records[i - 1].y != rec.y;

        if (isNew) ++nodeCount;
        recordNode[rec.original] = nodeCount - 1;
    }

    ComponentDSU dsu(nodeCount);

    size_t linkCount = records.size() >= sRecords.size() + tRecords.size()
                           ? (records.size() - sRecords.size() - tRecords.size()) / 2
                           : 0;

    for (size_t k = 0; k < linkCount; ++k) {
        dsu.unite(recordNode[2 * k], recordNode[2 * k + 1]);
    }

    for (size_t i = 1; i < sRecords.size(); ++i) {
        dsu.unite(recordNode[sRecords[0]], recordNode[sRecords[i]]);
    }
    for (size_t i = 1; i < tRecords.size(); ++i) {
        dsu.unite(recordNode[tRecords[0]], recordNode[tRecords[i]]);
    }

    uint32_t sourceRoot = (uint32_t)dsu.find(recordNode[sRecords[0]]);
    uint32_t targetRoot = (uint32_t)dsu.find(recordNode[tRecords[0]]);

    /*
       Each event node has a predecessor and successor on its circle.
       weight[node] is the cost of moving from node to successor[node].
    */
    vector<uint32_t> nextNode(nodeCount), previousNode(nodeCount);
    vector<double> weight(nodeCount, 0.0);

    const long double PI = acosl(-1.0L);

    auto arcCost = [&](int32_t ax, int32_t ay, int32_t bx, int32_t by,
                       const Circle &circle) -> double {
        if (circle.v == 0) return 0.0;

        __int128 cross =
            (__int128)ax * by - (__int128)ay * bx;
        __int128 dot =
            (__int128)ax * bx + (__int128)ay * by;

        long double angle =
            atan2l((long double)cross, (long double)dot);
        if (angle < 0) angle += 2.0L * PI;

        long double cost =
            angle * (long double)circle.r * (long double)circle.v;
        return (double)cost;
    };

    size_t pos = 0;
    while (pos < records.size()) {
        uint32_t circleId = records[pos].circle;

        uint32_t firstNode = 0, lastNode = 0;
        int32_t firstX = 0, firstY = 0;
        int32_t lastX = 0, lastY = 0;
        uint32_t count = 0;

        while (pos < records.size() && records[pos].circle == circleId) {
            const EventRecord &rec = records[pos];
            uint32_t node = recordNode[rec.original];

            if (count == 0) {
                firstNode = lastNode = node;
                firstX = lastX = rec.x;
                firstY = lastY = rec.y;
                count = 1;
            } else if (node != lastNode) {
                previousNode[node] = lastNode;
                nextNode[lastNode] = node;
                weight[lastNode] =
                    arcCost(lastX, lastY, rec.x, rec.y, circles[circleId]);

                lastNode = node;
                lastX = rec.x;
                lastY = rec.y;
                ++count;
            }

            ++pos;
        }

        if (count == 1) {
            nextNode[firstNode] = firstNode;
            previousNode[firstNode] = firstNode;
            weight[firstNode] = 0.0;
        } else {
            nextNode[lastNode] = firstNode;
            previousNode[firstNode] = lastNode;
            weight[lastNode] =
                arcCost(lastX, lastY, firstX, firstY, circles[circleId]);
        }
    }

    vector<EventRecord>().swap(records);
    vector<uint32_t>().swap(recordNode);
    vector<uint32_t>().swap(sRecords);
    vector<uint32_t>().swap(tRecords);
    vector<Circle>().swap(circles);

    if (sourceRoot == targetRoot) {
        cout << "0\n";
        return 0;
    }

    /*
       Dijkstra on the event graph. DSU components are traversed through
       their circular member lists, effectively contracting tangent transfers.
    */
    const double INF = numeric_limits<double>::infinity();
    vector<double> distance(nodeCount, INF);

    using QueueEntry = pair<double, uint32_t>;
    priority_queue<QueueEntry, vector<QueueEntry>, greater<QueueEntry>> pq;

    distance[sourceRoot] = 0.0;
    pq.push({0.0, sourceRoot});

    auto relax = [&](uint32_t node, double newDistance) {
        uint32_t root = (uint32_t)dsu.find((int)node);
        if (newDistance < distance[root]) {
            distance[root] = newDistance;
            pq.push({newDistance, root});
        }
    };

    while (!pq.empty()) {
        auto [currentDistance, root] = pq.top();
        pq.pop();

        if (currentDistance > distance[root]) continue;
        if (root == targetRoot) break;

        uint32_t member = root;
        do {
            uint32_t toNext = nextNode[member];
            if (toNext != member) {
                relax(toNext, currentDistance + weight[member]);
            }

            uint32_t toPrevious = previousNode[member];
            if (toPrevious != member) {
                relax(toPrevious, currentDistance + weight[toPrevious]);
            }

            member = dsu.memberNext[member];
        } while (member != root);
    }

    if (!isfinite(distance[targetRoot])) {
        cout << "-1\n";
    } else {
        cout << setprecision(17) << distance[targetRoot] << '\n';
    }

    return 0;
}
