#pragma once

// ===========================================================================
// Hill Climb Adventure - Data Structures & Algorithms library
// ---------------------------------------------------------------------------
// Every structure below is hand-written and used by the game itself:
//   DynamicArray    - terrain segments, particles, collectibles, leaderboard
//   LinkedList      - live HUD toast/notification feed
//   Stack           - menu navigation history + per-run stunt history
//   Queue           - gameplay event buffer drained after each physics step
//   PriorityQueue   - timed event scheduler (game-over delay, fuel warnings)
//   HashMap         - vehicle configs, player stats, unlocks, achievements
//   SpatialHashGrid - broad-phase partitioning for collectible collision queries
//   Graph           - environment progression network (unlock routes / BFS)
//   Searching       - linear search (course route) + binary search (terrain segments)
//   Sorting         - merge sort with insertion-sort cutoff (leaderboard) and
//                     insertion sort (achievement badges / small arrays)
// ===========================================================================

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace dsa {

// ---------------------------------------------------------------------------
// DynamicArray<T>: contiguous growable array with explicit capacity management.
// Used for terrain segments (large, reserved up-front), particles, collectibles.
// ---------------------------------------------------------------------------
template <typename T>
class DynamicArray {
public:
    using value_type = T;
    using iterator = T*;
    using const_iterator = const T*;

    DynamicArray() = default;
    explicit DynamicArray(std::size_t n) { resize(n); }
    DynamicArray(std::initializer_list<T> init) {
        reserve(init.size());
        for (const T& v : init) emplace_back(v);
    }
    DynamicArray(const DynamicArray& other) {
        reserve(other.size_);
        for (std::size_t i = 0; i < other.size_; ++i) emplace_back(other.data_[i]);
    }
    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), cap_(other.cap_) {
        other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
    }
    ~DynamicArray() { clear(); release(); }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this == &other) return *this;
        clear();
        reserve(other.size_);
        for (std::size_t i = 0; i < other.size_; ++i) emplace_back(other.data_[i]);
        return *this;
    }
    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this == &other) return *this;
        clear(); release();
        data_ = other.data_; size_ = other.size_; cap_ = other.cap_;
        other.data_ = nullptr; other.size_ = 0; other.cap_ = 0;
        return *this;
    }

    void reserve(std::size_t newCap) {
        if (newCap <= cap_) return;
        T* newData = alloc_.allocate(newCap);
        std::size_t built = 0;
        try {
            for (; built < size_; ++built)
                alloc_.construct(newData + built, std::move_if_noexcept(data_[built]));
        } catch (...) {
            for (std::size_t j = 0; j < built; ++j) alloc_.destroy(newData + j);
            alloc_.deallocate(newData, newCap);
            throw;
        }
        for (std::size_t i = 0; i < size_; ++i) alloc_.destroy(data_ + i);
        if (data_) alloc_.deallocate(data_, cap_);
        data_ = newData; cap_ = newCap;
    }

    void resize(std::size_t n) {
        if (n > size_) {
            if (n > cap_) reserve(n);
            for (std::size_t i = size_; i < n; ++i) alloc_.construct(data_ + i);
            size_ = n;
        } else if (n < size_) {
            for (std::size_t i = n; i < size_; ++i) alloc_.destroy(data_ + i);
            size_ = n;
        }
    }

    void push_back(const T& value) {
        if (size_ == cap_) grow(size_ + 1);
        alloc_.construct(data_ + size_, value);
        ++size_;
    }
    void push_back(T&& value) {
        if (size_ == cap_) grow(size_ + 1);
        alloc_.construct(data_ + size_, std::move(value));
        ++size_;
    }
    template <typename... Args>
    T& emplace_back(Args&&... args) {
        if (size_ == cap_) grow(size_ + 1);
        alloc_.construct(data_ + size_, std::forward<Args>(args)...);
        ++size_;
        return data_[size_ - 1];
    }
    void pop_back() {
        if (size_ > 0) { --size_; alloc_.destroy(data_ + size_); }
    }

    // O(1) unordered removal: move the last element into the hole.
    void eraseSwap(std::size_t index) {
        if (index >= size_) return;
        if (index != size_ - 1) data_[index] = std::move(data_[size_ - 1]);
        pop_back();
    }
    // Stable ordered removal: shift following elements left.
    void eraseOrdered(std::size_t index) {
        if (index >= size_) return;
        for (std::size_t i = index; i + 1 < size_; ++i) data_[i] = std::move(data_[i + 1]);
        pop_back();
    }
    void clear() {
        for (std::size_t i = 0; i < size_; ++i) alloc_.destroy(data_ + i);
        size_ = 0;
    }

    T& operator[](std::size_t i) { return data_[i]; }
    const T& operator[](std::size_t i) const { return data_[i]; }
    T& at(std::size_t i) {
        if (i >= size_) throw std::out_of_range("DynamicArray::at");
        return data_[i];
    }
    const T& at(std::size_t i) const {
        if (i >= size_) throw std::out_of_range("DynamicArray::at");
        return data_[i];
    }
    T& front() { return data_[0]; }
    const T& front() const { return data_[0]; }
    T& back() { return data_[size_ - 1]; }
    const T& back() const { return data_[size_ - 1]; }
    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }
    std::size_t capacity() const { return cap_; }
    T* data() { return data_; }
    const T* data() const { return data_; }
    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }

