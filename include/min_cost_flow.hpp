#pragma once
#include "support.hpp"
using namespace std;
class MinCostFlow {
public:
    struct Edge { int to, reverse, capacity; Cost cost; };
    vector<vector<Edge>> graph;
    explicit MinCostFlow(int n):graph(n) {}
    int add_edge(int u,int v,int capacity,Cost cost) {
        require(u>=0 && v>=0 && u<static_cast<int>(graph.size()) && v<static_cast<int>(graph.size()) && u!=v && capacity>=0 && cost>=0 && cost<INF/static_cast<Cost>(graph.size()+1),"Invalid forward flow edge");
        int index=static_cast<int>(graph[u].size());
        int reverse=static_cast<int>(graph[v].size());
        graph[u].push_back({v,reverse,capacity,cost});
        graph[v].push_back({u,index,0,-cost});
        return index;
    }
    pair<int,Cost> solve(int source,int sink) {
        require(source!=sink,"Flow terminals must differ");
        const int n=static_cast<int>(graph.size());
        vector<Cost> potential(n,0); int flow=0; Cost cost=0;
        for (;;) {
            vector<Cost> distance(n,INF);
            vector<int> previous_node(n,-1),previous_edge(n,-1);
            using Item=pair<Cost,int>;
            priority_queue<Item,vector<Item>,greater<Item>> queue;
            distance[source]=0; queue.push({0,source});
            while(!queue.empty()) {
                auto item=queue.top(); queue.pop(); int u=item.second;
                if(item.first!=distance[u]) continue;
                for(int i=0;i<static_cast<int>(graph[u].size());++i) {
                    const Edge& e=graph[u][i];
                    if(e.capacity==0) continue;
                    Cost reduced=e.cost+potential[u]-potential[e.to];
                    require(reduced>=0,"Negative reduced cost: potential invariant broken");
                    if(distance[u]+reduced<distance[e.to]) {
                        distance[e.to]=distance[u]+reduced;
                        previous_node[e.to]=u; previous_edge[e.to]=i;
                        queue.push({distance[e.to],e.to});
                    }
                }
            }
            if(distance[sink]==INF) break;
            for(int v=0;v<n;++v) if(distance[v]!=INF) potential[v]+=distance[v];
            int amount=numeric_limits<int>::max();
            for(int v=sink;v!=source;v=previous_node[v])
                amount=min(amount,graph[previous_node[v]][previous_edge[v]].capacity);
            for(int v=sink;v!=source;v=previous_node[v]) {
                Edge& e=graph[previous_node[v]][previous_edge[v]];
                e.capacity-=amount; graph[v][e.reverse].capacity+=amount;
                cost+=amount*e.cost;
            }
            flow+=amount;
        }
        return {flow,cost};
    }
};
