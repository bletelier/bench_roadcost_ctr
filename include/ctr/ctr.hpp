#ifndef CTR_HPP
#define CTR_HPP

#include "sdsl/wm_int.hpp"
#include "sdsl/wt_int.hpp"
#include "sdsl/rrr_vector.hpp"
#include "sdsl/int_vector.hpp"
#include "sdsl/construct.hpp"
#include "ctr/utils.hpp"
#include "ctr/csa_ctr.hpp"
#include <string>
namespace ct {
  template<
    uint64_t psi_sampling = 32,
    uint64_t rrr_sampling = 63,
    uint64_t time_interval = 300> //5 mins in seconds
  class ctr {
    public:
      typedef uint64_t                       size_type;
      typedef uint64_t                       t_64;
      typedef ct::csa_ctr<psi_sampling>      t_csa;
      typedef sdsl::rrr_vector<rrr_sampling> t_rv;
      typedef sdsl::wm_int<sdsl::bit_vector>             t_wm;
      typedef std::string                    t_str;
      typedef sdsl::int_vector<64>           t_64v;
      typedef sdsl::int_vector<>             t_iv;
      typedef sdsl::wt_int<t_rv>             t_wt;
      typedef typename t_csa::t_range        t_range;
      typedef std::vector<std::vector<std::string>> t_input;
    protected:
      t_csa csa;
      t_wm  wm;
      bool bb = true;
    public:
      t_64 get_stops_sigma() {
        return csa.c_sigma;
      }
      t_64 get_timestamp_sigma() {
        return csa.c_terminator_value;
      }
      ctr() {};
      
      t_64 wt_size() {
        return wm.size();
      }

