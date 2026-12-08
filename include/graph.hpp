#pragma once
#include "fibonacci_heap.hpp"
using namespace std;
struct Road { int to; Cost time; };
using Graph = vector<vector<Road>>;
inline Graph grid(int side, unsigned seed) {
    require(side >= 2 && side <= 50, "Grid side must be 2..50");
    Graph g(side * side); mt19937 rng(seed);
    auto edge = [&](int a, int b) {
        Cost w = 1 + draw(rng, 4); 
        g[a].push_back({b,w}); 
        g[b].push_back({a,w});
    };
    for (int r=0;r<side;++r) for (int c=0;c<side;++c) {
        int u=r*side+c;
        if (r+1<side) edge(u,u+side);
        if (c+1<side) edge(u,u+1);
    }
    return g;
}
inline vector<Cost> dijkstra(const Graph& g, int source, bool fibonacci) {
    require(source >= 0 && source < static_cast<int>(g.size()), "Invalid source");
    for (const auto& list:g) for (const auto& e:list)
        require(e.to >= 0 && e.to < static_cast<int>(g.size()) && e.time >= 0 && e.time < INF / static_cast<Cost>(g.size()+1), "Invalid road");
    vector<Cost> d(g.size(),INF); d[source]=0;
    if (fibonacci) {
        FibonacciHeap heap;
        vector<FibonacciHeap::Node*> handles(g.size(),nullptr);
        handles[source]=heap.insert(0,source);
        while (!heap.empty()) {
            auto item=heap.extract_min(); int u=item.second;
            for (auto e:g[u]) if (d[u]+e.time<d[e.to]) {
                d[e.to]=d[u]+e.time;
                if (!handles[e.to]) handles[e.to]=heap.insert(d[e.to],e.to);
                else heap.decrease_key(handles[e.to],d[e.to]);
            }
        }
    } else {
        using Item=pair<Cost,int>;
        priority_queue<Item,vector<Item>,greater<Item>> heap;
        heap.push({0,source});
        while(!heap.empty()) {
            auto item=heap.top(); heap.pop(); int u=item.second;
            if(item.first!=d[u]) continue;
            for(auto e:g[u]) if(d[u]+e.time<d[e.to]) {
                d[e.to]=d[u]+e.time; 
                heap.push({d[e.to],e.to});
            }
        }
    }
    return d;
}
// Store one full distance row per distinct relevant source, not per request.
class DistanceCache {
    map<int,vector<Cost>> rows_;
public:
    DistanceCache(const Graph& g, const set<int>& sources, bool fib) {
        for(int source:sources) rows_[source]=dijkstra(g,source,fib);
    }
    Cost operator()(int from,int to) const { return rows_.at(from).at(to); }
    size_t sources() const { return rows_.size(); }
};
