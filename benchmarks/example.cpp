#include <cassert>
#include "bench-lib/benchmark.hpp"
#include "road-cost/road_cost.hpp"
#include "ctr/ctr.hpp"

int main() {
  std::string csv_name = "construction";
  std::vector<std::string> names = {"taxis_5001x5001_oporto", "taxis_oporto", "taxis_cc_5001x5001_oporto"};
  for(size_t tt = 0; tt < names.size(); ++tt) {
    std::string input = names[tt];
    ct::rct<300> rct;
    ct::ctr<32,63,300> ctr;

    BenchLib::Benchmark bench;
    bench.add(input, [&rct, input]() {
        rct = ct::rct<300>("input/"+input+".csv");
        }).set_label("rct");
    bench.add(input, [&ctr, input]() {
        ctr = ct::ctr<32,63,300>("input/"+input+".csv");
        }).set_label("ctr");
    bench.run(2, 2);

    sdsl::store_to_file(rct, "cds/rct"+input+".sdsl");
    sdsl::store_to_file(ctr, "cds/ctr"+input+".sdsl");
    if(tt == 0) bench.write_csv(csv_name);
    else bench.append_csv(csv_name);
  } 
  return 0;
}