      ctr(t_str input_file) {
        //Input format:
        //stopid_1_1:time_1_1,stopid_1_2:time_1_2,...,stopid_1_k:time_1_k
        //stopid_2_1:time_2_1,stopid_2_2:time_2_2,...,stopid_2_m:time_2_m
        //...
        //stopid_n_1:time_n_1,stopid_n_2:time_n_2,...,stopid_n_l:time_n_l
        
        t_input parsed_input = ctr_utils::parse_input_with_separator(input_file, ":;");
        
        t_64 min_timestamp = 18446744073709551615UL; //u64::MAX
        t_64 max_timestamp = 0;
        t_64 max_stop = 0;
        
        std::vector<std::vector<t_64>> stops;
        std::vector<std::vector<t_64>> times;
        t_64 id = 0;
        std::vector<std::pair<std::vector<t_64>, t_64>> input;
        t_64 _1100 = 0;
        for(std::vector<std::string> &parsed_line: parsed_input) {
          //Stops
          t_64 pl_size = parsed_line.size();
          std::vector<t_64> stops_;
          std::vector<t_64> times_;
          for(t_64 i = 0; i < pl_size; i+=2) {
            if(i != 0 and i != pl_size - 2 and parsed_line[i][0] != 'T') continue;
            t_str next_stop = parsed_line[i][0] == 'T' ? parsed_line[i].substr(1) : parsed_line[i];
            t_64 parsed_stop = std::stoul(next_stop);
            if(bb) std::cout << parsed_stop << ' ';
            max_stop = std::max(max_stop, parsed_stop);
            stops_.push_back(parsed_stop);
          }
          //Times
          for(t_64 i = 1; i < pl_size; i+=2) {
            if(i != 1 and i != pl_size - 1 and parsed_line[i-1][0] != 'T') continue;
            t_64 parsed_timestamp = std::stoul(parsed_line[i]);
            min_timestamp = std::min(min_timestamp, parsed_timestamp);
            max_timestamp = std::max(max_timestamp, parsed_timestamp);
            times_.push_back(parsed_timestamp);
          }
          bb = false;
          //aux almacena lo que se ordenará siguiendo el paper
          std::vector<t_64> aux;
          t_64 stopssize = (t_64) stops_.size();
          aux.push_back(stops_[0]);
          aux.push_back(stops_[stopssize-1]);
          aux.push_back(times_[0]);
          for(t_64 i = 1; i < (t_64) stops_.size() - 1; ++i) {
            aux.push_back(stops_[i]);
          }
          assert(stops_.size() == times_.size());
          input.push_back({aux, id++});
          //falta ordenar input
          // 0 es un $, luego en el csa se convierte en el $ lexicografico correspondiente
          stops_.push_back(0);
          // el $ se le asigna el tiempo del primer elemento
          times_.push_back(std::stoul(parsed_line[1]));
          stops.push_back(stops_);
          times.push_back(times_);

          //limpiar la memoria del input que ya no necesitamos
          parsed_line = std::vector<std::string>();
        }
        
          std::cout << "SIZES: " << stops.size() << ' ' << times.size() << '\n';

        std::cout << '\n'; min_timestamp << ' ' << max_timestamp << '\n';
        //ordernar según lo dicho en el paper (inicio, fin, tiempo_inicio, resto de paradas)
        std::sort(input.begin(), input.end());

        std::vector<t_64> final_stops;
        std::vector<t_64> final_times;
        t_64 timestamp_delta = min_timestamp/time_interval;
        
        t_64 ans = 0;
        for(int i = 0; i < input.size(); ++i) {
          for(auto v: stops[input[i].second]){
            final_stops.push_back(v);
          }
          if(final_stops[final_stops.size() - 2] == 1100) _1100++; 
          for(auto v: times[input[i].second]){
            final_times.push_back(v);
          }
          t_64 ress = (times[input[i].second][0] /time_interval) - timestamp_delta;
          //std::cout << ress << ' ' << times[input[i].second][0] << '\n'; 
          if(stops[input[i].second][0] == 959 and ress >= 587 and ress <= 1665)
            ans++;
        }
        std::cout << min_timestamp/time_interval - timestamp_delta << ' ' << max_timestamp/time_interval - timestamp_delta << '\n';
        std::cout << "Expected ans: "  << ans << ' ' << _1100<< '\n';

        //$ final
        final_stops.push_back(0);
        //ver si el $ final tiene el primer elemento o el menor
        final_times.push_back(min_timestamp);

        t_64 sizes = (t_64) final_stops.size();
       // t_64 times_size = (max_timestamp/time_interval) - timestamp_delta + 1;
        t_iv icode(sizes);
        t_64v text(sizes);
        for(int i = 0; i < sizes; ++i) {
          icode[i] = (final_times[i]/time_interval) - timestamp_delta;
          text[i] = final_stops[i];
        }
        assert(text.size() == icode.size());
        //paper example already ordered by stops, icode_psi will be calculated in the csa.
        //t_iv icode({0,3,5,0,5,7,8,5,10,13,14,15,10,2,4,6,8,10,2,9,11,12,9,12,14,15,12,0});
        //t_64v text({1,2,3,0,1,2,3,0,2,3,10,6,0,2,3,10,4,7,0,3,10,5,0,9,8,7,0,0});
        csa = t_csa(text, icode);
        sdsl::construct_im(wm, icode);
      }

