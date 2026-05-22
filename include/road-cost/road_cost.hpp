#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <queue>
#include "sdsl/int_vector.hpp"
#include "sdsl/rank_support.hpp"
#include "sdsl/select_support.hpp"
#include "sdsl/enc_vector.hpp"
#include "sdsl/wm_int.hpp"
#include "sdsl/construct.hpp"
#include "road-cost/utils.hpp"

namespace ct {
  template<uint64_t time_interval = 300>
    class rct {
      public:
        typedef uint64_t                      size_type;
        typedef uint64_t                      t_64;
        typedef std::string                   t_str;
        typedef sdsl::enc_vector<>            t_ev;
        typedef sdsl::int_vector<>            t_iv;
        typedef sdsl::int_vector<16>          t_16v;
        typedef sdsl::int_vector<4>           t_4v;
        typedef sdsl::bit_vector              t_bv;
        typedef typename t_bv::rank_1_type    t_rank1;
        typedef typename t_bv::select_1_type  t_select1;
        typedef typename t_bv::rank_0_type    t_rank0;
        typedef typename t_bv::select_0_type  t_select0;
        typedef std::pair<t_64, t_64>         t_range;
        typedef sdsl::wm_int<t_bv>            t_wm;
      protected:
        t_64      n_routes;
        t_64      n_trips;
        t_64      sigma_s;
        t_64      sigma_t;
        t_64      min_timestamp;
        t_64      time_delta;

        t_64      n_transfers;
        //esto puede ser un enc_vector con psums
        t_ev      n_transfer_routes;
        t_16v     transfers;

        //Estos dos bloques deberian ser una clase en si xd
        //Origins info with origin-time
        t_bv      RoutesOD;
        t_select1 RoutesOD_s1;
        t_wm      DinO;
        t_bv      OTids;
        t_select1 OTids_s1;
        t_wm      OTtoR; 

        //Destination info with destination-time
        t_bv      RoutesDO;
        t_select1 RoutesDO_s1;
        t_wm      OinD;
        t_bv      DTids;
        t_select1 DTids_s1;
        t_wm      DTtoR;


      public:
        t_64 get_time_delta() {
          return time_delta;
        }

        t_64 get_time_interval() {
          return time_interval;
        }

        t_64 get_stops_sigma() {
          return sigma_s;
        }

        t_64 get_timestamp_sigma() {
          return sigma_t;
        }
        

        rct() {}; //default;

