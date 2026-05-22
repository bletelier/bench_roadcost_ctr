/* sdsl - succinct data structures library
    Copyright (C) 2024-Present Benjamin Letelier

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see http://www.gnu.org/licenses/ .
*/
/*! \file csa_ctr.hpp
    \brief csa_ctr.hpp contains an implementation of the compressed suffix array for CTR, based on csa_sada.hpp by Simon Gog
                       and following the description of the original paper "A compact representation of trips over networks 
                       built on self-indexes" by Brisaboa et al. (Information Systems 2018).
    \author Benjamin Letelier
*/
#ifndef CSA_CTR_HPP
#define CSA_CTR_HPP

#include "sdsl/int_vector.hpp"
#include "sdsl/suffix_trees.hpp"
#include <string>
#include <iostream>
#include <fstream>

namespace ct {
  template <uint32_t psi_sampling = 32>
  class csa_ctr {
    public:
      typedef uint64_t                      size_type;
      typedef uint64_t                      t_64;
      typedef sdsl::int_vector<64>          t_64v;
      typedef sdsl::int_vector<>            t_iv;
      typedef sdsl::int_vector<8>           t_1v;
      typedef sdsl::enc_vector<
        sdsl::coder::elias_delta,
        psi_sampling,0>                     t_ev;
      typedef sdsl::bit_vector              t_bv;
      typedef typename t_bv::rank_1_type    t_rank1;
      typedef typename t_bv::select_1_type  t_select1;
      typedef std::string                   t_str;
      typedef std::pair<t_64, t_64>         t_range;
      typedef std::pair<t_range, t_range>   t_double_range;
    protected:
      t_ev        psi;
      t_bv        D;
      t_rank1     D_rank;
      t_select1   D_select;
      t_64        terminator_value; //# of $ in T
      t_64        sigma;       //sigma [0..sigma-1] to replace V, 0 = $ and the rest are stops
      size_type   text_size;   //size of the text
      t_range     not_found;   //value that will be returned if a bs doesnt found what was searching, its not stored just calculated.

      void copy(const csa_ctr& o)
      {
        psi = o.psi;
        sigma = o.sigma;
        text_size = o.text_size;
        terminator_value = o.terminator_value;
        D = o.D;
        D_rank = o.D_rank;
        D_rank.set_vector(&D);
        D_select = o.D_select;
        D_select.set_vector(&D);
      }
    public:
      const t_ev &c_psi = psi;
      const t_64 &c_text_size = text_size;
      const t_64 &c_sigma = sigma;
      const t_64 &c_terminator_value = terminator_value;
      const t_rank1 &c_D_rank = D_rank;
      const t_select1 &c_D_select = D_select;
      const t_bv &c_D = D;

      csa_ctr& operator=(const csa_ctr& o)
      {
        if (this != &o) {
          copy(o);
        }
        return *this;
      }

      csa_ctr() {};

      csa_ctr(t_64v &text, t_iv &icode) {

        assert((t_64) icode.size() == (t_64) text.size());

        text_size = text.size();

        //std::cout << text << '\n'; 
        terminator_value = 0;
        t_64 ans = 0;
        for(t_64 i = 0; i < text_size; ++i) {
          if(text[i] == 0) {
            terminator_value++;
            if(text[i-1] == 1100) ans++;
          }
        }
        t_64 max_stop = 0;
        std::cout << "res: " << ans << '\n';
        for(t_64 i = 0, lex = 1; i < text_size-1; ++i) {
          if(text[i] == 0) {
            text[i] = lex++;
          }
          else {
            max_stop = std::max(max_stop, text[i]);
            text[i] += terminator_value;
          }
        }
        std::cout << max_stop << " max stop\n";
        t_64v sa;
        //calcular sa
        sdsl::qsufsort::construct_sa(sa, text);
        
        //crear bitvector D
        t_bv D_(text_size + 1, 0);
        t_64 actual = terminator_value;
        t_64 latest = actual;
        D_[0] = 1;
        D_[text_size] = 1;
        t_64 distinct_chars = 1;
        t_64v id_to_sa(text_size);
        id_to_sa[sa[0]] = 0;
        std::priority_queue<t_64, std::vector<t_64>, std::greater<t_64>> chars;
        chars.push(actual);
        for(size_type i = 1; i < text_size; ++i) {          
          actual = text[sa[i]];
          id_to_sa[sa[i]] = i;
          if (actual > terminator_value and actual != latest) {
            D_[i] = 1;
            chars.push(actual);
            distinct_chars++;
          }
          latest = actual;
        }
        D = t_bv(D_);
        D_rank = t_rank1(&D);
        D_select = t_select1(&D);
        t_64 i = 0;
        t_64v V = t_64v(distinct_chars); 
        while(!chars.empty()) {
          V[i++] = chars.top();
          chars.pop();
        }
        t_64v psi_ (text_size);
        t_iv icode_ (text_size);
        for(t_64 first_stop_in_trip = 0, actual_stop_in_trip = 0; actual_stop_in_trip < text_size; ++actual_stop_in_trip) {
          //este paso hace el arreglo ciclico entre viajes
          //si encuentro un terminador en el texto, hago que se cierre el ciclo yendo al inicio de la trayectoria (first_stop_in_trip)
          t_64 actual_stop_mapped = id_to_sa[actual_stop_in_trip];
          if(text[actual_stop_in_trip] <= terminator_value) {
            psi_[actual_stop_mapped] = id_to_sa[first_stop_in_trip];
            first_stop_in_trip = actual_stop_in_trip + 1;
          }
          else {
            psi_[actual_stop_mapped] = id_to_sa[actual_stop_in_trip + 1];
          }
          icode_[actual_stop_mapped] = icode[actual_stop_in_trip];
        }
        psi = t_ev(psi_);
        sigma = distinct_chars;
        icode = icode_;
        not_found = {text_size, text_size};
      }