private:
    void grow(std::size_t need) {
        std::size_t newCap = cap_ ? cap_ * 2 : 8;
        while (newCap < need) newCap *= 2;
        reserve(newCap);
    }
    void release() {
        if (data_) { alloc_.deallocate(data_, cap_); data_ = nullptr; cap_ = 0; }
    }
    std::allocator<T> alloc_;
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t cap_ = 0;
};

// ---------------------------------------------------------------------------
// LinkedList<T>: doubly-linked list with O(1) push_back/front removal.
// Used for the active HUD toast feed (dynamic objects inserted/expired often).
// ---------------------------------------------------------------------------
template <typename T>
class LinkedList {
public:
    LinkedList() = default;
    ~LinkedList() { clear(); }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    template <typename... Args>
    T& emplace_back(Args&&... args) {
        Node* node = new Node(std::forward<Args>(args)...);
        node->prev = tail_;
        if (tail_) tail_->next = node; else head_ = node;
        tail_ = node;
        ++size_;
        return node->value;
    }
    void push_back(const T& value) { emplace_back(value); }
    void push_front(const T& value) {
        Node* node = new Node(value);
        node->next = head_;
        if (head_) head_->prev = node; else tail_ = node;
        head_ = node;
        ++size_;
    }
    void pop_front() {
        if (!head_) return;
        Node* old = head_;
        head_ = head_->next;
        if (head_) head_->prev = nullptr; else tail_ = nullptr;
        delete old;
        --size_;
    }
    T* front() { return head_ ? &head_->value : nullptr; }
    const T* front() const { return head_ ? &head_->value : nullptr; }

    // Remove every node for which pred(value) is true (stable, O(n)).
    template <typename Pred>
    void removeIf(Pred pred) {
        Node* cur = head_;
        while (cur) {
            Node* next = cur->next;
            if (pred(cur->value)) {
                if (cur->prev) cur->prev->next = next; else head_ = next;
                if (next) next->prev = cur->prev; else tail_ = cur->prev;
                delete cur;
                --size_;
            }
            cur = next;
        }
    }
    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* cur = head_; cur; cur = cur->next) fn(cur->value);
    }
    template <typename Fn>
    void forEach(Fn fn) {
        for (Node* cur = head_; cur; cur = cur->next) fn(cur->value);
    }
    void clear() {
        Node* cur = head_;
        while (cur) { Node* next = cur->next; delete cur; cur = next; }
        head_ = tail_ = nullptr;
        size_ = 0;
    }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

