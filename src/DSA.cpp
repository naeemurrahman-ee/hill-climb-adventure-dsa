// Unit tests for the hand-written data structures and algorithms in DSA.h.
// Run with: HillClimbAdventure.exe --selftest
#include "SelfTest.h"

#include "Common.h"
#include "DSA.h"

#include <cmath>
#include <cstdint>
#include <sstream>
#include <string>

namespace hca {
namespace {

struct Suite {
    int checks = 0;
    int failures = 0;
    std::string log;

    void check(bool ok, const std::string& name) {
        ++checks;
        if (!ok) {
            ++failures;
            log += "FAIL: " + name + "\n";
        }
    }
};

// ---------------------------------------------------------------------------
// DynamicArray
// ---------------------------------------------------------------------------
void testDynamicArray(Suite& t) {
    dsa::DynamicArray<int> a;
    t.check(a.empty() && a.size() == 0 && a.capacity() == 0, "DynamicArray starts empty");
    for (int i = 0; i < 100; ++i) a.push_back(i * 3);
    t.check(a.size() == 100, "DynamicArray push_back grows size");
    t.check(a.capacity() >= 100, "DynamicArray capacity covers size");
    bool ok = true;
    for (int i = 0; i < 100; ++i) ok = ok && a[static_cast<std::size_t>(i)] == i * 3;
    t.check(ok, "DynamicArray preserves order after growth");

    // eraseSwap: last element moves into the hole in O(1).
    a.eraseSwap(2);
    t.check(a.size() == 99 && a[2] == 297 && a[98] == 294, "DynamicArray eraseSwap semantics");
    // eraseOrdered: following elements shift left, order kept.
    dsa::DynamicArray<int> ord{10, 20, 30, 40, 50};
    ord.eraseOrdered(1);
    t.check(ord.size() == 4 && ord[0] == 10 && ord[1] == 30 && ord[2] == 40 && ord[3] == 50,
            "DynamicArray eraseOrdered semantics");
    ord.pop_back();
    t.check(ord.size() == 3 && ord.back() == 40, "DynamicArray pop_back");
    ord.emplace_back(7);
    ord.push_back(8);
    t.check(ord.size() == 5 && ord[3] == 7 && ord[4] == 8, "DynamicArray emplace_back/push_back");

    // Copy is deep; moving transfers ownership.
    dsa::DynamicArray<int> copy(ord);
    copy[0] = 999;
    t.check(ord[0] == 10, "DynamicArray copy constructor is deep");
    dsa::DynamicArray<int> assigned;
    assigned = ord;
    assigned[1] = 888;
    t.check(ord[1] == 30 && assigned[1] == 888 && assigned.size() == ord.size(), "DynamicArray copy assignment");
    dsa::DynamicArray<int> moved(std::move(assigned));
    t.check(moved.size() == 5 && moved[1] == 888 && assigned.empty(), "DynamicArray move constructor");
    moved.clear();
    t.check(moved.empty() && moved.size() == 0, "DynamicArray clear");

    // Strings exercise non-trivial construct/destroy paths.
    dsa::DynamicArray<std::string> strs;
    for (int i = 0; i < 40; ++i) strs.emplace_back("item_" + std::to_string(i));
    t.check(strs.size() == 40 && strs[39] == "item_39", "DynamicArray<std::string> emplace");
    strs.eraseOrdered(0);
    t.check(strs.size() == 39 && strs[0] == "item_1", "DynamicArray<std::string> eraseOrdered");
    dsa::DynamicArray<std::string> strs2 = strs;
    t.check(strs2.size() == 39 && strs2[10] == strs[10], "DynamicArray<std::string> copy");

    // at() bounds checking.
    bool threw = false;
    try { (void)ord.at(99); } catch (const std::out_of_range&) { threw = true; }
    t.check(threw, "DynamicArray at() throws out_of_range");
}

// ---------------------------------------------------------------------------
// LinkedList
// ---------------------------------------------------------------------------
void testLinkedList(Suite& t) {
    dsa::LinkedList<int> list;
    t.check(list.empty() && list.size() == 0 && list.front() == nullptr, "LinkedList starts empty");
    for (int i = 1; i <= 5; ++i) list.push_back(i);
    list.push_front(0);
    t.check(list.size() == 6 && *list.front() == 0, "LinkedList push_back/push_front");
    int sum = 0;
    int prev = -1;
    bool ordered = true;
    list.forEach([&](const int& v) { sum += v; ordered = ordered && v == prev + 1; prev = v; });
    t.check(sum == 15 && ordered, "LinkedList forEach visits in order");
    list.removeIf([](const int& v) { return v % 2 == 0; });
    t.check(list.size() == 3, "LinkedList removeIf size");
    sum = 0;
    list.forEach([&](const int& v) { sum += v; });
    t.check(sum == 9, "LinkedList removeIf removes evens (1+3+5)");
    list.pop_front();
    t.check(list.size() == 2 && *list.front() == 3, "LinkedList pop_front");
    list.removeIf([](const int& v) { return v == 3; });
    t.check(list.size() == 1 && *list.front() == 5, "LinkedList removeIf head");
    list.removeIf([](const int& v) { return v == 5; });
    t.check(list.empty() && list.front() == nullptr, "LinkedList removeIf tail");
    // Non-copyable value type support through emplace_back.
    struct MoveOnly {
        int v;
        explicit MoveOnly(int x) : v(x) {}
        MoveOnly(const MoveOnly&) = delete;
        MoveOnly& operator=(const MoveOnly&) = delete;
    };
    dsa::LinkedList<MoveOnly> mo;
    mo.emplace_back(42);
    t.check(mo.size() == 1 && mo.front()->v == 42, "LinkedList emplace_back move-only type");
    mo.clear();
    t.check(mo.empty(), "LinkedList clear");
}

// ---------------------------------------------------------------------------
// Stack
// ---------------------------------------------------------------------------
void testStack(Suite& t) {
    dsa::Stack<int> s;
    t.check(s.empty() && s.size() == 0 && !s.pop(), "Stack starts empty");
    for (int i = 1; i <= 4; ++i) s.push(i);
    t.check(s.size() == 4 && s.top() == 4, "Stack push/top");
    t.check(s.pop() && s.top() == 3, "Stack pop LIFO (1)");
    s.push(9);
    t.check(s.top() == 9 && s.data()[0] == 1 && s.data()[1] == 2, "Stack push after pop");
    t.check(s.pop() && s.pop() && s.top() == 2, "Stack pop LIFO (2)");
    s.clear();
    t.check(s.empty(), "Stack clear");
    // Menu navigation scenario: push MainMenu, open garage, open upgrades.
    dsa::Stack<int> nav;
    nav.push(0);
    nav.push(1);
    nav.push(2);
    t.check(nav.top() == 2 && nav.size() == 3, "Stack navigation push");
    nav.pop();
    t.check(nav.top() == 1, "Stack navigation back");
}

// ---------------------------------------------------------------------------
// Queue
// ---------------------------------------------------------------------------
void testQueue(Suite& t) {
    dsa::Queue<int> q;
    t.check(q.empty() && q.size() == 0, "Queue starts empty");
    for (int i = 0; i < 10; ++i) q.enqueue(i);
    t.check(q.size() == 10 && q.front() == 0, "Queue enqueue");
    // Drain partially to move the head away from index 0.
    for (int i = 0; i < 6; ++i) {
        t.check(q.dequeue() == i, "Queue FIFO dequeue " + std::to_string(i));
    }
    // Enqueue more so the circular buffer wraps around its storage.
    for (int i = 10; i < 20; ++i) q.enqueue(i);
    t.check(q.size() == 14 && q.front() == 6, "Queue wraparound state");
    bool ok = true;
    for (int i = 6; i < 20; ++i) ok = ok && q.dequeue() == i;
    t.check(ok && q.empty(), "Queue FIFO order after wraparound");
    // Growth: push far beyond initial capacity.
    for (int i = 0; i < 200; ++i) q.enqueue(i * 2);
    t.check(q.size() == 200 && q.front() == 0, "Queue grows");
    q.pop();
    q.pop();
    t.check(q.size() == 198 && q.front() == 4, "Queue pop/dequeue consistency");
    q.clear();
    t.check(q.empty(), "Queue clear");
}

// ---------------------------------------------------------------------------
// PriorityQueue (binary heap)
// ---------------------------------------------------------------------------
struct TimedEvent {
    float due = 0.0f;
    int kind = 0;
};
struct LaterDueIsLower {
    // Returns true when a has lower priority than b: the later due time sinks.
    bool operator()(const TimedEvent& a, const TimedEvent& b) const {
        if (a.due != b.due) return a.due > b.due;
        return a.kind > b.kind;
    }
};

void testPriorityQueue(Suite& t) {
    dsa::PriorityQueue<TimedEvent, LaterDueIsLower> pq;
    t.check(pq.empty() && pq.size() == 0, "PriorityQueue starts empty");
    // Simulated scheduler: game-over timer far in the future, low-fuel tick soon,
    // more events arriving out of order.
    const TimedEvent input[] = {{9.0f, 1}, {1.65f, 0}, {3.0f, 2}, {0.5f, 1}, {1.65f, 0}, {0.2f, 2},
                                {12.0f, 0}, {6.5f, 1}, {0.5f, 2}, {2.0f, 0}};
    for (const TimedEvent& e : input) pq.push(e);
    t.check(pq.size() == 10, "PriorityQueue push size");
    t.check(pq.top().due == 0.2f, "PriorityQueue top is earliest due");
    float lastDue = -1.0f;
    bool sorted = true;
    int count = 0;
    while (!pq.empty()) {
        const TimedEvent e = pq.pop();
        if (e.due < lastDue) sorted = false;
        lastDue = e.due;
        ++count;
    }
    t.check(sorted && count == 10 && pq.empty(), "PriorityQueue pops in due-time order");
    // Tie-break and int min-heap via std::greater semantics.
    dsa::PriorityQueue<int, std::greater<int>> minHeap;
    const int vals[] = {7, 2, 9, 2, 5, 1, 8, 3};
    for (int v : vals) minHeap.push(v);
    int expect[] = {1, 2, 2, 3, 5, 7, 8, 9};
    bool ok = true;
    for (int e : expect) ok = ok && minHeap.pop() == e;
    t.check(ok && minHeap.empty(), "PriorityQueue min-heap with std::greater");
    // Randomised stress.
    dsa::PriorityQueue<int, std::greater<int>> heap2;
    dsa::DynamicArray<int> ref;
    Rng rng(0xC0FFEEu);
    for (int i = 0; i < 300; ++i) {
        int v = rng.rangeInt(-5000, 5000);
        heap2.push(v);
        ref.push_back(v);
    }
    dsa::mergeSort(ref, [](int a, int b) { return a < b; });
    ok = true;
    for (int i = 0; i < 300; ++i) ok = ok && heap2.pop() == ref[static_cast<std::size_t>(i)];
    t.check(ok && heap2.empty(), "PriorityQueue stress test against mergeSort");
}

// ---------------------------------------------------------------------------
// HashMap
// ---------------------------------------------------------------------------
void testHashMap(Suite& t) {
    dsa::HashMap<int, int> map;
    t.check(map.empty() && map.find(1) == nullptr, "HashMap starts empty");
    for (int i = 0; i < 200; ++i) map[static_cast<int>(hashU32(static_cast<uint32_t>(i)) % 100000u)] = i * 7;
    t.check(map.size() == 200, "HashMap 200 distinct keys");
    t.check(static_cast<float>(map.size()) <= 0.75f * static_cast<float>(map.bucketCount()),
            "HashMap load factor <= 0.75 after growth");
    bool ok = true;
    for (int i = 0; i < 200; ++i) {
        const int key = static_cast<int>(hashU32(static_cast<uint32_t>(i)) % 100000u);
        const int* v = map.find(key);
        ok = ok && v && *v == i * 7;
    }
    t.check(ok, "HashMap find after rehash");
    // Overwrite existing.
    const int k0 = static_cast<int>(hashU32(0u) % 100000u);
    map[k0] = 12345;
    t.check(map.size() == 200 && map.getOr(k0, -1) == 12345, "HashMap operator[] overwrite");
    t.check(map.getOr(-999, 77) == 77 && !map.contains(-999), "HashMap getOr fallback");
    // Erase even indices of insertion; verify the rest.
    int erased = 0;
    for (int i = 0; i < 200; i += 2) {
        const int key = static_cast<int>(hashU32(static_cast<uint32_t>(i)) % 100000u);
        if (map.erase(key)) ++erased;
    }
    t.check(erased == 100 && map.size() == 100, "HashMap erase half");
    ok = true;
    for (int i = 0; i < 200; ++i) {
        const int key = static_cast<int>(hashU32(static_cast<uint32_t>(i)) % 100000u);
        const bool should = (i % 2 == 1);
        ok = ok && (map.contains(key) == should);
    }
    t.check(ok, "HashMap lookups after erase");
    t.check(!map.erase(k0) && map.erase(k0) == false, "HashMap erase missing key returns false");
    int visited = 0, sum = 0;
    map.forEach([&](const int&, const int& v) { ++visited; sum += v; });
    int expectSum = 0;
    for (int i = 1; i < 200; i += 2) expectSum += i * 7;
    t.check(visited == 100 && sum == expectSum, "HashMap forEach visits all entries");
    map.clear();
    t.check(map.empty() && map.find(k0) == nullptr, "HashMap clear");

    // String keys (stats / achievements).
    dsa::HashMap<std::string, int> stats;
    stats["totalRuns"] = 3;
    stats["best_0"] = 421;
    stats["ach_first_steps"] = 1;
    t.check(stats.size() == 3 && stats.getOr("best_0", 0) == 421 && stats.contains("totalRuns"),
            "HashMap<std::string,int> lookup");
    stats.erase("best_0");
    t.check(!stats.contains("best_0") && stats.size() == 2, "HashMap<std::string,int> erase");
}

// ---------------------------------------------------------------------------
// SpatialHashGrid
// ---------------------------------------------------------------------------
void testSpatialHashGrid(Suite& t) {
    dsa::SpatialHashGrid grid(6.0f);
    Rng rng(0x5A7A1u);
    dsa::DynamicArray<Vec2> pts;
    for (int i = 0; i < 240; ++i) {
        const Vec2 p{rng.range(-60.0f, 160.0f), rng.range(-20.0f, 40.0f)};
        pts.push_back(p);
        grid.insert(i, p.x, p.y);
    }
    t.check(grid.cellCount() > 0, "SpatialHashGrid populated");
    struct Box { float x0, y0, x1, y1; };
    const Box boxes[] = {{-20.0f, -10.0f, 10.0f, 10.0f}, {0.0f, 0.0f, 30.0f, 20.0f}, {60.0f, 5.0f, 90.0f, 15.0f},
                         {100.0f, -5.0f, 140.0f, 35.0f}, {-100.0f, -100.0f, -80.0f, -80.0f}};
    bool ok = true;
    for (const Box& b : boxes) {
        dsa::DynamicArray<int> brute;
        for (int i = 0; i < static_cast<int>(pts.size()); ++i)
            if (pts[static_cast<std::size_t>(i)].x >= b.x0 && pts[static_cast<std::size_t>(i)].x <= b.x1 &&
                pts[static_cast<std::size_t>(i)].y >= b.y0 && pts[static_cast<std::size_t>(i)].y <= b.y1)
                brute.push_back(i);
        dsa::DynamicArray<int> got;
        grid.query(b.x0, b.y0, b.x1, b.y1, [&](int id) {
            // The grid is a broad phase: candidates live in cells that overlap
            // the query box, so narrow them down with the exact test.
            const Vec2 p = pts[static_cast<std::size_t>(id)];
            if (p.x >= b.x0 && p.x <= b.x1 && p.y >= b.y0 && p.y <= b.y1) got.push_back(id);
        });
        // Order differs (hash buckets); compare as sets after sorting both.
        dsa::mergeSort(brute, [](int a, int b2) { return a < b2; });
        dsa::mergeSort(got, [](int a, int b2) { return a < b2; });
        // No duplicates and identical membership.
        for (std::size_t i = 1; i < got.size(); ++i)
            if (got[i] == got[i - 1]) got.eraseOrdered(i--);
        bool same = brute.size() == got.size();
        for (std::size_t i = 0; same && i < got.size(); ++i) same = got[i] == brute[i];
        ok = ok && same;
    }
    t.check(ok, "SpatialHashGrid queries match brute-force scan");
    // Pickup-scale query: a small box around a vehicle.
    grid.clear();
    grid.insert(7, 5.5f, 3.2f);
    grid.insert(8, 5.9f, 3.4f);
    grid.insert(9, 12.0f, 3.2f);
    dsa::DynamicArray<int> hits;
    grid.query(4.0f, 2.0f, 6.5f, 4.5f, [&](int id) { hits.push_back(id); });
    t.check(hits.size() == 2, "SpatialHashGrid small pickup query");
    // Negative coordinates across cell boundaries.
    grid.clear();
    grid.insert(1, -0.1f, -0.1f);
    grid.insert(2, 0.1f, 0.1f);
    int found = 0;
    grid.query(-1.0f, -1.0f, 1.0f, 1.0f, [&](int) { ++found; });
    t.check(found == 2, "SpatialHashGrid negative/boundary cells");
}

// ---------------------------------------------------------------------------
// Graph (environment progression)
// ---------------------------------------------------------------------------
void testGraph(Suite& t) {
    dsa::Graph g(6);
    g.addEdge(0, 1); // Countryside -> Desert
    g.addEdge(0, 2); // Countryside -> Forest
    g.addEdge(1, 3); // Desert -> Snow
    g.addEdge(2, 3); // Forest -> Snow
    g.addEdge(3, 4); // Snow -> Volcano
    g.addEdge(4, 5); // Volcano -> Moon
    t.check(g.nodeCount() == 6 && g.hasEdge(0, 1) && !g.hasEdge(1, 0), "Graph directed edges");
    g.addEdge(0, 1); // duplicate edge must be ignored
    t.check(g.neighbors(0).size() == 2, "Graph addEdge deduplicates");
    g.addEdge(-1, 2);
    g.addEdge(0, 99); // invalid indices ignored
    t.check(g.neighbors(0).size() == 2, "Graph ignores invalid edges");

    const dsa::DynamicArray<int> order = g.bfs(0);
    const int expectOrder[] = {0, 1, 2, 3, 4, 5};
    bool ok = order.size() == 6;
    for (int i = 0; ok && i < 6; ++i) ok = order[static_cast<std::size_t>(i)] == expectOrder[i];
    t.check(ok, "Graph BFS visits each node once in breadth-first order");
    t.check(g.bfs(0).size() == 6 && g.bfs(99).empty(), "Graph BFS bounds handling");

    const dsa::DynamicArray<int> path = g.shortestPath(0, 5);
    const int expectPath[] = {0, 1, 3, 4, 5};
    ok = path.size() == 5;
    for (int i = 0; ok && i < 5; ++i) ok = path[static_cast<std::size_t>(i)] == expectPath[i];
    t.check(ok, "Graph BFS shortestPath 0 -> 5");
    for (std::size_t i = 0; i + 1 < path.size(); ++i)
        ok = ok && g.hasEdge(path[i], path[i + 1]);
    t.check(ok, "Graph shortestPath only uses existing edges");
    t.check(g.shortestPath(5, 0).empty(), "Graph shortestPath unreachable returns empty");
    const dsa::DynamicArray<int> same = g.shortestPath(3, 3);
    t.check(same.size() == 1 && same[0] == 3, "Graph shortestPath start==goal");

    dsa::Graph disconnected(4);
    disconnected.addEdge(0, 1);
    disconnected.addEdge(2, 3);
    t.check(disconnected.bfs(0).size() == 2 && disconnected.shortestPath(0, 3).empty(),
            "Graph disconnected component");
    dsa::Graph grown;
    grown.addNode();
    grown.addNode();
    grown.addEdge(0, 1);
    t.check(grown.nodeCount() == 2 && grown.hasEdge(0, 1), "Graph addNode");
}

// ---------------------------------------------------------------------------
// Searching
// ---------------------------------------------------------------------------
void testSearching(Suite& t) {
    const dsa::DynamicArray<int> vals{1, 3, 5, 7, 9, 11};
    t.check(dsa::linearFind(vals, [](int v) { return v > 6; }) == 3, "linearFind first match");
    t.check(dsa::linearFind(vals, [](int v) { return v > 100; }) == -1, "linearFind not found");
    t.check(dsa::linearFind(vals, [](int v) { return v == 1; }) == 0, "linearFind first element");

    // lowerBoundIndex mirrors Terrain::segmentAt(x): first segment with x < endX.
    const dsa::DynamicArray<float> ends{24.0f, 48.0f, 72.0f, 96.0f, 120.0f};
    bool ok = true;
    for (float x = -10.0f; x < 150.0f; x += 1.37f) {
        const int got = dsa::lowerBoundIndex(ends, [x](float end) { return x < end; });
        int brute = static_cast<int>(ends.size());
        for (int i = 0; i < static_cast<int>(ends.size()); ++i) {
            if (x < ends[static_cast<std::size_t>(i)]) { brute = i; break; }
        }
        ok = ok && got == brute;
    }
    t.check(ok, "lowerBoundIndex matches linear scan for terrain chunks");
    int probes = 0;
    const int idx = dsa::lowerBoundIndex(ends, [&](float end) { ++probes; return 50.0f < end; });
    t.check(idx == 2 && probes <= 3, "lowerBoundIndex is logarithmic (3 probes for 5 chunks)");
    t.check(dsa::lowerBoundIndex(ends, [](float end) { return 500.0f < end; }) == 5, "lowerBoundIndex past end");
    t.check(dsa::lowerBoundIndex(ends, [](float end) { return -5.0f < end; }) == 0, "lowerBoundIndex before start");
}

// ---------------------------------------------------------------------------
// Sorting
// ---------------------------------------------------------------------------
struct SortItem {
    int key = 0;
    int seq = 0;
};

void testSorting(Suite& t) {
    auto byKey = [](const SortItem& a, const SortItem& b) { return a.key < b.key; };

    // Insertion sort: basic + stability.
    dsa::DynamicArray<SortItem> a{{3, 0}, {1, 1}, {3, 2}, {2, 3}, {1, 4}, {3, 5}};
    dsa::insertionSort(a, byKey);
    t.check(dsa::isSorted(a, byKey), "insertionSort sorts");
    bool stable = true;
    for (int i = 1; i < static_cast<int>(a.size()); ++i)
        if (a[static_cast<std::size_t>(i)].key == a[static_cast<std::size_t>(i - 1)].key)
            stable = stable && a[static_cast<std::size_t>(i)].seq > a[static_cast<std::size_t>(i - 1)].seq;
    t.check(stable, "insertionSort is stable");

    // Merge sort uses insertion-sort below 17 elements: test both sides of cutoff.
    for (int n : {0, 1, 2, 5, 16, 17, 18, 33, 64, 257}) {
        dsa::DynamicArray<SortItem> arr;
        Rng rng(static_cast<uint32_t>(n) * 2654435761u + 77u);
        for (int i = 0; i < n; ++i) arr.push_back({rng.rangeInt(0, std::max(1, n / 4)), i});
        dsa::mergeSort(arr, byKey);
        bool sorted = dsa::isSorted(arr, byKey);
        // Stability: equal keys keep increasing seq.
        bool stab = true;
        int seqSum = 0;
        for (int i = 0; i < n; ++i) {
            seqSum += arr[static_cast<std::size_t>(i)].seq;
            if (i > 0 && arr[static_cast<std::size_t>(i)].key == arr[static_cast<std::size_t>(i - 1)].key &&
                arr[static_cast<std::size_t>(i)].seq < arr[static_cast<std::size_t>(i - 1)].seq)
                stab = false;
        }
        const int expectSum = n * (n - 1) / 2;
        t.check(sorted && stab && seqSum == expectSum, "mergeSort n=" + std::to_string(n) + " sorted/stable/permutation");
    }

    // Leaderboard-style descending sort.
    dsa::DynamicArray<int> scores{120, 458, 12, 458, 900, 77, 12};
    dsa::mergeSort(scores, [](int x, int y) { return x > y; });
    const int expect[] = {900, 458, 458, 120, 77, 12, 12};
    bool ok = scores.size() == 7;
    for (int i = 0; ok && i < 7; ++i) ok = scores[static_cast<std::size_t>(i)] == expect[i];
    t.check(ok, "mergeSort descending (leaderboard ranking)");
    t.check(dsa::isSorted(scores, [](int x, int y) { return x > y; }), "isSorted descending");
    dsa::DynamicArray<int> empty;
    dsa::mergeSort(empty, [](int x, int y) { return x < y; });
    t.check(empty.empty() && dsa::isSorted(empty, [](int x, int y) { return x < y; }), "mergeSort empty array");

    // Large stress test: 2000 pseudo-random items, verifying order + permutation.
    dsa::DynamicArray<SortItem> big;
    Rng rng(0xBEEF77u);
    long long keySum = 0;
    for (int i = 0; i < 2000; ++i) {
        const int k = rng.rangeInt(-100000, 100000);
        keySum += k;
        big.push_back({k, i});
    }
    dsa::mergeSort(big, byKey);
    long long afterSum = 0;
    bool sortedBig = dsa::isSorted(big, byKey);
    for (const SortItem& it : big) afterSum += it.key;
    t.check(sortedBig && afterSum == keySum && big.size() == 2000, "mergeSort 2000-item stress test");
}

// ---------------------------------------------------------------------------
// Procedural noise + RNG
// ---------------------------------------------------------------------------
void testNoiseAndRng(Suite& t) {
    bool inRange = true;
    float minV = 10.0f, maxV = -10.0f;
    for (int i = 0; i < 4000; ++i) {
        const float x = static_cast<float>(i) * 0.137f - 130.0f;
        const float v = valueNoise1(x, 1337u);
        minV = std::min(minV, v);
        maxV = std::max(maxV, v);
        if (v < -1.0f || v > 1.0f) inRange = false;
    }
    t.check(inRange && maxV > 0.6f && minV < -0.6f, "valueNoise1 in range [-1, 1] with variation");
    t.check(valueNoise1(12.345f, 99u) == valueNoise1(12.345f, 99u), "valueNoise1 deterministic");
    t.check(valueNoise1(12.345f, 99u) != valueNoise1(12.345f, 100u), "valueNoise1 seed-sensitive");
    // Continuity: small x steps cause small value changes.
    bool smooth = true;
    for (int i = 0; i < 200; ++i) {
        const float x = static_cast<float>(i) * 0.73f;
        const float a = valueNoise1(x, 7u), b = valueNoise1(x + 0.01f, 7u);
        if (std::fabs(a - b) > 0.08f) smooth = false;
    }
    t.check(smooth, "valueNoise1 is continuous");
    t.check(std::fabs(valueNoise1(5.0f, 42u) - hashToSigned(5u * 374761393u + 42u)) < 1e-6f,
            "valueNoise1 hits lattice values");
    bool fbmRange = true;
    for (int i = 0; i < 2000; ++i) {
        const float v = fbm1(static_cast<float>(i) * 0.071f, 2025u, 4);
        if (v < -1.0f || v > 1.0f) fbmRange = false;
    }
    t.check(fbmRange && fbm1(1.23f, 5u) == fbm1(1.23f, 5u), "fbm1 in range and deterministic");
    bool hashRange = true;
    for (uint32_t i = 0; i < 1000; ++i) {
        const float h = hash01(i * 7919u + 3u);
        if (h < 0.0f || h >= 1.0f) hashRange = false;
    }
    t.check(hashRange, "hash01 in [0, 1)");
    Rng a(1234u), b(1234u);
    bool same = true;
    for (int i = 0; i < 50; ++i) same = same && a.nextU32() == b.nextU32();
    t.check(same, "Rng deterministic for identical seeds");
    Rng r(999u);
    bool bounds = true;
    for (int i = 0; i < 500; ++i) {
        const int v = r.rangeInt(3, 7);
        if (v < 3 || v > 7) bounds = false;
        const float f = r.range(-2.0f, 2.0f);
        if (f < -2.0f || f > 2.0f) bounds = false;
        const float u = r.unit();
        if (u < 0.0f || u >= 1.0f) bounds = false;
    }
    t.check(bounds, "Rng range/rangeInt/unit bounds");
    // fbm1 should differ from plain valueNoise1 (multi-octave detail).
    t.check(std::fabs(fbm1(3.3f, 11u, 4) - valueNoise1(3.3f, 11u)) > 1e-4f, "fbm1 adds octave detail");
}

} // namespace

bool runSelfTests(std::string* summaryOut) {
    Suite t;
    testDynamicArray(t);
    testLinkedList(t);
    testStack(t);
    testQueue(t);
    testPriorityQueue(t);
    testHashMap(t);
    testSpatialHashGrid(t);
    testGraph(t);
    testSearching(t);
    testSorting(t);
    testNoiseAndRng(t);
    std::ostringstream out;
    out << "DSA self-test: " << (t.checks - t.failures) << " / " << t.checks << " checks passed";
    if (t.failures > 0) {
        out << "\n" << t.log;
    }
    const std::string summary = out.str();
    if (summaryOut) *summaryOut = summary;
    return t.failures == 0;
}

} // namespace hca
