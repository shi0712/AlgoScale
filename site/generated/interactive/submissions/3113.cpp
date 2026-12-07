#include <bits/stdc++.h>
using namespace std;

struct Interactor {
    unordered_map<unsigned long long, bool> memo;

    bool before(int a, int b) {
        if (a == b) return false;

        int c = min(a, b);
        int d = max(a, b);
        unsigned long long key =
            (static_cast<unsigned long long>(static_cast<unsigned int>(c)) << 32) |
            static_cast<unsigned int>(d);

        auto it = memo.find(key);
        bool cLess;
        if (it == memo.end()) {
            cout << "? " << c << ' ' << d << '\n' << flush;
            int response;
            if (!(cin >> response) || response == -1) {
                exit(0);
            }
            cLess = (response == 1);
            memo.emplace(key, cLess);
        } else {
            cLess = it->second;
        }

        return a == c ? cLess : !cLess;
    }

    int add(int a, int b) {
        cout << "+ " << a << ' ' << b << '\n' << flush;
        int label;
        if (!(cin >> label) || label == -1) {
            exit(0);
        }
        return label;
    }
} interactor;

struct Node {
    int key;
    Node* child = nullptr;
    Node* sibling = nullptr;
    Node* parent = nullptr;
    Node* prev = nullptr;

    explicit Node(int k) : key(k) {}
};

struct PairingHeap {
    bool isMax;
    Node* root = nullptr;
    unordered_map<int, Node*> where;

    explicit PairingHeap(bool maxHeap) : isMax(maxHeap) {}

    bool wins(Node* a, Node* b) {
        if (isMax) {
            return interactor.before(b->key, a->key);
        }
        return interactor.before(a->key, b->key);
    }

    static void addChild(Node* parent, Node* child) {
        child->parent = parent;
        child->prev = nullptr;
        child->sibling = parent->child;
        if (parent->child != nullptr) {
            parent->child->prev = child;
        }
        parent->child = child;
    }

    Node* merge(Node* a, Node* b) {
        if (a == nullptr) return b;
        if (b == nullptr) return a;

        if (wins(a, b)) {
            addChild(a, b);
            return a;
        }
        addChild(b, a);
        return b;
    }

    Node* mergeChildren(Node* first) {
        if (first == nullptr) return nullptr;

        Node* a = first;
        Node* b = a->sibling;

        if (b == nullptr) {
            a->parent = nullptr;
            a->prev = nullptr;
            a->sibling = nullptr;
            return a;
        }

        Node* rest = b->sibling;

        a->parent = nullptr;
        a->prev = nullptr;
        a->sibling = nullptr;

        b->parent = nullptr;
        b->prev = nullptr;
        b->sibling = nullptr;

        Node* merged = merge(a, b);
        Node* tail = mergeChildren(rest);
        return merge(merged, tail);
    }

    void build(const vector<int>& keys) {
        vector<Node*> current;
        current.reserve(keys.size());

        for (int key : keys) {
            Node* node = new Node(key);
            where[key] = node;
            current.push_back(node);
        }

        while (current.size() > 1) {
            vector<Node*> next;
            next.reserve((current.size() + 1) / 2);

            for (size_t i = 0; i < current.size(); i += 2) {
                if (i + 1 < current.size()) {
                    next.push_back(merge(current[i], current[i + 1]));
                } else {
                    next.push_back(current[i]);
                }
            }
            current.swap(next);
        }

        root = current.empty() ? nullptr : current[0];
    }

    void insert(int key) {
        Node* node = new Node(key);
        where[key] = node;
        root = merge(root, node);
    }

    void erase(int key) {
        auto it = where.find(key);
        if (it == where.end()) return;

        Node* node = it->second;
        Node* parent = node->parent;
        Node* left = node->prev;
        Node* right = node->sibling;

        Node* replacement = mergeChildren(node->child);

        if (parent == nullptr) {
            root = replacement;
            if (replacement != nullptr) {
                replacement->parent = nullptr;
                replacement->prev = nullptr;
                replacement->sibling = nullptr;
            }
        } else {
            if (left != nullptr) {
                left->sibling = (replacement != nullptr ? replacement : right);
            } else {
                parent->child = (replacement != nullptr ? replacement : right);
            }

            if (replacement != nullptr) {
                replacement->parent = parent;
                replacement->prev = left;
                replacement->sibling = right;
            }

            if (right != nullptr) {
                right->prev = (replacement != nullptr ? replacement : left);
            }
        }

        delete node;
        where.erase(it);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n <= 1) {
        cout << "!\n" << flush;
        return 0;
    }

    if (n == 2) {
        interactor.add(1, 2);
        cout << "!\n" << flush;
        return 0;
    }

    vector<int> keys(n);
    iota(keys.begin(), keys.end(), 1);

    PairingHeap minimum(false);
    PairingHeap maximum(true);
    minimum.build(keys);
    maximum.build(keys);

    int remaining = n;

    while (remaining > 3) {
        int low = minimum.root->key;
        int high = maximum.root->key;

        // The maximum element is a leaf in the minimum heap, and vice versa.
        minimum.erase(high);
        maximum.erase(low);
        minimum.erase(low);
        maximum.erase(high);

        int result = interactor.add(low, high);
        minimum.insert(result);
        maximum.insert(result);
        --remaining;
    }

    if (remaining == 2) {
        interactor.add(minimum.root->key, maximum.root->key);
    } else {
        int low = minimum.root->key;
        int high = maximum.root->key;
        int middle = -1;

        for (const auto& entry : minimum.where) {
            if (entry.first != low && entry.first != high) {
                middle = entry.first;
                break;
            }
        }

        int result = interactor.add(low, high);
        interactor.add(middle, result);
    }

    cout << "!\n" << flush;
    return 0;
}
