#pragma once
#include "support.hpp"
using namespace std;
// Stable handles are owned by this heap until destruction. No copy, delete or meld API.
// Removed handles remain allocated but become inactive, preventing dangling pointers.
class FibonacciHeap {
public:
    struct Node {
        Cost key;
        int value, degree = 0;
        bool marked = false, active = true;
        Node *parent = nullptr, *child = nullptr, *left = this, *right = this;
        Node(Cost k, int v) : key(k), value(v) {}
    };
private:
    Node* minimum_ = nullptr;
    size_t count_ = 0;
    vector<unique_ptr<Node>> storage_;
    static void detach(Node* x) {
        x->left->right = x->right;
        x->right->left = x->left;
        x->left = x->right = x;
    }
    static void splice(Node* anchor, Node* x) {
        x->left = anchor; x->right = anchor->right;
        anchor->right->left = x; anchor->right = x;
    }
    void add_root(Node* x) {
        x->parent = nullptr; 
        x->marked = false;
        if (!minimum_) minimum_ = x;
        else { splice(minimum_, x); 
            if (x->key < minimum_->key) minimum_ = x; }
    }
    static vector<Node*> ring(Node* start) {
        vector<Node*> nodes;
        if (start) { Node* p = start; do { nodes.push_back(p); p = p->right; } while (p != start); }
        return nodes;
    }
    static void link(Node* child, Node* parent) {
        detach(child); 
        child->parent = parent; 
        child->marked = false;
        if (!parent->child) parent->child = child;
        else splice(parent->child, child);
        ++parent->degree;
    }
    void consolidate() {
        // A[d] stores at most one root of degree d. Equal degrees are combined.
        vector<Node*> by_degree(8, nullptr);
        auto roots = ring(minimum_);
        for (Node* x : roots) {
            if (x->parent) continue;  // An earlier root may already have absorbed x.
            int d = x->degree;
            for (;;) {
                if (static_cast<size_t>(d) >= by_degree.size()) by_degree.resize(d + 2, nullptr);
                if (!by_degree[d]) break;
                Node* y = by_degree[d];
                if (y->key < x->key) swap(x, y);
                link(y, x); 
                by_degree[d] = nullptr; 
                ++d;
            }
            by_degree[d] = x;
        }
        minimum_ = nullptr;
        for (Node* x : by_degree) if (x) {
            x->left = x->right = x; 
            add_root(x);
        }
    }
    void cut(Node* x, Node* parent) {
        if (parent->child == x) parent->child = x->right == x ? nullptr : x->right;
        detach(x); 
        --parent->degree; 
        add_root(x);
    }
    void cascading_cut(Node* x) {
        // Losing one child marks a non-root; losing another cuts it too.
        Node* parent = x->parent;
        while (parent) {
            if (!x->marked) { x->marked = true; break; }
            cut(x, parent); 
            x = parent; 
            parent = x->parent;
        }
    }
public:
    FibonacciHeap() = default;
    FibonacciHeap(const FibonacciHeap&) = delete;
    FibonacciHeap& operator=(const FibonacciHeap&) = delete;
    bool empty() const { return count_ == 0; }
    Node* insert(Cost key, int value) {
        storage_.emplace_back(new Node(key, value));
        Node* x = storage_.back().get(); 
        add_root(x); 
        ++count_; 
        return x;
    }
    void decrease_key(Node* x, Cost key) {
        require(x && x->active && key <= x->key, "Invalid decrease-key (same-heap handle required)");
        x->key = key;
        Node* parent = x->parent;
        if (parent && x->key < parent->key) { cut(x, parent); cascading_cut(parent); }
        if (x->key < minimum_->key) minimum_ = x;
    }
    pair<Cost,int> extract_min() {
        require(minimum_ != nullptr, "extract_min on an empty heap");
        Node* z = minimum_;
        for (Node* child : ring(z->child)) { detach(child); add_root(child); }
        z->child = nullptr; z->degree = 0;
        Node* next = z->right;
        bool alone = next == z;
        detach(z); 
        --count_; 
        z->active = false;
        minimum_ = alone ? nullptr : next;
        if (minimum_) consolidate();
        return {z->key, z->value};
    }
    void validate() const {
        set<Node*> seen;
        function<void(Node*,Node*)> visit = [&](Node* start, Node* parent) {
            if (!start) return;
            Node* x = start;
            do {
                require(seen.insert(x).second, "Heap node visited twice");
                require(x->active && x->parent == parent, "Heap ownership invariant");
                require(x->left->right == x && x->right->left == x, "Broken ring");
                require(!parent || parent->key <= x->key, "Heap order violated");
                require(parent || !x->marked, "Root must be unmarked");
                require(x->key >= minimum_->key, "Incorrect minimum");
                require(static_cast<int>(ring(x->child).size()) == x->degree, "Incorrect degree");
                visit(x->child, x); 
                x = x->right;
            } while (x != start);
        };
        visit(minimum_, nullptr);
        require(seen.size() == count_, "Incorrect heap size");
    }
};