      //SPATIAL QUERIES
      t_64 bws_starts_with_x(t_64 initial_stop) {
        t_64v pattern({(t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;

        return range.second - range.first + 1;
      }

      struct Node {
        t_64 l;
        t_64 r;
        t_64 i, j;

        Node(t_64 _l, t_64 _r, t_64 _i, t_64 _j) {
          l = _l;
          r = _r;
          i = _i;
          j = _j;
        }
      };

      struct Compare {
        bool operator() (Node obj1, Node obj2) {
          t_64 q1 = obj1.r - obj1.l + 1;
          t_64 q2 = obj2.r - obj2.l + 1;
          if(q1 < q2) return true;
          if(q1 > q2) return false;
          q1 = obj1.j - obj1.i + 1;
          q2 = obj2.j - obj2.i + 1;
          return q1 >= q2; 
        }
      };

      std::vector<std::pair<t_64, t_64>> top_k_origins(t_64 k) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<Node, std::vector<Node>, Compare> pq;
        Node initial(1, csa.c_terminator_value-1, 1, csa.c_sigma-1);
        pq.push(initial);
        t_64v pattern({(t_64) 0, csa.c_sigma-1});
        while(!pq.empty() and curr_k < k) {
          Node top = pq.top();
          pq.pop();
          if(top.i == top.j) {
            res[curr_k++] = {top.r - top.l + 1, top.i};
            continue;
          }
          t_64 mid_stop = top.i + ((top.j - top.i)/2);
          pattern[1] = mid_stop;
          t_64 range = csa.backward_search_ir(pattern);
          Node l_partition(top.l, range, top.i, mid_stop);
          Node r_partition(range+1, top.r, mid_stop+1, top.j); 
          pq.push(l_partition);
          pq.push(r_partition);

        }
        return res;
      }

      //Daniil no puede dado un origen, los top-k destinos si no es secuencial.
      std::vector<std::pair<t_64, t_64>> top_k_destinations(t_64 k) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<std::pair<t_64, t_64>, std::vector<std::pair<t_64, t_64>>, std::greater<std::pair<t_64,t_64>>> pq;
        t_64v pattern({(t_64) 0, (t_64) 0});
        for(t_64 i = 1; i <=k; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) {pq.push({0, i}); continue;}
          t_64 q = rg.second - rg.first + 1;
          pq.push({q, i});
        }
        for(t_64 i = k+1; i <= csa.c_sigma - 1; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) continue; 
          t_64 q = rg.second - rg.first + 1;
          if(pq.top().first < q) {
            pq.pop();
            pq.push({q, i});
          }
        }
        while(!pq.empty() and curr_k < k) {
          res[(k-1)-curr_k++] = pq.top();
          pq.pop();
        }
        return res;
      }