        rct(t_str const& input_path) {
          std::vector<std::pair<std::vector<t_64>, std::pair<t_64, t_64>>> routes;
          {
            std::cout << "parsing\n";
            std::vector<std::vector<t_str>> parsed_input = rct_utils::parse_input_with_separator(input_path, ":;");
            t_64 input_size = (t_64) parsed_input.size();
            //<O,D,Transfers, <time_o, time_d>>, luego  <D,O,Transfers, <time_d, time_o>>
            min_timestamp = 18446744073709551615UL;
            sigma_s = 0;
            sigma_t = 0;
            n_transfers = 0;
            for(t_64 i = 0; i < input_size; ++i) {
              std::vector<t_str> const& parsed_line = parsed_input[i];
              t_64 pl_size = (t_64) parsed_line.size();
              t_64 timestamp_o = std::stoull(parsed_line[1]);
              t_64 timestamp_d = std::stoull(parsed_line[pl_size - 1]);
              sigma_t = std::max({timestamp_o, timestamp_d, sigma_t});
              min_timestamp = std::min({timestamp_o, timestamp_d, min_timestamp});
              std::vector<t_64> trip;
              //O
              t_64 stop = std::stoull(parsed_line[0]);
              sigma_s = std::max(stop, sigma_s);
              trip.push_back(stop);
              //D
              stop = std::stoull(parsed_line[pl_size - 2]);
              sigma_s = std::max(stop, sigma_s);
              trip.push_back(stop);
              for(t_64 i = 2; i < pl_size - 2; i+=2) {
                if(parsed_line[i][0] != 'T') continue;
                t_str next_stop = parsed_line[i].substr(1);
                //T
                stop = std::stoull(next_stop);
                sigma_s = std::max(stop, sigma_s);
                trip.push_back(stop);
              }
              routes.push_back({trip, {timestamp_o, timestamp_d}});
            }
          }
          std::cout << "parsed\n";
          n_trips = (t_64) routes.size();
          time_delta = min_timestamp / time_interval;
          //[0..sigma_t-1]
          sigma_t = 1 + ((sigma_t / time_interval) - time_delta);
          std::cout << n_trips << ' ' << time_delta << ' ' << sigma_s << ' ' << sigma_t << '\n';
          //deberíamos tener todo pa empezar a trabajar con  los basados en O
          n_routes = 0;
          {
            std::sort(routes.begin(), routes.end());
            std::set<std::vector<t_64>> aux_routes;
            std::vector<t_64> count_s(sigma_s, 0);
            std::vector<t_64> count_t(sigma_t, 0);
            std::vector<t_64> last_r;
            std::vector<t_64> D_;
            std::vector<std::vector<t_64>> Ts_;
            std::vector<std::pair<t_64, t_64>> t_to_r_;
            t_64 t_check = 0;
            for(auto const& info: routes) {
              auto const &r = info.first;
              t_64 t_id = (info.second.first/time_interval) - time_delta;
              aux_routes.insert(r);
              count_t[t_id]++;
              if(r != last_r) {
                count_s[r[0]-1]++;
                n_routes++;
                D_.push_back(r[1]);
                std::vector<t_64> t_;
                for(t_64 i = 2; i < (t_64) r.size(); ++i) {
                  t_.push_back(r[i]);
                  n_transfers++;
                }
                Ts_.push_back(t_);
              }
              //Almacena valores entre [1..n_routes]
              t_to_r_.push_back({t_id, n_routes});
              last_r = r;
            }
            assert(n_routes == (t_64) aux_routes.size());
            t_iv n_transfer_routes_ (n_routes + 1, 0);
            transfers = t_16v(n_transfers);
            RoutesOD = t_bv(n_routes+sigma_s+1, 0);
            std::cout << n_routes << ' ' << D_.size() << ' ' << n_transfers << ' ' << RoutesOD.size() << '\n';
            OTids = t_bv(n_trips+sigma_t+1, 0);
            std::sort(t_to_r_.begin(), t_to_r_.end());
            t_iv OTtoR_(n_trips);
            t_iv D__(n_routes);

            
            /*
            for(t_64 i = 0; i < 100; ++i) {
              if(Ts_[i].size() > 1) {
                std::cout << i << ' ' << Ts_[i].size() << ": ";
                for(auto const& transfer_: Ts_[i]) {
                  std::cout << transfer_ << ' ';
                }
                std::cout << '\n';
              }
            }
            std::cout << '\n';
            */

            //Colocamos los transfers de cada ruta
            for(t_64 _id = 1; _id <= n_routes; ++_id) {
              n_transfer_routes_[_id] = (t_64)Ts_[_id - 1].size() + n_transfer_routes_[_id - 1];
            }
            t_64 transfer_id = 0;
            for(auto const& _trip: Ts_) {
              for(auto const& _transfer: _trip) {
                transfers[transfer_id++] = _transfer;
              }
            }
            assert(transfer_id == n_transfers);
            n_transfer_routes = t_ev(n_transfer_routes_);

            /*
            for(t_64 i = 0; i < 100; ++i) {
              if(n_transfer_routes_[i+1] - n_transfer_routes_[i] > 1) {
                std::cout << i << ' ' << n_transfer_routes_[i] << ": ";
                for(t_64 j = n_transfer_routes_[i]; j < n_transfer_routes_[i+1]; ++j) {
                  std::cout << transfers[j] << ' ';
                }
                std::cout << '\n';
              }
            }
            */
           
            //Routes bitvector
            std::cout << "RoutesOD\n";
            RoutesOD[0] = 1;
            t_64 pos = 1;
            for(t_64 s = 0; s < sigma_s-1; ++s) {
              pos += count_s[s];
              RoutesOD[pos++] = 1;
            }
            std::cout << "doone\n";
            RoutesOD[n_routes+sigma_s] = 1;
            RoutesOD_s1 = t_select1(&RoutesOD);

            //Times bitvector
            std::cout << "OTids\n";
            OTids[0] = 1;
            pos = 1;
            for(t_64 s = 0; s < sigma_t-1; ++s) {
              pos += count_t[s];
              OTids[pos++] = 1;
            }
            std::cout << "doone\n";
            OTids[n_trips+sigma_t] = 1;
            OTids_s1 = t_select1(&OTids);

            std::cout << "DinO\n";
            for(t_64 i = 0; i < n_routes; ++i) {
              D__[i] = D_[i];
            }
            sdsl::construct_im(DinO, D__);
            std::cout << "doone\n";

            std::cout << "OTtoR\n";
            for(t_64 i = 0; i < n_trips; ++i) {
              OTtoR_[i] = t_to_r_[i].second;
            }
            sdsl::construct_im(OTtoR, OTtoR_);
            std::cout << "doone\n";
          }
          {
            std::cout << routes[0].first[0] << ' ' << routes[0].first[1] << '\n';
            std::cout << routes[0].second.first << ' ' << routes[0].second.second << '\n';
            for(t_64 i = 0; i < n_trips; ++i) {
              swap(routes[i].first[0], routes[i].first[1]);
              swap(routes[i].second.first, routes[i].second.second);
            }
            std::cout << routes[0].first[0] << ' ' << routes[0].first[1] << '\n';
            std::cout << routes[0].second.first << ' ' << routes[0].second.second << '\n';
            std::sort(routes.begin(), routes.end());
            std::set<std::vector<t_64>> aux_routes;
            std::vector<t_64> count_s(sigma_s, 0);
            std::vector<t_64> count_t(sigma_t, 0);
            std::vector<t_64> last_r;
            std::vector<t_64> O_;
            std::vector<std::pair<t_64, t_64>> t_to_r_;
            t_64 r_id = 0;
            for(auto const& info: routes) {
              auto const &r = info.first;
              t_64 t_id = (info.second.first/time_interval) - time_delta;
              aux_routes.insert(r);
              count_t[t_id]++;
              if(r != last_r) {
                r_id++;
                count_s[r[0]-1]++;
                O_.push_back(r[1]);
              }
              //Almacena valores entre [1..n_routes]
              t_to_r_.push_back({t_id, r_id});
              last_r = r;
            }
            assert(r_id == n_routes);
            RoutesDO = t_bv(n_routes+sigma_s+1, 0);
            std::cout << n_routes << ' ' << O_.size()   << ' ' << RoutesDO.size() << '\n';
            DTids = t_bv(n_trips+sigma_t+1, 0);
            std::sort(t_to_r_.begin(), t_to_r_.end());
            t_iv DTtoR_(n_trips);
            t_iv O__(n_routes);

            //Routes bitvector
            std::cout << "RoutesDO\n";
            RoutesDO[0] = 1;
            t_64 pos = 1;
            for(t_64 s = 0; s < sigma_s-1; ++s) {
              pos += count_s[s];
              RoutesDO[pos++] = 1;
            }
            std::cout << "doone\n";
            RoutesDO[n_routes+sigma_s] = 1;
            RoutesDO_s1 = t_select1(&RoutesDO);

            //Times bitvector
            std::cout << "DTids\n";
            DTids[0] = 1;
            pos = 1;
            for(t_64 s = 0; s < sigma_t-1; ++s) {
              pos += count_t[s];
              DTids[pos++] = 1;
            }
            std::cout << "doone\n";
            DTids[n_trips+sigma_t] = 1;
            DTids_s1 = t_select1(&DTids);

            std::cout << "OinD\n";
            for(t_64 i = 0; i < n_routes; ++i) {
              O__[i] = O_[i];
            }
            sdsl::construct_im(OinD, O__);
            std::cout << "doone\n";

            std::cout << "DTtoR\n";
            for(t_64 i = 0; i < n_trips; ++i) {
              DTtoR_[i] = t_to_r_[i].second;
            }
            sdsl::construct_im(DTtoR, DTtoR_);
            std::cout << "doone\n";
          }
        }