private:
    struct Node {
        T value;
        Node* next = nullptr;
        Node* prev = nullptr;
        Node(const T& v) : value(v) {}
        Node(T&& v) : value(std::move(v)) {}
        template <typename... Args>
        explicit Node(Args&&... args) : value(std::forward<Args>(args)...) {}
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// Stack<T>: LIFO backed by DynamicArray.
// Used for (1) undoable menu navigation and (2) the player's stunt history.
// ---------------------------------------------------------------------------
template <typename T>
class Stack {
public:
    void push(const T& value) { data_.push_back(value); }
    void push(T&& value) { data_.push_back(std::move(value)); }
    template <typename... Args>
    T& emplace(Args&&... args) { return data_.emplace_back(std::forward<Args>(args)...); }
    bool pop() { if (data_.empty()) return false; data_.pop_back(); return true; }
    T& top() { return data_.back(); }
    const T& top() const { return data_.back(); }
    bool empty() const { return data_.empty(); }
    std::size_t size() const { return data_.size(); }
    void clear() { data_.clear(); }
    const DynamicArray<T>& data() const { return data_; }

private:
    DynamicArray<T> data_;
};

// ---------------------------------------------------------------------------
// Queue<T>: circular FIFO buffer that grows by doubling.
// Used as the gameplay event queue: Box2D callbacks / pickup tests enqueue,
// the game loop dequeues and processes them in arrival order.
// ---------------------------------------------------------------------------
template <typename T>
class Queue {
public:
    Queue() = default;
    bool empty() const { return count_ == 0; }
    std::size_t size() const { return count_; }
    void clear() { head_ = 0; count_ = 0; }

    void enqueue(const T& value) {
        ensureCapacity();
        buf_[(head_ + count_) % buf_.size()] = value;
        ++count_;
    }
    void enqueue(T&& value) {
        ensureCapacity();
        buf_[(head_ + count_) % buf_.size()] = std::move(value);
        ++count_;
    }
    T& front() { return buf_[head_]; }
    const T& front() const { return buf_[head_]; }
    T dequeue() {
        T value = std::move(buf_[head_]);
        head_ = (head_ + 1) % buf_.size();
        --count_;
        return value;
    }
    void pop() {
        if (count_ == 0) return;
        head_ = (head_ + 1) % buf_.size();
        --count_;
    }

private:
    void ensureCapacity() {
        if (!buf_.empty() && count_ < buf_.size()) return;
        std::size_t newCap = buf_.empty() ? 8 : buf_.size() * 2;
        DynamicArray<T> next(newCap);
        for (std::size_t i = 0; i < count_; ++i)
            next[i] = std::move(buf_[(head_ + i) % buf_.size()]);
        buf_ = std::move(next);
        head_ = 0;
    }
    DynamicArray<T> buf_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};

// ---------------------------------------------------------------------------
// PriorityQueue<T, Compare>: binary heap. Compare(a, b) == true means a has
// LOWER priority than b, so the "highest priority" element is at top().
// Used by EventScheduler to always pop the earliest-due timed event.
// ---------------------------------------------------------------------------
template <typename T, typename Compare = std::less<T>>
class PriorityQueue {
public:
    explicit PriorityQueue(Compare comp = Compare()) : comp_(comp) {}
    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }
    void clear() { heap_.clear(); }
    const T& top() const { return heap_.front(); }

    void push(const T& value) { heap_.push_back(value); siftUp(heap_.size() - 1); }
    void push(T&& value) { heap_.push_back(std::move(value)); siftUp(heap_.size() - 1); }
    T pop() {
        T result = std::move(heap_[0]);
        if (heap_.size() == 1) {
            heap_.pop_back();
        } else {
            heap_[0] = std::move(heap_.back());
            heap_.pop_back();
            siftDown(0);
        }
        return result;
    }

private:
    void swapAt(std::size_t a, std::size_t b) { std::swap(heap_[a], heap_[b]); }
    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (!comp_(heap_[parent], heap_[i])) break;
            swapAt(parent, i);
            i = parent;
        }
    }
    void siftDown(std::size_t i) {
        const std::size_t n = heap_.size();
        while (true) {
            std::size_t left = i * 2 + 1, right = left + 1, best = i;
            if (left < n && comp_(heap_[best], heap_[left])) best = left;
            if (right < n && comp_(heap_[best], heap_[right])) best = right;
            if (best == i) break;
            swapAt(i, best);
            i = best;
        }
    }
    DynamicArray<T> heap_;
    Compare comp_;
};

