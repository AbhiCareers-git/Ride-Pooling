#pragma once
#include "matching.hpp"
inline Scenario load_scenario(const std::string& path) {
    std::ifstream file(path);require(static_cast<bool>(file),"Cannot read scenario: "+path);
    Scenario s;bool configured=false;std::string line;int line_number=0;
    while(std::getline(file,line)) {
        ++line_number;std::istringstream row(line);std::string kind,extra;
        if(!(row>>kind) || kind[0]=='#')continue;
        if(kind=="grid") {
            require(!configured,"Only one grid declaration is allowed");
            int side;unsigned seed;
            require(static_cast<bool>(row>>side>>seed>>s.destination>>s.walk_radius>>s.max_rider_extra>>s.max_driver_extra),"Invalid grid declaration");
            s.roads=grid(side,seed);configured=true;
            require(s.destination>=0 && s.destination<side*side && s.walk_radius>=0 && s.walk_radius<=100 && s.max_rider_extra>=0 && s.max_rider_extra<=10000 && s.max_driver_extra>=0 && s.max_driver_extra<=10000,"Invalid destination or limits");
        } else {
            require(configured,"Declare grid before riders/drivers");
            if(kind=="rider") {
                int pickup;require(static_cast<bool>(row>>pickup) && pickup>=0 && pickup<static_cast<int>(s.roads.size()),"Invalid pickup");
                s.riders.push_back({pickup});require(s.riders.size()<=5000,"At most 5000 riders");
            } else if(kind=="driver") {
                Driver d;require(static_cast<bool>(row>>d.origin>>d.hub>>d.seats),"Invalid driver");
                require(d.origin>=0 && d.origin<static_cast<int>(s.roads.size()) && d.hub>=0 && d.hub<static_cast<int>(s.roads.size()) && d.seats>=1 && d.seats<=8,"Invalid driver fields");
                s.drivers.push_back(d);require(s.drivers.size()<=5000,"At most 5000 drivers");
            } else throw std::runtime_error("Unknown record at line "+std::to_string(line_number));
        }
        require(!(row>>extra),"Unexpected extra field at line "+std::to_string(line_number));
    }
    require(configured,"Missing grid declaration");return s;
}
inline void solve_file(const std::string& path) {
    auto s=load_scenario(path);DistanceCache cache(s.roads,relevant_sources(s),true);
    auto candidates=build_candidates(s,cache);std::vector<int> seats;for(auto d:s.drivers)seats.push_back(d.seats);
    auto result=optimal_assignment(static_cast<int>(s.riders.size()),seats,candidates.edges);
    validate_assignment(static_cast<int>(s.riders.size()),seats,candidates.edges,result);
    std::cout<<"rider,driver,pickup,hub,destination,walk_minutes,rider_extra_minutes,cost\n";
    for(int i:result.edge_indices) {auto e=candidates.edges[i];std::cout<<e.rider<<','<<e.driver<<','<<s.riders[e.rider].pickup<<','<<s.drivers[e.driver].hub<<','<<s.destination<<','<<3*e.walk<<','<<e.rider_extra<<','<<e.cost<<'\n';}
    std::cout<<"Served "<<result.edge_indices.size()<<" of "<<s.riders.size()<<"; total cost "<<result.cost<<'\n';
}
