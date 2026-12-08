#pragma once
#include "graph.hpp"
#include "min_cost_flow.hpp"
using namespace std;
struct Rider { int pickup; };
struct Driver { int origin,hub,seats; };
struct Scenario {
    Graph roads;
    vector<Rider> riders;
    vector<Driver> drivers;
    int destination;
    Cost walk_radius=4, 
    max_rider_extra=20, 
    max_driver_extra=30;
};
struct Candidate { int rider,driver; Cost cost,walk,rider_extra,driver_extra; };
inline Scenario generate_scenario(int count,unsigned seed,int side=12) {
    Scenario s; s.roads=grid(side,seed); s.destination=side*side-1;
    mt19937 rng(seed+193);
    for(int i=0;i<count;++i) s.riders.push_back({draw(rng,side*side-1)});
    for(int i=0;i<(count+1)/2;++i) {
        int hub=s.riders[draw(rng,count)].pickup;
        s.drivers.push_back({draw(rng,side*side-1),hub,3});
    }
    return s;
}
inline set<int> relevant_sources(const Scenario& s) {
    set<int> sources{s.destination};
    for(auto r:s.riders) sources.insert(r.pickup);
    for(auto d:s.drivers) { sources.insert(d.origin); sources.insert(d.hub); }
    return sources;
}
struct CandidateSet { vector<Candidate> edges; int components=0; };
inline CandidateSet build_candidates(const Scenario& s,const DistanceCache& distance) {
    // Components are a broad spatial filter. The explicit hub-distance check is mandatory.
    set<int> unique;
    for(auto r:s.riders) unique.insert(r.pickup);
    for(auto d:s.drivers) unique.insert(d.hub);
    vector<int> nodes(unique.begin(),unique.end()); map<int,int> index;
    for(int i=0;i<static_cast<int>(nodes.size());++i) index[nodes[i]]=i;
    DSU dsu(static_cast<int>(nodes.size()));
    for(int i=0;i<static_cast<int>(nodes.size());++i) for(int j=0;j<i;++j)
        if(distance(nodes[i],nodes[j])<=s.walk_radius) dsu.unite(i,j);
    CandidateSet out; set<int> roots;
    for(int i=0;i<static_cast<int>(nodes.size());++i) roots.insert(dsu.find(i));
    out.components=static_cast<int>(roots.size());
    for(int r=0;r<static_cast<int>(s.riders.size());++r) for(int d=0;d<static_cast<int>(s.drivers.size());++d) {
        const auto& rider=s.riders[r]; const auto& driver=s.drivers[d];
        if(dsu.find(index[rider.pickup])!=dsu.find(index[driver.hub])) continue;
        Cost walk=distance(rider.pickup,driver.hub), ride=distance(driver.hub,s.destination);
        Cost to_hub=distance(driver.origin,driver.hub), driver_direct=distance(driver.origin,s.destination);
        Cost rider_direct=distance(rider.pickup,s.destination);
        if(walk>s.walk_radius || ride==INF || to_hub==INF || driver_direct==INF || rider_direct==INF) continue;
        Cost extra=3*walk+ride-rider_direct;
        Cost driver_extra=to_hub+ride-driver_direct;
        if(extra>s.max_rider_extra || driver_extra>s.max_driver_extra) continue;
        // Cost is a weighted disutility proxy, not currency or a fixed vehicle operating cost.
        out.edges.push_back({r,d,3*walk+ride+2*driver_extra,walk,extra,driver_extra});
    }
    return out;
}
struct Assignment { vector<int> edge_indices; Cost cost=0; };
inline Assignment optimal_assignment(int rider_count,const vector<int>& seats,const vector<Candidate>& edges) {
    int driver_count=static_cast<int>(seats.size()),source=rider_count+driver_count,sink=source+1;
    MinCostFlow flow(sink+1);
    for(int r=0;r<rider_count;++r) flow.add_edge(source,r,1,0);
    for(int d=0;d<driver_count;++d) flow.add_edge(rider_count+d,sink,seats[d],0);
    vector<int> positions;
    for(auto e:edges) positions.push_back(flow.add_edge(e.rider,rider_count+e.driver,1,e.cost));
    auto solved=flow.solve(source,sink); Assignment result; result.cost=solved.second;
    for(int i=0;i<static_cast<int>(edges.size());++i)
        if(flow.graph[edges[i].rider][positions[i]].capacity==0) result.edge_indices.push_back(i);
    require(static_cast<int>(result.edge_indices.size())==solved.first,"Flow reconstruction failed");
    return result;
}
inline Assignment greedy_assignment(int rider_count,vector<int> seats,const vector<Candidate>& edges) {
    // FCFS: each rider takes their cheapest currently available driver.
    vector<vector<int>> by_rider(rider_count);
    for(int i=0;i<static_cast<int>(edges.size());++i) by_rider[edges[i].rider].push_back(i);
    Assignment result;
    for(auto list:by_rider) {
        int best=-1;
        for(int i:list) if(seats[edges[i].driver]>0 && (best<0 || edges[i].cost<edges[best].cost)) best=i;
        if(best>=0) { --seats[edges[best].driver]; result.edge_indices.push_back(best); result.cost+=edges[best].cost; }
    }
    return result;
}
inline void validate_assignment(int rider_count,const vector<int>& seats,const vector<Candidate>& edges,const Assignment& a) {
    vector<int> riders(rider_count,0),used(seats.size(),0); Cost cost=0;
    for(int i:a.edge_indices) {
        const auto& e=edges.at(i);
        require(++riders.at(e.rider)==1,"Rider assigned twice");
        require(++used.at(e.driver)<=seats.at(e.driver),"Overloaded driver"); cost+=e.cost;
    }
    require(cost==a.cost,"Assignment cost mismatch");
}
inline pair<double,Cost> metrics(const Assignment& a,const vector<Candidate>& edges) {
    Cost rider_extra=0,driver_extra=0; set<int> used;
    for(int i:a.edge_indices) {
        rider_extra+=edges[i].rider_extra;
        if(used.insert(edges[i].driver).second) driver_extra+=edges[i].driver_extra;
    }
    return {a.edge_indices.empty()?0.0:static_cast<double>(rider_extra)/a.edge_indices.size(),driver_extra};
}