      //ignorar, la tengo pa probar pero se usará la funcion backward_search
      t_range range_starting_with(t_64 initial_stop) {
        if(initial_stop >= sigma)
          return not_found;
        //hay que realizar dos BS en el rango psi[1..terminator_value-1], una buscando
        //el lower y upper bound, la respuesta es l-u+1.
        //y ver que valor hay con rank_1(B[mid]) (como initial stop va entre [1..sigma-1])
        t_64 l = 1, r = terminator_value - 1;
        t_64 lower_bound = text_size; //si esto ocurre significa que no encontró el valor buscado
        while(l <= r) {
          t_64 mid = l + ((r - l)/2);
          t_64 next_pos = psi[mid];
          t_64 rank_val = D_rank(next_pos) - (1 - D[next_pos]); //cuidado ya que rank_1(p) no incluye si D[p] == 1
          if(rank_val > initial_stop) {
            r = mid - 1;
          }
          else if(rank_val < initial_stop){
            l = mid + 1;
          }
          else {
            r = mid - 1;
            lower_bound = mid;
          }
        }
        if(lower_bound == text_size) return not_found; 

        l = lower_bound, r = terminator_value - 1;
        t_64 upper_bound = text_size; //no debería ocurrir, debería ser como mínimo igual a lower_bound
        while(l <= r) {
          t_64 mid = l + ((r - l)/2);
          t_64 next_pos = psi[mid];
          //cuidado, ya que si D[next_pos] == 1, el rank dará el valor, pero si es 0 dará el valor + 1 
          //lo que implica restarle 1, no encontré otra forma sin tener que acceder a D.
          t_64 rank_val = D_rank(next_pos) - (1 - D[next_pos]);
          if(rank_val > initial_stop) {
            r = mid - 1;
          }
          else if(rank_val < initial_stop){
            l = mid + 1;
          }
          else {
            l = mid + 1;
            upper_bound = mid;
          }
        }
        return {lower_bound, upper_bound}; 
      }

      //ignorar, la tengo pa probar pero se usará la funcion backward_search
      t_range range_ending_with(t_64 ending_stop) {
        if(ending_stop >= sigma)
          return not_found; 
        //hay que realizar dos BS en el rango psi[1..terminator_value-1], una buscando
        //el lower y upper bound, la respuesta es l-u+1.
        //y ver que valor hay con rank_1(B[mid]) (como initial stop va entre [1..sigma-1])
        t_64 l = D_select(ending_stop + 1), r = D_select(ending_stop + 2) - 1;
        //Notar que si existe un viaje que termine con ending_stop, será el primero en su rango en el SA
        //debido a que $ es el menor lexicografico, por lo que debe ir primero en el SA.
        t_64 lower_bound = D_rank(psi[l]) - 1 == 0 ? l : text_size; 
        if(lower_bound == text_size) return not_found; 

        t_64 upper_bound = text_size; //no debería ocurrir, debería ser como mínimo igual a lower_bound
        while(l <= r) {
          t_64 mid = l + ((r - l)/2);
          t_64 next_pos = psi[mid];
          //cuidado, ya que si D[next_pos] == 1, el rank dará el valor, pero si es 0 dará el valor + 1 
          //lo que implica restarle 1, no encontré otra forma sin tener que acceder a D.
          t_64 rank_val = D_rank(next_pos) - (1 - D[next_pos]);
          if(rank_val > 0) {
            r = mid - 1;
          }
          else if(rank_val < 0){
            l = mid + 1;
          }
          else {
            l = mid + 1;
            upper_bound = mid;
          }
        }
        return {lower_bound, upper_bound}; 
      }
      