        void stops() {
          std::cout << n_trips << ' ' << sigma_s << '\n';
        }

        rct& operator=(const rct& o) {
          if (this != &o) {
            copy(o);
          }
          return *this;
        }

        //IMPORTANTE: LOS ID DE RUTA VAN DE 1 a N_ROUTES
        t_64 starts_with_x(t_64 o_stop) {
          t_64 l = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          return OTtoR.count_range_search_2d(0, n_trips - 1, l+1, r+1);
        }
        
        t_64 starts_with_x(t_64 o_stop, t_64 t1, t_64 t2) {
          t_64 l = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          return OTtoR.count_range_search_2d(i, j, l+1, r+1);
        }

        t_64 ends_with_x(t_64 d_stop) {
          t_64 l = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          return DTtoR.count_range_search_2d(0, n_trips - 1, l+1, r+1);
        }
        
        t_64 ends_with_x(t_64 d_stop, t_64 t1, t_64 t2) {
          t_64 l = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          return DTtoR.count_range_search_2d(i, j, l+1, r+1);
        }

        t_64 from_x_to_y(t_64 o_stop, t_64 d_stop) {
          t_64 l = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          auto l_p = DinO.range_next_value_pos(d_stop, l, r);
          if(l_p.first != d_stop) return 0;
          t_64 r_p = std::min(r, DinO.range_next_value_pos(d_stop+1, l_p.second, r).second - 1);
          //t_64 j = i + DinO.rank(d_stop, r) - DinO.rank(d_stop,l);
          return OTtoR.count_range_search_2d(0, n_trips - 1, l_p.second+1, r_p+1);
        }
        
