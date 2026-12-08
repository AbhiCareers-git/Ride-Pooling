#include "tests.hpp"
#include "scenario_io.hpp"

static void demo() {
    auto s=generate_scenario(12,42,5); DistanceCache cache(s.roads,relevant_sources(s),true);
    auto candidates=build_candidates(s,cache); std::vector<int> seats;
    for(auto d:s.drivers) seats.push_back(d.seats);
    auto best=optimal_assignment(12,seats,candidates.edges);
    auto greedy=greedy_assignment(12,seats,candidates.edges);
    std::cout<<"Shared-hub commuter pooling; destination node "<<s.destination<<"\n"
             <<"Node id = row * 5 + column. Road weights are synthetic driving minutes.\n"
             <<"DSU components: "<<candidates.components<<"; feasible rider-driver edges: "<<candidates.edges.size()<<"\n"
             <<"rider,pickup,driver,origin,hub,walk_minutes,rider_extra_minutes,weighted_cost\n";
    for(int i:best.edge_indices) {
        auto e=candidates.edges[i]; auto d=s.drivers[e.driver];
        std::cout<<e.rider<<','<<s.riders[e.rider].pickup<<','<<e.driver<<','<<d.origin<<','<<d.hub<<','<<3*e.walk<<','<<e.rider_extra<<','<<e.cost<<'\n';
    }
    std::cout<<"Optimal served="<<best.edge_indices.size()<<" cost="<<best.cost
             <<"; FCFS greedy served="<<greedy.edge_indices.size()<<" cost="<<greedy.cost<<"\n";
    std::cout<<"Average rider extra time="<<metrics(best,candidates.edges).first<<" minutes\n";
    std::cout<<"Small greedy trap: costs [[1,2],[2,100]], one seat per driver.\n"
             <<"Greedy takes 1+100=101. Residual flow reassigns to 2+2=4.\n";
}
static void benchmark(int count,int repeats) {
    std::cout<<"seed,requests,drivers,vertices,sources,components,candidate_edges,algorithm,served,total_cost,avg_rider_extra_min,unique_driver_extra_min,precompute_fib_ms,precompute_binary_ms,candidate_ms,solve_ms\n";
    for(int rep=0;rep<repeats;++rep) {
        unsigned seed=42+rep; auto s=generate_scenario(count,seed); auto sources=relevant_sources(s);
        Timer timer; DistanceCache fib(s.roads,sources,true); double fib_ms=timer.ms();
        timer=Timer{}; DistanceCache binary(s.roads,sources,false); double binary_ms=timer.ms();
        for(int u:sources) for(int v:sources) require(fib(u,v)==binary(u,v),"Cache disagreement");
        timer=Timer{}; auto candidates=build_candidates(s,fib); double candidate_ms=timer.ms();
        std::vector<int> seats; for(auto d:s.drivers) seats.push_back(d.seats);
        for(int algorithm=0;algorithm<2;++algorithm) {
            timer=Timer{};
            auto a=algorithm==0?greedy_assignment(count,seats,candidates.edges):optimal_assignment(count,seats,candidates.edges);
            double solve_ms=timer.ms(); validate_assignment(count,seats,candidates.edges,a); auto m=metrics(a,candidates.edges);
            std::cout<<seed<<','<<count<<','<<seats.size()<<','<<s.roads.size()<<','<<sources.size()<<','<<candidates.components<<','<<candidates.edges.size()<<','
                     <<(algorithm==0?"greedy":"min_cost_flow")<<','<<a.edge_indices.size()<<','<<a.cost<<','<<m.first<<','<<m.second<<','<<fib_ms<<','<<binary_ms<<','<<candidate_ms<<','<<solve_ms<<'\n';
        }
    }
}
int main(int argc,char** argv) {
    try {
        std::cout<<std::fixed<<std::setprecision(3);
        std::string command=argc>1?argv[1]:"help";
        if(command=="test" && argc==2) run_tests();
        else if(command=="demo" && argc==2) demo();
        else if(command=="solve" && argc==3) solve_file(argv[2]);
        else if(command=="bench" && argc<=4) benchmark(argc>2?integer(argv[2],1,5000):1000,argc>3?integer(argv[3],1,20):5);
        else { std::cout<<"ride demo | test | solve FILE | bench [requests=1000 (1..5000)] [seeds=5 (1..20)]\n"; return command=="help"?0:1; }
    } catch(const std::exception& e) { std::cerr<<"Error: "<<e.what()<<'\n'; return 1; }
}
