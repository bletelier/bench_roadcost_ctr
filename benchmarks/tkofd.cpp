#include <cassert>
#include <random> 
#include "road-cost/road_cost.hpp"
#include "ctr/ctr.hpp"
#include "bench-lib/benchmark.hpp"
#include "bench-lib/benchmark_manager.hpp"

typedef std::vector<std::pair<uint64_t, uint64_t>> t_res;

struct Data {
  uint64_t origin;
  uint64_t destination;
  uint64_t t1;
  uint64_t t2;
};

int main() {
  std::random_device rd; 
  std::mt19937 rng(rd()); 
  std::vector<std::string> names = {"taxis_oporto","taxis_cc_5001x5001_oporto"};
  uint64_t pasadas = 0;
  for(size_t tt = 0; tt < names.size(); ++tt) {
    std::string name = names[tt];
    std::string input = "cds/rct"+name+".sdsl";
    std::ifstream cds_path(input);
    ct::rct<300> rct;
    rct.load(cds_path);

    input = "cds/ctr"+name+".sdsl";
    cds_path = std::ifstream(input);
    ct::ctr<32, 63, 300> ctr;
    ctr.load(cds_path);

    std::vector<Data> data;
    std::ifstream file("input/"+name+".csv");
    std::string linea;
    int count = 0;

    while (std::getline(file, linea)) {
      if(count >= 1000) break;
      std::uniform_int_distribution<> dis(1, 50);
      if(dis(rng) == 1) {
        count++;
        std::vector<std::string> parsed = rct_utils::parse_line(linea, ":;");
        uint64_t origin = std::stoull(parsed[0]);
        uint64_t t1 = std::stoull(parsed[1]);
        uint64_t destination = std::stoull(parsed[(uint64_t)parsed.size() - 2]);
        uint64_t t2 = std::stoull(parsed[(uint64_t)parsed.size() - 1]);
        data.push_back({origin, destination, t1, t2});
      }
    }

    uint64_t n_runs = (uint64_t) data.size();
    std::cout << n_runs << '\n';
  
    uint64_t stops_sigma = rct.get_stops_sigma();
    uint64_t timestamp_sigma = rct.get_timestamp_sigma();

    std::vector<uint64_t> ks = {5, 10, 15, 30, 60, 120};

    for(auto const &kk: ks) {
      BenchLib::BenchmarkManager manager;
      for(int runs = 0; runs < n_runs; ++runs) {
        BenchLib::Benchmark bench;
        uint64_t origin = data[runs].origin;
        uint64_t destination = data[runs].destination;
        uint64_t t1 = (data[runs].t1/rct.get_time_interval()) - rct.get_time_delta();
        std::uniform_int_distribution<uint64_t> dist_timestamp(t1-1, rct.get_timestamp_sigma() - 1);
        uint64_t t2 = dist_timestamp(rng);

        std::cout << name << ' ' << kk << ' ' << origin << ' ' << destination << ' ' << t1 << ' ' << t2 << std::endl;
        bench.add(name+"_spatial_tkofd_rct", [&rct](uint64_t destination, uint64_t kk) {
            return rct.top_k_origins_of_x(destination, kk);
            }, destination, kk).set_label("rct").set_size_in_megabytes(sdsl::size_in_mega_bytes(rct)).set_input_size(kk);

        bench.add(name+"_spatial_tkofd_ctr", [&ctr](uint64_t destination, uint64_t kk) {
            return ctr.top_k_origins_of_x(destination, kk);
            }, destination, kk).set_label("ctr").set_size_in_megabytes(sdsl::size_in_mega_bytes(ctr)).set_input_size(kk);

        bench.add(name+"_spatiotemporal_tkofd_rct", [&rct](uint64_t destination, uint64_t kk, uint64_t t1, uint64_t t2) {
            return rct.top_k_origins_of_x(destination, kk, t1, t2);
            }, destination, kk, t1, t2).set_label("rct").set_size_in_megabytes(sdsl::size_in_mega_bytes(rct)).set_input_size(kk);

        bench.add(name+"_spatiotemporal_tkofd_ctr", [&ctr](uint64_t destination, uint64_t kk, uint64_t t1, uint64_t t2) {
            return ctr.top_k_origins_of_x(destination, kk, t1, t2);
            }, destination, kk, t1, t2).set_label("ctr").set_size_in_megabytes(sdsl::size_in_mega_bytes(ctr)).set_input_size(kk);

        bench.run();

        t_res rct_s_r = bench.get_result<t_res>(0);
        t_res ctr_s_r = bench.get_result<t_res>(1);
        for(int jjj = 0; jjj < kk; ++jjj) {
          assert(rct_s_r[jjj].first == ctr_s_r[jjj].first);
        }

        t_res rct_st_r = bench.get_result<t_res>(2);
        t_res ctr_st_r = bench.get_result<t_res>(3);
        for(int jjj = 0; jjj < kk; ++jjj) {
          assert(rct_st_r[jjj].first == ctr_st_r[jjj].first);
        }

        manager.add_results(bench.get_tasks());
      }

      manager.average_by_task();
      if(pasadas == 0) manager.write_csv("tkofd");
      else manager.append_csv("tkofd");
      pasadas++;
    }
  }


  return 0;
}