        t_64 from_x_to_y_ts(t_64 o_stop, t_64 d_stop, t_64 t1, t_64 t2) {
          t_64 l = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          auto l_p = DinO.range_next_value_pos(d_stop, l, r);
          if(l_p.first != d_stop) return 0;
          t_64 r_p = std::min(r, DinO.range_next_value_pos(d_stop+1, l_p.second, r).second - 1);
          //t_64 j = i + DinO.rank(d_stop, r) - DinO.rank(d_stop,l);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          return OTtoR.count_range_search_2d(i, j, l_p.second+1, r_p+1);
        }

        t_64 from_x_to_y_te(t_64 o_stop, t_64 d_stop, t_64 t1, t_64 t2) {
          t_64 l1 = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 r1 = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          t_64 l1_p = DinO.rank(l1, d_stop);
          t_64 r1_p = DinO.rank(r1+1, d_stop);
          if(l1_p == r1_p) return 0;
          t_64 l = RoutesDO_s1(d_stop) - (d_stop - 1);

          //auto l_p = OinD.range_next_value_pos(o_stop, l, r);
          //if(l_p.first != o_stop) return 0;
          //t_64 r_p = std::min(r, OinD.range_next_value_pos(o_stop+1, l_p.second, r).second - 1);
          //t_64 j = i + DinO.rank(d_stop, r) - DinO.rank(d_stop,l);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          return DTtoR.count_range_search_2d(i, j, l + l1_p+1, l + r1_p);
        }

        struct ONode {
          t_64 l;
          t_64 r;
          t_64 i, j;

          ONode(t_64 _l, t_64 _r, t_64 _i, t_64 _j) {
            l = _l;
            r = _r;
            i = _i;
            j = _j;
          }
          void print_() {
            std::cout << "l: " << l << ", r: " << r << ", i: " << i << ", j: " << j << '\n';
          }
        };

        struct OCompare {
          bool operator() (ONode obj1, ONode obj2) {
            t_64 q1 = obj1.r - obj1.l + 1;
            t_64 q2 = obj2.r - obj2.l + 1;
            if(q1 < q2) return true;
            if(q1 > q2) return false;
            q1 = obj1.j - obj1.i + 1;
            q2 = obj2.j - obj2.i + 1;
            return q1 >= q2; 
          }
        };