      //Daniil no puede dado un origen, los top-k destinos si no es secuencial.
      std::vector<std::pair<t_64, t_64>> top_k_destinations_of_x(t_64 initial_stop, t_64 k) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<std::pair<t_64, t_64>, std::vector<std::pair<t_64, t_64>>, std::greater<std::pair<t_64,t_64>>> pq;
        t_64v pattern({(t_64) 0, (t_64) 0, initial_stop});
        for(t_64 i = 1; i <=k; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) {pq.push({0, i}); continue;}
          t_64 q = rg.second - rg.first + 1;
          pq.push({q, i});
        }
        for(t_64 i = k+1; i <= csa.c_sigma - 1; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) continue; 
          t_64 q = rg.second - rg.first + 1;
          if(pq.top().first < q) {
            pq.pop();
            pq.push({q, i});
          }
        }
        while(!pq.empty() and curr_k < k) {
          res[(k-1)-curr_k++] = pq.top();
          pq.pop();
        }
        return res;
      }

      //Daniil debería poder hacer dado un destino el top-k origen
      std::vector<std::pair<t_64, t_64>> top_k_origins_of_x(t_64 destination_stop, t_64 k) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        t_64v init_pat({destination_stop, (t_64) 0});
        t_range init_range = csa.backward_search(init_pat);
        if(init_range.first == csa.c_text_size) return res;
        std::priority_queue<Node, std::vector<Node>, Compare> pq;
        //(l, r, i, j)
        Node initial(init_range.first, init_range.second, 1, csa.c_sigma-1);
        pq.push(initial);
        t_64v pattern({destination_stop, (t_64) 0, (t_64) 0});
        while(!pq.empty() and curr_k < k) {
          Node top = pq.top();
          pq.pop();
          if(top.i == top.j) {
            res[curr_k++] = {top.r - top.l + 1, top.i};
            continue;
          }
          t_64 mid_stop = top.i + ((top.j - top.i)/2);
          pattern[2] = mid_stop;
          //Aca necesitamos un bwsearch con insertion rank xd
          t_64 range = csa.backward_search_ir(pattern); 
          Node l_partition(top.l, range, top.i, mid_stop);
          Node r_partition(range+1, top.r, mid_stop+1, top.j);
          pq.push(l_partition);
          pq.push(r_partition);

        }
        return res;
      }


      struct Node2 {
        t_64 l;
        t_64 r;
        t_64 i, j;
        t_64 q;

        Node2(t_64 _l, t_64 _r, t_64 _i, t_64 _j, t_64 _q) {
          l = _l;
          r = _r;
          i = _i;
          j = _j;
          q = _q;
        }
      };

      struct Compare2 {
        bool operator() (Node2 obj1, Node2 obj2) {
          if(obj1.q < obj2.q) return true;
          if(obj1.q > obj2.q) return false;
          t_64 q1 = obj1.j - obj1.i + 1;
          t_64 q2 = obj2.j - obj2.i + 1;
          return q1 >= q2; 
        }
      };

      std::vector<std::pair<t_64, t_64>> top_k_origins(t_64 k, t_64 t1, t_64 t2) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<Node2, std::vector<Node2>, Compare2> pq;
        t_64 quant = wm.count_range_search_2d(1, csa.c_terminator_value-1, t1, t2);
        Node2 initial(1, csa.c_terminator_value-1, 1, csa.c_sigma-1, quant);
        pq.push(initial);
        t_64v pattern({(t_64) 0, csa.c_sigma-1});
        while(!pq.empty() and curr_k < k) {
          Node2 top = pq.top();
          pq.pop();
          if(top.i == top.j) {
            res[curr_k++] = {top.q, top.i};
            continue;
          }
          t_64 mid_stop = top.i + ((top.j - top.i)/2);
          pattern[1] = mid_stop;
          t_64 range = csa.backward_search_ir(pattern);
          t_64 quant_l = wm.count_range_search_2d(top.l, range, t1, t2);
          t_64 quant_r = wm.count_range_search_2d(range+1, top.r, t1, t2);
          Node2 l_partition(top.l, range, top.i, mid_stop,quant_l);
          Node2 r_partition(range+1, top.r, mid_stop+1, top.j, quant_r);
          pq.push(l_partition);
          pq.push(r_partition);

        }
        return res;
      }

      std::vector<std::pair<t_64, t_64>> top_k_origins_of_x(t_64 destination_stop, t_64 k, t_64 t1, t_64 t2) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        t_64v init_pat({destination_stop, (t_64) 0});
        t_range init_range = csa.backward_search(init_pat);
        if(init_range.first == csa.c_text_size) return res;
        std::priority_queue<Node2, std::vector<Node2>, Compare2> pq;
        t_64 quant = wm.count_range_search_2d(init_range.first, init_range.second, t1, t2);
        Node2 initial(init_range.first, init_range.second, 1, csa.c_sigma-1, quant);
        pq.push(initial);
        t_64v pattern({destination_stop, (t_64) 0, (t_64) 0});
        while(!pq.empty() and curr_k < k) {
          Node2 top = pq.top();
          pq.pop();
          if(top.i == top.j) {
            res[curr_k++] = {top.q, top.i};
            continue;
          }
          t_64 mid_stop = top.i + ((top.j - top.i)/2);
          pattern[2] = mid_stop;
          t_64 range = csa.backward_search_ir(pattern);
          t_64 quant_l = wm.count_range_search_2d(top.l, range, t1, t2);
          t_64 quant_r = wm.count_range_search_2d(range+1, top.r, t1, t2);

          Node2 l_partition(top.l, range, top.i, mid_stop,quant_l);
          Node2 r_partition(range+1, top.r, mid_stop+1, top.j, quant_r);
          pq.push(l_partition);
          pq.push(r_partition);

        }
        return res;
      }
 
      //Daniil no puede dado un origen, los top-k destinos si no es secuencial.
      std::vector<std::pair<t_64, t_64>> top_k_destinations_of_x(t_64 initial_stop, t_64 k, t_64 t1, t_64 t2) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<std::pair<t_64, t_64>, std::vector<std::pair<t_64, t_64>>, std::greater<std::pair<t_64,t_64>>> pq;
        t_64v pattern({(t_64) 0, (t_64) 0, initial_stop});
        for(t_64 i = 1; i <=k; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) {pq.push({0, i}); continue;}
          t_64 q = wm.count_range_search_2d(csa.c_psi[rg.first], csa.c_psi[rg.second], t1, t2); 
          pq.push({q, i});
        }
        for(t_64 i = k+1; i <= csa.c_sigma - 1; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) continue;
          t_64 q = wm.count_range_search_2d(csa.c_psi[rg.first], csa.c_psi[rg.second], t1, t2); 
          if(pq.top().first < q) {
            pq.pop();
            pq.push({q, i});
          }
        }
        while(!pq.empty() and curr_k < k) {
          res[(k-1)-curr_k++] = pq.top();
          pq.pop();
        }
        return res;
      }     

      //Daniil no puede dado un origen, los top-k destinos si no es secuencial.
      std::vector<std::pair<t_64, t_64>> top_k_destinations(t_64 k, t_64 t1, t_64 t2) {
        t_64 curr_k = 0;
        std::vector<std::pair<t_64, t_64>> res(k);
        std::priority_queue<std::pair<t_64, t_64>, std::vector<std::pair<t_64, t_64>>, std::greater<std::pair<t_64,t_64>>> pq;
        t_64v pattern({(t_64) 0, (t_64) 0});
        for(t_64 i = 1; i <=k; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) {pq.push({0, i}); continue;}
          t_64 q = wm.count_range_search_2d(rg.first, rg.second, t1, t2); 
          pq.push({q, i});
        }
        for(t_64 i = k+1; i <= csa.c_sigma - 1; ++i) {
          pattern[0] = i;
          t_range  rg = csa.backward_search(pattern);
          if(rg.first == csa.c_text_size) continue;
          t_64 q = wm.count_range_search_2d(rg.first, rg.second, t1, t2); 
          if(pq.top().first < q) {
            pq.pop();
            pq.push({q, i});
          }
        }
        while(!pq.empty() and curr_k < k) {
          res[(k-1)-curr_k++] = pq.top();
          pq.pop();
        }
        return res;
      }

      t_64 bws_from_x_to_y(t_64 initial_stop, t_64 ending_stop) {
        t_64v pattern({ending_stop, (t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1;
      }

      t_64 bws_ends_with_x(t_64 ending_stop) {
        t_64v pattern({ending_stop, (t_64) 0});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1;
      }

      //Espacial
      t_64 bws_from_x_using_ws_unordered(t_64 initial_stop, std::vector<t_64> transfer_stops) {
        t_64v pattern({(t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size)
          return 0;
        //aqui tenemos el rango [l..r] original que empieza con *initial_stop*, apuntado en el *i*-esimo elemento
        //ahora queremos, saber si alguno de todos los viajes en el rango [l..r] posee todos los transfer_stops
        //sin importar el orden.
        t_64 ans = 0;
        t_64 ts_size = transfer_stops.size();
        for(t_64 i = range.first; i <= range.second; ++i) {
          t_64 i_prime = csa.c_psi[i];
          t_64 ts_size_aux = ts_size;
          //std::vector<bool> vis(ts_size, false);
          t_64 t_pos = csa.c_psi[i_prime];
          while(csa.c_psi[t_pos] != i) {
            t_64 calc_stop = csa.c_D_rank(t_pos) - !(csa.c_D[t_pos]); 
            for(t_64 t = 0; t < ts_size_aux; ++t) {
              if(calc_stop == transfer_stops[t]) {
                ts_size_aux--;
                //vis[t] = true;
                std::swap(transfer_stops[t], transfer_stops[ts_size_aux]);
                t--;
              }
            }
            if(ts_size_aux == 0) {ans++; break;}
            t_pos = csa.c_psi[t_pos];
          }
        }
        return ans;
      }
      //Espacio-Temporal
      t_64 bws_from_x_using_ws_unordered(t_64 initial_stop, std::vector<t_64> transfer_stops, t_64 t1, t_64 t2) {
        t_64v pattern({(t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size)
          return 0;
        //aqui tenemos el rango [l..r] original que empieza con *initial_stop*, apuntado en el *i*-esimo elemento
        //ahora queremos, saber si alguno de todos los viajes en el rango [l..r] posee todos los transfer_stops
        //sin importar el orden.
        t_64 ans = 0;
        std::vector<t_64> Ls; 
        std::vector<t_64> Rs; 
        t_64 ts_size = transfer_stops.size();
        for(t_64 i = range.first; i <= range.second; ++i) {
          t_64 i_prime = csa.c_psi[i];
          bool open = true;
          t_64 ts_size_aux = ts_size;
          //std::vector<bool> vis(ts_size, false);
          t_64 t_pos = csa.c_psi[i_prime];
          while(csa.c_psi[t_pos] != i) {
            t_64 calc_stop = csa.c_D_rank(t_pos) - !(csa.c_D[t_pos]); 
            for(t_64 t = 0; t < ts_size_aux; ++t) {
              if(calc_stop == transfer_stops[t]) {
                ts_size_aux--;
                //vis[t] = true;
                std::swap(transfer_stops[t], transfer_stops[ts_size_aux]);
                t--;
              }
            }
            if(ts_size_aux == 0 and open) {
              open = false;
              Ls.push_back(i);
              Rs.push_back(i);
              break;
            }
            else if(ts_size_aux > 0 and !open) {
              open = true;
            }
            else if(ts_size_aux == 0 and !open) {
              Rs[(t_64) Rs.size() - 1] = i;
              break;
            }
            
            t_pos = csa.c_psi[t_pos];
          }
        }
        assert(Ls.size() == Rs.size());
        for(t_64 i = 0; i < (t_64) Ls.size(); ++i) {
          auto res1 = wm.range_search_2d(Ls[i], Rs[i], t1, t2, false); 
          ans += res1.first;
        }
        return ans;
      }


      t_64 bws_from_x_using_ws_ordered(t_64 initial_stop, std::vector<t_64> transfer_stops) {
        t_64 ts_size = transfer_stops.size();
        t_64v pattern(2+ts_size, (t_64) 0);
        pattern[0] = (t_64) 0;
        pattern[1] = initial_stop;
        for(int i = 0; i < ts_size; ++i)
          pattern[i+2] = transfer_stops[i];
        std::cout << pattern << '\n';
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size)
          return 0;
        return range.second - range.first + 1;
      }

      t_64 bws_from_x_to_y_ts(t_64 initial_stop, t_64 ending_stop, t_64 t1, t_64 t2) {
        t_64v pattern({ending_stop, (t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;

        t_64 terminator_starting = csa.c_psi[range.first]; 
        t_64 terminator_ending = terminator_starting + range.second - range.first;

        t_64 res = wm.count_range_search_2d(terminator_starting, terminator_ending, t1, t2); 
        return res;
      }

      t_64 bws_from_x_to_y_te(t_64 initial_stop, t_64 ending_stop, t_64 t1, t_64 t2) {
        t_64v pattern({ending_stop, (t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;


        t_64 res = wm.count_range_search_2d(range.first, range.second, t1, t2); 
        return res;
      }

      t_64 uses_x(t_64 stop) {
        t_range range = csa.range_contains(stop);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1; 
      }


      //TEMPORAL QUERIES
      t_64 starts_t(t_64 t1, t_64 t2) {
        //auto deberia ser el tremendo tipo de datos, por eso mejor auto jeje
        t_64 res = wm.count_range_search_2d(1, csa.c_terminator_value, t1, t2);
        return res;
      } 

      t_64 uses_t(t_64 t1, t_64 t2) {
        //auto deberia ser el tremendo tipo de datos, por eso mejor auto jeje
        auto res = wm.range_search_2d(csa.c_terminator_value+1, csa.c_text_size-1, t1, t2, false);
        return res.first;
      } 

      //OJO ES UNA APROXIMACIÓN, EL ORIGINAL NO LO RESUELVE DE MANERA EXACTA.
      t_64 trips_t(t_64 t1, t_64 t2) {
        //el paper reclama que no tiene una forma de calcularlo exacto sin añadir otro WT
        //u otra estructura extra, por lo que da como una buena aproximación starts_t
        return starts_t(t1,t2);
      }
      
      //SPATIO-TEMPORAL QUERIES
      t_64 transfers_with_x(t_64 transfer_stop, t_64 t1, t_64 t2) {
        //aqui ver si vale la pena usar la WM para filtrar los puntos utiles o hacer backtracking para filtrar la info
        //para el caso de solo espacial, seria recorrer sin backtracking (probar todo) el espacio-temporal me permite
        //hacer backtracking pa filtrar por lo que es mas rapido.
        auto points = wm.range_search_2d(1, csa.c_terminator_value, t1, t2, true);
        t_64 ans = 0;
        for(auto ps: points.second) {
          t_64 i_prime = csa.c_psi[ps.first];
          t_64 ts_size_aux = 1;
          t_64 t_pos = csa.c_psi[i_prime];
          while(csa.c_psi[t_pos] != ps.first) {
            t_64 calc_stop = csa.c_D_rank(t_pos) - !(csa.c_D[t_pos]); 
            if(calc_stop == transfer_stop) {
              ans++;
              break;
            } 
            t_pos = csa.c_psi[t_pos];
          }
        }
        return ans;
      } 



      t_64 bws_starts_with_x(t_64 initial_stop, t_64 t1, t_64 t2) {
        t_64v pattern({(t_64) 0, initial_stop});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;

        t_64 res = wm.count_range_search_2d(range.first, range.second, t1, t2);
        return res;
      }

      t_64 bws_ends_with_x(t_64 ending_stop, t_64 t1, t_64 t2) {
        t_64v pattern({ending_stop, (t_64) 0});
        t_range range = csa.backward_search(pattern);
        if(range.first == csa.c_text_size) 
          return 0;
        t_64 res = wm.count_range_search_2d(range.first, range.second, t1, t2);
        return res;
      }



      t_64 uses_x(t_64 stop, t_64 t1, t_64 t2) {
        t_range range = csa.range_contains(stop);
        if(range.first == csa.c_text_size) 
          return 0;
        auto res = wm.range_search_2d(range.first, range.second, t1, t2);
        return res.first;
      }


      //IGNORAR QUERIES DE AQUÍ PA ABAJO, ERAN PA PROBAR JEJE
      //ANTES DE IMPLEMENTAR EL BACKWARD_SEARCH
      //SPATIAL QUERIES
      t_64 starts_with_x(t_64 initial_stop) {
        t_range range = csa.range_starting_with(initial_stop);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1;
      }

      t_64 ends_with_x(t_64 ending_stop) {
        t_range range = csa.range_ending_with(ending_stop);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1; 
      }

      t_64 from_x_to_y(t_64 initial_stop, t_64 ending_stop) {
        t_range range = csa.range_starting_ending_with(initial_stop, ending_stop);
        if(range.first == csa.c_text_size) 
          return 0;
        return range.second - range.first + 1; 
      }      
      
      

      //SPATIO-TEMPORAL QUERIES
      t_64 starts_with_x(t_64 initial_stop, t_64 t1, t_64 t2) {
        t_range range = csa.range_starting_with(initial_stop);
        if(range.first == csa.c_text_size) 
          return 0;
        auto res = wm.range_search_2d(range.first, range.second, t1, t2);
        return res.first;
      }

      t_64 ends_with_x(t_64 ending_stop, t_64 t1, t_64 t2) {
        t_range range = csa.range_ending_with(ending_stop);
        if(range.first == csa.c_text_size) 
          return 0;
        auto res = wm.range_search_2d(range.first, range.second, t1, t2);
        return res.first;
      }

      
      t_64 from_x_to_y(t_64 initial_stop, t_64 ending_stop, t_64 t1, t_64 t2, bool strong = false) {
        t_range range = csa.range_starting_ending_with(initial_stop, ending_stop);

        if(range.first == csa.c_text_size) 
          return 0;

        t_64 terminator_starting = csa.c_psi[range.first]; 
        t_64 terminator_ending = terminator_starting + range.second - range.first;
       
        auto res = wm.range_search_2d(terminator_starting, terminator_ending, t1, t2);
        
        if(res.first == 0) return 0;
        
        t_64 starting_delta = res.second[0].first - terminator_starting;
        t_64 ending_delta = terminator_ending - res.second[res.first - 1].first;

        //Siento que el paper está mal explicado o mal directamente la idea de from_x_to_y con weak semantics
        //lo dejaré sin esa opción por ahora, y solo se harán las strong semantic
        //if(!strong) {
        //  auto weak = wm.range_search_2d();
        //  return res.first + weak.first;
        //}
        //std::cout << wm.sigma << '\n';

        res = wm.range_search_2d(range.first + starting_delta, range.second - ending_delta, t1, t2);
        return res.first;
      }

      size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, std::string name="")const
      {
        //Create a node and store the different elements of our structure in that node
        sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
        size_type written_bytes = 0;
        written_bytes += csa.serialize(out, child, "csa");
        written_bytes += wm.serialize(out, child, "wm");
        return written_bytes;
      }

      void load(std::istream& in) {
        csa.load(in);
        wm.load(in);
      }

  };
}

#endif //CTR_HPP