// ---------------------------------------------------------------------------
// HashMap<K, V>: separate-chaining hash table that keeps load factor <= 0.75.
// Stores vehicle configuration records, player stat records, unlock flags,
// upgrade levels and unlocked achievements. Keys are never copied during rehash.
// ---------------------------------------------------------------------------
template <typename K, typename V>
class HashMap {
public:
    explicit HashMap(std::size_t initialBuckets = 16)
        : buckets_(nextPow2(std::max<std::size_t>(4, initialBuckets))) {
        for (std::size_t i = 0; i < buckets_.size(); ++i) buckets_[i] = nullptr;
    }
    ~HashMap() { clear(); }
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    V& operator[](const K& key) {
        if ((size_ + 1) * 4 > buckets_.size() * 3) rehash(buckets_.size() * 2);
        std::size_t b = bucketFor(key);
        for (Node* n = buckets_[b]; n; n = n->next)
            if (n->key == key) return n->value;
        Node* node = new Node(key, V{});
        node->next = buckets_[b];
        buckets_[b] = node;
        ++size_;
        return node->value;
    }
    V* find(const K& key) {
        for (Node* n = buckets_[bucketFor(key)]; n; n = n->next)
            if (n->key == key) return &n->value;
        return nullptr;
    }
    const V* find(const K& key) const {
        for (const Node* n = buckets_[bucketFor(key)]; n; n = n->next)
            if (n->key == key) return &n->value;
        return nullptr;
    }
    bool contains(const K& key) const { return find(key) != nullptr; }
    V getOr(const K& key, const V& fallback) const {
        const V* v = find(key);
        return v ? *v : fallback;
    }
    bool erase(const K& key) {
        std::size_t b = bucketFor(key);
        Node* cur = buckets_[b];
        Node* prev = nullptr;
        while (cur) {
            if (cur->key == key) {
                if (prev) prev->next = cur->next; else buckets_[b] = cur->next;
                delete cur;
                --size_;
                return true;
            }
            prev = cur; cur = cur->next;
        }
        return false;
    }
    void clear() {
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* cur = buckets_[i];
            while (cur) { Node* next = cur->next; delete cur; cur = next; }
            buckets_[i] = nullptr;
        }
        size_ = 0;
    }
    template <typename Fn>
    void forEach(Fn fn) const {
        for (std::size_t i = 0; i < buckets_.size(); ++i)
            for (const Node* n = buckets_[i]; n; n = n->next) fn(n->key, n->value);
    }
    template <typename Fn>
    void forEach(Fn fn) {
        for (std::size_t i = 0; i < buckets_.size(); ++i)
            for (Node* n = buckets_[i]; n; n = n->next) fn(n->key, n->value);
    }
    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }
    std::size_t bucketCount() const { return buckets_.size(); }