        std::vector<t_range> top_k_origins(t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          ONode initial(1, n_trips,1,sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes = RoutesOD_s1(m_stop + 1) - (m_stop + 1) + 1;
            t_64 m_c = OTtoR.count_range_search_2d(0, n_trips-1, 1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_origins(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          ONode initial(1, j-i+1,1,sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes = RoutesOD_s1(m_stop + 1) - (m_stop + 1) + 1;
            t_64 m_c = OTtoR.count_range_search_2d(i, j, 1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          } 
          return res;
        }

        std::vector<t_range> top_k_destinations(t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          ONode initial(1, n_trips,1,sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes = RoutesDO_s1(m_stop + 1) - (m_stop + 1) + 1;
            t_64 m_c = DTtoR.count_range_search_2d(0, n_trips-1, 1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_destinations(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          ONode initial(1, j-i+1,1,sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes = RoutesDO_s1(m_stop + 1) - (m_stop + 1) + 1;
            t_64 m_c = DTtoR.count_range_search_2d(i, j, 1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          } 
          return res;
        }

        std::vector<t_range> top_k_destinations_of_x(t_64 o_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          t_64 q = OTtoR.count_range_search_2d(0,n_trips-1,lb_r+1, rb_r+1);
          ONode initial(1,q, 1, sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes =  std::min(rb_r+1,DinO.range_next_value_pos(m_stop+1, lb_r, rb_r).second);
            t_64 m_c = OTtoR.count_range_search_2d(0, n_trips-1, lb_r+1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_destinations_of_x(t_64 o_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          t_64 q = OTtoR.count_range_search_2d(i,j,lb_r+1, rb_r+1);
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          ONode initial(1,q, 1, sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 m_routes =  std::min(rb_r+1,DinO.range_next_value_pos(m_stop+1, lb_r, rb_r).second);
            t_64 m_c = OTtoR.count_range_search_2d(i, j, lb_r+1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_origins_of_x(t_64 d_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          t_64 q = DTtoR.count_range_search_2d(0,n_trips-1,lb_r+1, rb_r+1);
          ONode initial(1,q, 1, sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 r_prime = RoutesOD_s1(m_stop+1) - (m_stop + 1);
            t_64 r_offset = DinO.rank(r_prime+1, d_stop);
            t_64 m_routes = lb_r + r_offset;
            //t_64 m_routes2 =  std::min(rb_r+1,OinD.range_next_value_pos(m_stop+1, lb_r, rb_r).second);
            t_64 m_c = DTtoR.count_range_search_2d(0, n_trips-1, lb_r+1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_origins_of_x(t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          std::priority_queue<ONode, std::vector<ONode>, OCompare> pq;
          t_64 q = DTtoR.count_range_search_2d(i,j,lb_r+1, rb_r+1);
          ONode initial(1,q, 1, sigma_s);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            ONode top = pq.top();
            pq.pop();
            if(top.i == top.j) {
              res[curr_k++] = {top.r - top.l + 1, top.i};
              continue;
            }
            t_64 m_stop = top.i + (top.j - top.i)/2;
            t_64 l_prime = RoutesOD_s1(m_stop) - (m_stop - 1);
            t_64 r_prime = RoutesOD_s1(m_stop+1) - (m_stop + 1);
            t_64 l_offset = DinO.rank(l_prime, d_stop);
            t_64 r_offset = DinO.rank(r_prime+1, d_stop);
            t_64 m_routes = lb_r + r_offset; 
            t_64 m_c = DTtoR.count_range_search_2d(i, j, lb_r+1, m_routes);
            ONode l_part(top.l, m_c, top.i, m_stop);
            ONode r_part(m_c+1, top.r, m_stop+1, top.j);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        struct RoutesNode {
          sdsl::wm_int<>::node_type node;
          sdsl::range_type range;
          size_type l_route, r_route;

          RoutesNode(sdsl::wm_int<>::node_type _node, sdsl::range_type _range, size_type _l_route, size_type _r_route) {
            node = _node;
            range = _range;
            l_route = _l_route;
            r_route = _r_route;
          }
        };

        struct RoutesCompare {
          bool operator() (RoutesNode &obj1, RoutesNode &obj2) {
            t_64 q1 = sdsl::size(obj1.range);
            t_64 q2 = sdsl::size(obj2.range);
            return q1 <= q2;
            //if(q1 <= q2) return q1 <= q2;
            //if(q1 > q2) return false;
            //q1 = obj1.r_route - obj1.r_route+ 1;
            //q2 = obj2.r_route - obj2.r_route+ 1;
            //return q1 >= q2; 
          }
        };

        std::vector<t_range> top_k_routes2(t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          //std::cout << "n_routes!: " << n_routes << '\n';
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [0..n_trips - 1] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(OTtoR.root(), {0, n_trips - 1}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= 1) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < n_routes) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        //Me da paja cambiar el Node por otro que diga l_route y r_route en vez de l_stop y r_stop
        std::vector<t_range> top_k_routes(t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(0, n_trips - 1, 1, n_routes),n_routes, 1, n_routes);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //if(curr_k <= 25) 
                //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(0, n_trips - 1, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(0, n_trips - 1, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_ts(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(i, j, 1, n_routes),n_routes, 1, n_routes);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_ts2(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(OTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= 1) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < n_routes) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_te(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(DTtoR.count_range_search_2d(i, j, 1, n_routes),n_routes, 1, n_routes);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(DTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(DTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_te2(t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << DTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(DTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(DTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = DTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= 1) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < n_routes) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }


        std::vector<t_range> top_k_routes_starting_x(t_64 o_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(0, n_trips - 1, lb_r + 1, rb_r+1), rb_r - lb_r + 1, lb_r + 1, rb_r + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(0, n_trips - 1, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(0, n_trips - 1, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_starting_x2(t_64 o_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = 1 + RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = 1 + RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(OTtoR.root(), {0, n_trips - 1}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= lb_r) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < rb_r) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_starting_x(t_64 o_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(i, j, lb_r + 1, rb_r+1), rb_r - lb_r + 1, lb_r + 1, rb_r + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_starting_x2(t_64 o_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = 1 + RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = 1 + RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          RoutesNode initial(OTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= lb_r) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < rb_r) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }


        std::vector<t_range> top_k_routes_ending_x(t_64 d_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(DTtoR.count_range_search_2d(0, n_trips - 1, lb_r + 1, rb_r+1), rb_r - lb_r + 1, lb_r + 1, rb_r + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(DTtoR.count_range_search_2d(0, n_trips - 1, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(DTtoR.count_range_search_2d(0, n_trips - 1, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_ending_x2(t_64 d_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = 1 + RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = 1 + RoutesDO_s1(d_stop+1) - (d_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << DTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          RoutesNode initial(DTtoR.root(), {0, n_trips - 1}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(DTtoR.is_leaf(top.node)) {
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = DTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= lb_r) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < rb_r) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_ending_x(t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(DTtoR.count_range_search_2d(i, j, lb_r + 1, rb_r+1), rb_r - lb_r + 1, lb_r + 1, rb_r + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(DTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(DTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_ending_x2(t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = 1 + RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = 1 + RoutesDO_s1(d_stop+1) - (d_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << DTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          RoutesNode initial(DTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(DTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = DTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= lb_r) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < rb_r) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y(t_64 o_stop, t_64 d_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          auto l_p = DinO.range_next_value_pos(d_stop, lb_r, rb_r);
          if(l_p.first != d_stop) return res;
          t_64 r_p = std::min(rb_r, DinO.range_next_value_pos(d_stop+1, l_p.second, rb_r).second - 1);
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(0, n_trips - 1, l_p.second + 1, r_p+1), r_p - l_p.second + 1, l_p.second + 1, r_p + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(0, n_trips - 1, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(0, n_trips - 1, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y2(t_64 o_stop, t_64 d_stop, t_64 k) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          auto l_p = DinO.range_next_value_pos(d_stop, lb_r, rb_r);
          if(l_p.first != d_stop) return res;
          l_p.second++;
          t_64 r_p = 1 + std::min(rb_r, DinO.range_next_value_pos(d_stop+1, l_p.second, rb_r ).second - 1);
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(OTtoR.root(), {0, n_trips - 1}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              //t_64 from = n_transfer_routes[top.l_route - 1];
              //t_64 to = n_transfer_routes[top.l_route];
              //std::cout << "From: " << from << " to: " << to << '\n';
              //std::cout << o_stop << ' ';
              //if(to - from >= 1) {
              //for(t_64 xx = from; xx < to; ++xx) {
              // std::cout << transfers[xx] << ' ';
              //}
              //}
              //std::cout << d_stop << '\n';
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= l_p.second) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < r_p) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y_ts(t_64 o_stop, t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          auto l_p = DinO.range_next_value_pos(d_stop, lb_r, rb_r);
          if(l_p.first != d_stop) return res;
          t_64 r_p = std::min(rb_r, DinO.range_next_value_pos(d_stop+1, l_p.second, rb_r).second - 1);
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(OTtoR.count_range_search_2d(i, j, l_p.second + 1, r_p+1), r_p - l_p.second + 1, l_p.second + 1, r_p + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(OTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(OTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y_ts2(t_64 o_stop, t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          auto l_p = DinO.range_next_value_pos(d_stop, lb_r, rb_r);
          if(l_p.first != d_stop) return res;
          t_64 r_p = 1 + std::min(rb_r, DinO.range_next_value_pos(d_stop+1, l_p.second, rb_r ).second - 1);
          l_p.second++;
          t_64 i = OTids_s1(t1+1) - t1;
          t_64 j = OTids_s1(t2+2) - t2 - 2;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << OTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(OTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(OTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = OTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= l_p.second) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < r_p) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y_te(t_64 o_stop, t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 rb_r = RoutesDO_s1(d_stop+1) - (d_stop + 1);
          auto l_p = OinD.range_next_value_pos(o_stop, lb_r, rb_r);
          if(l_p.first != o_stop) return res;
          t_64 r_p = std::min(rb_r, OinD.range_next_value_pos(o_stop+1, l_p.second, rb_r).second - 1);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          std::priority_queue<Node, std::vector<Node>, Compare> pq;
          Node initial(DTtoR.count_range_search_2d(i, j, l_p.second + 1, r_p+1), r_p - l_p.second + 1, l_p.second + 1, r_p + 1);
          pq.push(initial);
          while(!pq.empty() and curr_k < k) {
            Node top = pq.top();
            pq.pop();
            if(top.len == 1) {
              res[curr_k++] = {top.quant, top.l_stop};
              //std::cout << "top-"<<curr_k << ": " << top.l_stop << ' ' << top.quant << '\n';
              continue;
            }
            t_64 m_route = top.l_stop + (top.r_stop - top.l_stop)/2;
            Node l_part(DTtoR.count_range_search_2d(i, j, top.l_stop, m_route), m_route - top.l_stop + 1, top.l_stop, m_route);
            Node r_part(DTtoR.count_range_search_2d(i, j, m_route+1, top.r_stop), top.r_stop - m_route + 1, m_route+1, top.r_stop);
            pq.push(l_part);
            pq.push(r_part);
          }
          return res;
        }

        std::vector<t_range> top_k_routes_from_x_to_y_te2(t_64 o_stop, t_64 d_stop, t_64 k, t_64 t1, t_64 t2) {
          t_64 curr_k = 0;
          std::vector<t_range> res(k);
          t_64 lb_r = RoutesOD_s1(o_stop) - (o_stop - 1);
          t_64 rb_r = RoutesOD_s1(o_stop+1) - (o_stop + 1);
          if(!sdsl::size({lb_r, rb_r})) return res;
          t_64 l_p = DinO.rank(lb_r, d_stop);
          t_64 r_p = DinO.rank(rb_r+1, d_stop);
          if(l_p == r_p) return res;
          t_64 l = RoutesDO_s1(d_stop) - (d_stop - 1);
          t_64 i = DTids_s1(t1+1) - t1;
          t_64 j = DTids_s1(t2+2) - t2 - 2;
          l_p = l + l_p + 1;
          r_p = l + r_p;
          t_64 rnk;
          std::array<sdsl::range_type,2> child_ranges;
          auto max_r = (1ULL << DTtoR.max_level) - 1;
          std::priority_queue<RoutesNode, std::vector<RoutesNode>, RoutesCompare> pq;
          //Se inicia con la raiz del WT, en el rango temporal [i..j] y con el alfabeto interno de [0..max_r]
          RoutesNode initial(DTtoR.root(), {i, j}, 0, max_r);
          pq.emplace(initial);
          while(!pq.empty() and curr_k < k) {
            RoutesNode top = pq.top();
            pq.pop();
            if(DTtoR.is_leaf(top.node)) {
              //std::cout <<"top-"<< curr_k+1 << ": " << top.l_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << '\n';
              res[curr_k++] = {sdsl::size(top.range), top.l_route};
              continue;
            }
            t_64 m_route = top.l_route + (top.r_route - top.l_route)/2;
            auto child = DTtoR.my_expand(top.node, top.range, child_ranges[0], child_ranges[1], rnk);
            //std::cout << top.l_route << ' ' << m_route << ' ' << top.r_route << ' ' << sdsl::size(top.range) << ' ';
            //std::cout << sdsl::empty(std::get<0>(child_ranges)) << ' ' << sdsl::empty(std::get<1>(child_ranges)) << '\n';
            if(!sdsl::empty(std::get<0>(child_ranges)) and m_route >= l_p) {
              RoutesNode l_node(std::get<0>(child), std::get<0>(child_ranges), top.l_route, m_route);
              pq.emplace(l_node); 
            }
            if(!sdsl::empty(std::get<1>(child_ranges)) and m_route < r_p) {
              RoutesNode r_node(std::get<1>(child), std::get<1>(child_ranges), m_route + 1, top.r_route);
              pq.emplace(r_node); 
            }
          }
          return res;
        }



        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, std::string name="")const {
          //Create a node and store the different elements of our structure in that node
          sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
          size_type written_bytes = 0;
          written_bytes += sdsl::write_member(n_routes, out, child, "n_routes");
          written_bytes += sdsl::write_member(n_trips, out, child, "n_trips");
          written_bytes += sdsl::write_member(sigma_s, out, child, "sigma_s");
          written_bytes += sdsl::write_member(sigma_t, out, child, "sigma_t");
          written_bytes += sdsl::write_member(min_timestamp, out, child, "min_timestamp");

          written_bytes += sdsl::write_member(n_transfers, out, child, "n_transfers");
          written_bytes += n_transfer_routes.serialize(out, child, "n_transfer_routes");
          written_bytes += transfers.serialize(out, child, "transfers");

          written_bytes += RoutesOD.serialize(out, child, "RoutesOD");
          written_bytes += RoutesOD_s1.serialize(out, child, "RoutesOD_s1");
          written_bytes += DinO.serialize(out, child, "DinO");
          written_bytes += OTids.serialize(out, child, "OTids");
          written_bytes += OTids_s1.serialize(out, child, "OTids_s1");
          written_bytes += OTtoR.serialize(out, child, "OTtoR");


          written_bytes += RoutesDO.serialize(out, child, "RoutesDO");
          written_bytes += RoutesDO_s1.serialize(out, child, "RoutesDO_s1");
          written_bytes += OinD.serialize(out, child, "OinD");
          written_bytes += DTids.serialize(out, child, "DTids");
          written_bytes += DTids_s1.serialize(out, child, "DTids_s1");
          written_bytes += DTtoR.serialize(out, child, "DTtoR");

          sdsl::structure_tree::add_size(child, written_bytes);
          return written_bytes;
        }

        void load(std::istream& in) {
          sdsl::read_member(n_routes, in);
          sdsl::read_member(n_trips, in);
          sdsl::read_member(sigma_s, in);
          sdsl::read_member(sigma_t, in);
          sdsl::read_member(min_timestamp, in);
          time_delta = min_timestamp / time_interval;

          sdsl::read_member(n_transfers, in);
          n_transfer_routes.load(in);
          transfers.load(in);

          RoutesOD.load(in);
          RoutesOD_s1.load(in, &RoutesOD);
          DinO.load(in);
          OTids.load(in);
          OTids_s1.load(in, &OTids);
          OTtoR.load(in);

          RoutesDO.load(in);
          RoutesDO_s1.load(in, &RoutesDO);
          OinD.load(in);
          DTids.load(in);
          DTids_s1.load(in, &DTids);
          DTtoR.load(in);
        }

      protected:
        struct Node {
          t_64 quant;
          t_64 len;
          t_64 l_stop, r_stop;

          Node(t_64 _quant, t_64 _len, t_64 _l_stop, t_64 _r_stop) {
            quant = _quant;
            len = _len;
            l_stop = _l_stop;
            r_stop = _r_stop;
          }

          void print() {
            std::cout << quant << ' ' << len << " | (" << l_stop << ',' << r_stop << ")\n";
          }
        };

        struct Compare {
          bool operator() (Node obj1, Node obj2) {
            if(obj1.quant < obj2.quant) return true;
            if(obj1.quant > obj2.quant) return false;
            return obj1.len >= obj2.len;
          }
        };

        void copy(const rct& o) {
          n_routes = o.n_routes;
          n_trips = o.n_trips;
          sigma_s = o.sigma_s;
          sigma_t = o.sigma_t;
          min_timestamp = o.min_timestamp;
          time_delta = o.time_delta;

          n_transfers = o.n_transfers;
          n_transfer_routes = o.n_transfer_routes;
          transfers = o.transfers;

          RoutesOD = o.RoutesOD;
          RoutesOD_s1 = o.RoutesOD_s1;
          RoutesOD_s1.set_vector(&RoutesOD);
          DinO = o.DinO;
          OTids = o.OTids;
          OTids_s1 = o.OTids_s1;
          OTids_s1.set_vector(&OTids);
          OTtoR = o.OTtoR;

          RoutesDO = o.RoutesDO;
          RoutesDO_s1 = o.RoutesDO_s1;
          RoutesDO_s1.set_vector(&RoutesDO);
          OinD = o.OinD;
          DTids = o.DTids;
          DTids_s1 = o.DTids_s1;
          DTids_s1.set_vector(&DTids);
          DTtoR = o.DTtoR;
        }
    };
}