      //ignorar, la tengo pa probar pero se usará la funcion backward_search
      t_range range_starting_ending_with(t_64 initial_stop, t_64 ending_stop) {
        if(initial_stop >= sigma)
          return not_found;
        
        t_range ending_range = range_ending_with(ending_stop);
        if(ending_range.first == text_size) 
          return not_found;

        t_64 L = ending_range.first, R = ending_range.second;
        t_64 l = L, r = R;
        t_64 lower_bound = text_size;
        while(l <= r) {
          t_64 mid = l + ((r - l)/2);
          t_64 next_pos = psi[psi[mid]];
          t_64 rank_val = D_rank(next_pos) - (1 - D[next_pos]);
          if(rank_val > initial_stop) {
            r = mid - 1;
          }
          else if(rank_val < initial_stop){
            l = mid + 1;
          }
          else {
            r = mid - 1;
            lower_bound = mid; 
          }
        }
        if(lower_bound == text_size) return not_found;

        l = lower_bound, r = R;
        t_64 upper_bound = text_size; 
        while(l <= r) {
          t_64 mid = l + ((r - l)/2);
          t_64 next_pos = psi[psi[mid]];
          t_64 rank_val = D_rank(next_pos) - (1 - D[next_pos]);
          if(rank_val > initial_stop) {
            r = mid - 1;
          }
          else if(rank_val < initial_stop){
            l = mid + 1;
          }
          else {
            l = mid + 1;
            upper_bound = mid;
          }
        }
        //recordar que el rango retornado es con respecto al ending_stop
        //esto es debido que el rango que se encuentra con respecto al initial_stop
        //se puede obtener con {psi[psi[lower_bound]], psi[psi[upper_bound]]}
        //ya que buscamos el patrón Y$X (ending_stop$initial_stop)
        //y como psi es ciclico entre viajes, para ir de Y a $ usamos psi[Y]
        //y para ir de $ a X, usamos psi[$] (psi[psi[Y]]).
        return {lower_bound, upper_bound};
      }
     
      t_range range_contains(t_64 stop) {
        if(stop >= sigma) return not_found; 
        t_64 l = D_select(stop + 1), r = D_select(stop + 2) - 1;
        return {l, r}; 
      }

      //en el paper dicen que ocupan esto, creo que simplifica muchisimo cualquier consulta
      //y permite crear más consultas como transbordos, pero no las crearon asi que yo tampoco
      t_range backward_search(t_64v &pattern) {
        t_64 pattern_size = (t_64) pattern.size();
        t_64 last = pattern_size - 1;
        t_64 stop = pattern[last];
        //std::cout << stop << ' ' << sigma << '\n';
        if(stop >= sigma)
          return not_found;
        //Esto es equivalente a encontrar {C[P[m]] + 1, C[P[m]+1]} 
        t_64 lb = stop == 0 ? 1 : D_select(stop + 1), ub = D_select(stop + 2) - 1;
        
        //std::cout << "bef: " << lb << ' ' << ub << ' ' << ub - lb << '\n';
        //cuidado con el overflow siguiendo el algoritmo, t_64 llega a 0 y luego a número gigante
        //por eso lo hacemos como offset en vez de como indice directo a P (el algoritmo del libro de Navarro)
        for(t_64 offset = 1; offset <= last; ++offset) {
          stop = pattern[last - offset];
          if(stop >= sigma)
            return not_found;
         
          t_64 L = stop == 0 ? 1 : D_select(stop + 1), R = D_select(stop + 2) - 1;
          t_64 l_i = L, r_i = R;
          t_64 o_lb = text_size;
          //lower_bound search -> buscamos el mínimo m en Psi[l_i...r_i] tq Psi[m] >= lb
          while(l_i <= r_i) {
            t_64 m = l_i + (r_i - l_i)/2;
            t_64 psi_m = psi[m];
            if(psi_m < lb) {
              l_i = m + 1;
            }
            else {
              r_i = m - 1;
              o_lb = m;
            }
          }
          if(o_lb == text_size) return not_found;

          //notar que empezamos la BS desde 0 en el rango L..R en vez de o_lb..R
          //esto se debe a que buscamos otro valor diferente con otra "modalidad de búsqueda"
          //por lo que no nos sirve reutilizar el lower_bound encontrado antes como en un BS de lb y ub normal
          l_i = L, r_i = R;
          //std::cout << "during: " << o_lb << ' ' << ub << ' ' << ub - lb << '\n';
          t_64 o_ub = o_lb-1;
          //upper_bound search -> buscamos el máximo m en Psi[l_i...r_i] tq Psi[m] <= rb
          while(l_i <= r_i) {
            
            t_64 m = l_i + (r_i - l_i)/2;
            t_64 psi_m = psi[m];
            if(psi_m > ub) {
              r_i = m - 1;
            }
            else {
              l_i = m+1;
              o_ub = m;
            }   
          } 
          lb = o_lb;
          ub = o_ub;
          //std::cout << "bef failing: " << lb << ' ' << ub << ' ' << ub - lb << '\n';
          if(lb > ub) return not_found;
          //std::cout << "inside: " << lb << ' ' << ub << ' ' << ub - lb << '\n';
        }
        return {lb, ub};
      }