private:
    struct Node {
        K key;
        V value;
        Node* next = nullptr;
        Node(const K& k, const V& v) : key(k), value(v) {}
    };
    static std::size_t nextPow2(std::size_t v) {
        std::size_t p = 1;
        while (p < v) p <<= 1;
        return p;
    }
    std::size_t bucketFor(const K& key) const {
        return std::hash<K>{}(key) & (buckets_.size() - 1);
    }
    void rehash(std::size_t newBuckets) {
        DynamicArray<Node*> next(newBuckets);
        for (std::size_t i = 0; i < newBuckets; ++i) next[i] = nullptr;
        for (std::size_t i = 0; i < buckets_.size(); ++i) {
            Node* cur = buckets_[i];
            while (cur) {
                Node* following = cur->next;
                std::size_t b = std::hash<K>{}(cur->key) & (newBuckets - 1);
                cur->next = next[b];
                next[b] = cur;
                cur = following;
            }
        }
        buckets_ = std::move(next);
    }
    DynamicArray<Node*> buckets_;
    std::size_t size_ = 0;
};

// ---------------------------------------------------------------------------
// SpatialHashGrid: uniform-grid broad phase. Collectibles are inserted into
// cells once; each frame only cells overlapping the vehicle AABB are queried,
// avoiding an O(items) scan. Backed by our HashMap<cellKey, ids>.
// ---------------------------------------------------------------------------
class SpatialHashGrid {
public:
    explicit SpatialHashGrid(float cellSize = 8.0f) : cell_(std::max(0.5f, cellSize)) {}
    void clear() { cells_.clear(); }
    void insert(int id, float x, float y) {
        cells_[makeKey(cellCoord(x), cellCoord(y))].push_back(id);
    }
    template <typename Fn>
    void query(float minX, float minY, float maxX, float maxY, Fn fn) const {
        int x0 = cellCoord(minX), x1 = cellCoord(maxX);
        int y0 = cellCoord(minY), y1 = cellCoord(maxY);
        for (int cx = x0; cx <= x1; ++cx) {
            for (int cy = y0; cy <= y1; ++cy) {
                const DynamicArray<int>* bucket = cells_.find(makeKey(cx, cy));
                if (!bucket) continue;
                for (int id : *bucket) fn(id);
            }
        }
    }
    std::size_t cellCount() const { return cells_.size(); }

private:
    int cellCoord(float v) const { return static_cast<int>(std::floor(v / cell_)); }
    static long long makeKey(int cx, int cy) {
        return (static_cast<long long>(cx) << 32) ^ static_cast<unsigned int>(cy);
    }
    float cell_;
    HashMap<long long, DynamicArray<int>> cells_;
};

// ---------------------------------------------------------------------------
// Graph: directed adjacency-list environment progression graph.
// Nodes are environments; edges are progression routes. Breadth-first search
// finds reachable environments, shortest unlock routes and path explanations.
// ---------------------------------------------------------------------------
class Graph {
public:
    explicit Graph(std::size_t nodes = 0) : adj_(nodes) {}
    void addNode() { adj_.emplace_back(); }
    void addEdge(int from, int to) {
        if (from < 0 || to < 0 || from >= nodeCount() || to >= nodeCount()) return;
        if (!hasEdge(from, to)) adj_[from].push_back(to);
    }
    bool hasEdge(int from, int to) const {
        if (from < 0 || from >= nodeCount()) return false;
        for (int v : adj_[from]) if (v == to) return true;
        return false;
    }
    const DynamicArray<int>& neighbors(int u) const { return adj_[u]; }
    int nodeCount() const { return static_cast<int>(adj_.size()); }

