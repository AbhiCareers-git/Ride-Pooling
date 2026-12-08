#pragma once
#include "matching.hpp"
using namespace std;
inline void run_tests() {
    int checks=0;
    auto check=[&](bool ok,const string& message){ require(ok,message); ++checks; };
    DSU d(4); 
    d.unite(0,1); 
    d.unite(1,2);
    check(d.find(0)==d.find(2) && d.find(0)!=d.find(3),"DSU chain");
    // Random heap operations against an ordered set, including repeated cascading cuts.
    for(unsigned seed=0;seed<20;++seed) {
        mt19937 rng(seed); 
        FibonacciHeap heap;
        vector<FibonacciHeap::Node*> handles;
        set<pair<Cost,int>> reference;
        for(int t=0;t<1000;++t) {
            int op=draw(rng,3);
            if(op==0 || reference.empty()) {
                int id=static_cast<int>(handles.size()); 
                Cost key=draw(rng,10000);
                handles.push_back(heap.insert(key,id)); 
                reference.insert({key,id});
            } else if(op==1) {
                auto it=reference.begin(); 
                advance(it,draw(rng,static_cast<int>(reference.size())));
                auto item=*it; reference.erase(it); 
                item.first-=draw(rng,100);
                heap.decrease_key(handles[item.second],item.first); 
                reference.insert(item);
            } else {
                Cost smallest=reference.begin()->first; 
                auto got=heap.extract_min();
                check(got.first==smallest && reference.erase(got)==1,"Heap differs from ordered reference");
            }
            heap.validate();
        }
        while(!reference.empty()) {
            auto got=heap.extract_min(); 
            check(got.first==reference.begin()->first && reference.erase(got)==1,"Heap drain");
        }
        check(heap.empty(),"Heap not empty");
    }
    // Independent Floyd-Warshall oracle: both Dijkstra implementations must match.
    for(unsigned seed=0;seed<12;++seed) {
        auto g=grid(4,seed); 
        int n=static_cast<int>(g.size());
        vector<vector<Cost>> fw(n,vector<Cost>(n,INF));
        for(int i=0;i<n;++i) { fw[i][i]=0; 
                                for(auto e:g[i]) fw[i][e.to]=e.time; }
        for(int k=0;k<n;++k) for(int i=0;i<n;++i) for(int j=0;j<n;++j)
            if(fw[i][k]!=INF && fw[k][j]!=INF) fw[i][j]=min(fw[i][j],fw[i][k]+fw[k][j]);
        for(int i=0;i<n;++i) {
            check(dijkstra(g,i,true)==fw[i],"Fibonacci Dijkstra versus Floyd");
            check(dijkstra(g,i,false)==fw[i],"Binary Dijkstra versus Floyd");
        }
    }
    Graph disconnected(3); 
    disconnected[0].push_back({1,0});
    check(dijkstra(disconnected,0,true)[2]==INF,"Disconnected path");
    check(dijkstra(disconnected,0,true)[1]==0,"Zero road time");
    bool rejected=false; 
    disconnected[0][0].time=-1;
    try { dijkstra(disconnected,0,true); } catch(const exception&) { rejected=true; }
    check(rejected,"Negative road accepted");
    // Exhaustive enumeration establishes both maximum cardinality and minimum cost.
    for(unsigned seed=0;seed<150;++seed) {
        mt19937 rng(seed); 
        int n=1+draw(rng,6),m=1+draw(rng,4);
        vector<int> seats(m); 
        for(int& x:seats) x=draw(rng,3);
        vector<Candidate> edges;
        for(int r=0;r<n;++r) for(int j=0;j<m;++j) if(draw(rng,3)) edges.push_back({r,j,draw(rng,20),0,0,0});
        int best_count=-1; 
        Cost best_cost=INF;
        function<void(int,int,Cost)> enumerate=[&](int r,int count,Cost cost) {
            if(r==n) { if(count>best_count || (count==best_count && cost<best_cost)) { best_count=count; best_cost=cost; } return; }
            enumerate(r+1,count,cost);
            for(auto e:edges) if(e.rider==r && seats[e.driver]) {
                --seats[e.driver]; 
                enumerate(r+1,count+1,cost+e.cost); 
                ++seats[e.driver];
            }
        };
        enumerate(0,0,0); 
        auto a=optimal_assignment(n,seats,edges); 
        validate_assignment(n,seats,edges,a);
        check(static_cast<int>(a.edge_indices.size())==best_count && a.cost==best_cost,"Flow versus exhaustive search");
    }
    vector<Candidate> trap{{0,0,1,0,0,0},{0,1,2,0,0,0},{1,0,2,0,0,0},{1,1,100,0,0,0}};
    check(optimal_assignment(2,{1,1},trap).cost==4,"Residual reassignment");
    check(greedy_assignment(2,{1,1},trap).cost==101,"Greedy counterexample");
    check(optimal_assignment(0,{},{}).edge_indices.empty(),"Empty matching");
    // DSU chain does not permit a pickup beyond the hub radius.
    Scenario chain; chain.roads.resize(4);
    for(int i=0;i<3;++i) { chain.roads[i].push_back({i+1,2}); chain.roads[i+1].push_back({i,2}); }
    chain.riders={{0},{1},{2}}; 
    chain.drivers={{0,0,3}}; 
    chain.destination=3; 
    chain.walk_radius=2;
    DistanceCache dc(chain.roads,relevant_sources(chain),true); auto candidates=build_candidates(chain,dc);
    check(candidates.components==1,"Expected transitive component");
    check(candidates.edges.size()==2,"Radius must reject distant component member");
    for(unsigned seed=0;seed<10;++seed) {
        auto s=generate_scenario(60,seed,6); 
        DistanceCache cache(s.roads,relevant_sources(s),true);
        auto set=build_candidates(s,cache); 
        vector<int> seats;
        for(auto driver:s.drivers) seats.push_back(driver.seats);
        auto a=optimal_assignment(60,seats,set.edges); auto b=greedy_assignment(60,seats,set.edges);
        validate_assignment(60,seats,set.edges,a);
        check(a.edge_indices.size()>=b.edge_indices.size(),"Optimal loses coverage");
        check(a.edge_indices.size()!=b.edge_indices.size() || a.cost<=b.cost,"Optimal costs more at equal coverage");
    }
    cout<<"PASS ride: "<<checks<<" checks plus heap structure validation after 20000 operations\n";
}