      //con insertion_rank
      t_64 backward_search_ir(t_64v &pattern) {
        t_64 pattern_size = (t_64) pattern.size();
        t_64 last = pattern_size - 1;
        t_64 stop = pattern[last];
        //std::cout << stop << ' ' << sigma << '\n';
        if(stop >= sigma)
          return c_text_size;
        //Esto es equivalente a encontrar {C[P[m]] + 1, C[P[m]+1]} 
        t_64 ub = D_select(stop + 2) - 1;
        
        //std::cout << "INIT: " << stop << "->" << lb << ',' << ub << '\n';
        //std::cout << "bef: " << lb << ' ' << ub << ' ' << ub - lb << '\n';
        //cuidado con el overflow siguiendo el algoritmo, t_64 llega a 0 y luego a número gigante
        //por eso lo hacemos como offset en vez de como indice directo a P (el algoritmo del libro de Navarro)
        for(t_64 offset = 1; offset <= last; ++offset) {
          stop = pattern[last - offset];
          if(stop >= sigma)
            return c_text_size;
         
          t_64 L = stop == 0 ? 1 : D_select(stop + 1), R = D_select(stop + 2) - 1;
          t_64 l_i = L, r_i = R;
          //std::cout << "INT: " << stop << "->" << L << ',' << R << '\n';
          t_64 o_lb = L-1;
          //lower_bound search -> buscamos el mínimo m en Psi[l_i...r_i] tq Psi[m] >= lb
          while(l_i <= r_i) {
            t_64 m = l_i + (r_i - l_i)/2;
            t_64 psi_m = psi[m];
            //std::cout << "INSIDE: " << stop << "->" << m << ',' << psi[m] << ' ' <<ub << '\n';
            if(psi_m <= ub) {
              l_i = m + 1;
              o_lb = m;
            }
            else {
              r_i = m - 1;
            }
          }
          
          ub = o_lb;
        }
        return ub;
      }



      size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, std::string name="")const
      {
        //Create a node and store the different elements of our structure in that node
        sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
        size_type written_bytes = 0;
        
        written_bytes += psi.serialize(out,child,"psi");
        written_bytes += D.serialize(out,child,"D");
        written_bytes += D_rank.serialize(out, child, "D_rank");
        written_bytes += D_select.serialize(out, child, "D_select");
        written_bytes += sdsl::write_member(terminator_value, out, child, "terminator_value"); //indica la cantid de $ en T
        written_bytes += sdsl::write_member(sigma, out, child, "sigma"); //indica la cantid de $ en T
        written_bytes += sdsl::write_member(text_size, out, child, "text_size"); //indica la cantid de $ en T

        return written_bytes;
      }
      void load(std::istream& in) {
        psi.load(in);
        D.load(in);
        D_rank.load(in, &D);
        D_select.load(in, &D);
        sdsl::read_member(terminator_value, in);
        sdsl::read_member(sigma, in);
        sdsl::read_member(text_size, in);
        not_found = {text_size, text_size};
      }
  };
}

#endif //CSA_CTR_HPP