    // Breadth-first traversal from start; returns nodes in discovery order.
    DynamicArray<int> bfs(int start) const {
        DynamicArray<int> order;
        if (start < 0 || start >= nodeCount()) return order;
        DynamicArray<int> visited(static_cast<std::size_t>(nodeCount()));
        Queue<int> q;
        visited[start] = 1; q.enqueue(start);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            order.push_back(u);
            for (int v : adj_[u]) {
                if (!visited[v]) { visited[v] = 1; q.enqueue(v); }
            }
        }
        return order;
    }

    // BFS shortest path (unweighted edges) from start to goal.
    DynamicArray<int> shortestPath(int start, int goal) const {
        DynamicArray<int> path;
        if (start < 0 || goal < 0 || start >= nodeCount() || goal >= nodeCount()) return path;
        DynamicArray<int> parent(static_cast<std::size_t>(nodeCount()));
        for (int i = 0; i < nodeCount(); ++i) parent[i] = -1;
        DynamicArray<int> seen(static_cast<std::size_t>(nodeCount()));
        Queue<int> q;
        seen[start] = 1; q.enqueue(start);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            if (u == goal) break;
            for (int v : adj_[u]) {
                if (!seen[v]) { seen[v] = 1; parent[v] = u; q.enqueue(v); }
            }
        }
        if (!seen[goal]) return path;
        for (int at = goal; at != -1; at = parent[at]) path.push_back(at);
        std::reverse(path.begin(), path.end());
        return path;
    }

private:
    DynamicArray<DynamicArray<int>> adj_;
};

// ---------------------------------------------------------------------------
// Searching algorithms
// ---------------------------------------------------------------------------
// Linear search: returns the first index satisfying pred, or -1. Used by the
// expedition map to locate the selected course inside its route list.
template <typename Container, typename Predicate>
int linearFind(const Container& c, Predicate pred) {
    for (int i = 0; i < static_cast<int>(c.size()); ++i)
        if (pred(c[i])) return i;
    return -1;
}
// Binary search: first index i where pred(c[i]) is true (pred is monotonic
// false..false,true..true). Used by Terrain::segmentAt(x) for O(log n) lookups.
template <typename Container, typename Predicate>
int lowerBoundIndex(const Container& c, Predicate pred) {
    int lo = 0, hi = static_cast<int>(c.size());
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (pred(c[mid])) hi = mid; else lo = mid + 1;
    }
    return lo;
}

// ---------------------------------------------------------------------------
// Sorting algorithms (custom, not std::sort)
// ---------------------------------------------------------------------------
// Insertion sort: efficient for tiny arrays (used as recursion/cutoff base).
template <typename T, typename Compare>
void insertionSort(DynamicArray<T>& a, Compare comp) {
    for (std::size_t i = 1; i < a.size(); ++i) {
        T key = std::move(a[i]);
        std::size_t j = i;
        while (j > 0 && comp(key, a[j - 1])) {
            a[j] = std::move(a[j - 1]);
            --j;
        }
        a[j] = std::move(key);
    }
}
// Stable bottom-up merge sort: O(n log n) time, O(n) auxiliary space, with an
// insertion-sort cutoff for tiny inputs. Used to rank leaderboard runs by
// distance (newest run first on ties).
template <typename T, typename Compare>
void mergeSort(DynamicArray<T>& a, Compare comp) {
    const std::size_t n = a.size();
    if (n < 2) return;
    if (n <= 16) { insertionSort(a, comp); return; }
    DynamicArray<T> tmp;
    tmp.resize(n);
    for (std::size_t width = 1; width < n; width *= 2) {
        for (std::size_t lo = 0; lo < n; lo += width * 2) {
            std::size_t mid = std::min(lo + width, n);
            std::size_t hi = std::min(lo + width * 2, n);
            std::size_t i = lo, j = mid, k = lo;
            while (i < mid && j < hi) {
                // '<= 0' keeps equal elements in their original order (stable).
                if (!comp(a[j], a[i])) tmp[k++] = std::move(a[i++]);
                else tmp[k++] = std::move(a[j++]);
            }
            while (i < mid) tmp[k++] = std::move(a[i++]);
            while (j < hi) tmp[k++] = std::move(a[j++]);
            for (std::size_t p = lo; p < hi; ++p) a[p] = std::move(tmp[p]);
        }
    }
}
template <typename T, typename Compare>
bool isSorted(const DynamicArray<T>& a, Compare comp) {
    for (std::size_t i = 1; i < a.size(); ++i)
        if (comp(a[i], a[i - 1])) return false;
    return true;
}

} // namespace dsa
