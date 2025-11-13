/*
 * sig_json_list.cpp
 *
 * Created on: Sep 09, 2021
 * Author: R5484
 */

#include "sig_json_list.h"
#include <iostream>

namespace SIG {

void sig_j_ls::add(SIG::sig_i& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_i;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sig_ui& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_ui;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sig_ui64& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_ui64;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(int& v, const std::string& pn){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_none;
    e.std_t_m = std_int;
    e.disp_hex = false;
    e.pn = pn;
    ls.push_back(e);
}

void sig_j_ls::add(unsigned int& v, const std::string& pn){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_none;
    e.std_t_m = std_unsigned_int;
    e.disp_hex = false;
    e.pn = pn;
    ls.push_back(e);
}

void sig_j_ls::add(std::string& v, const std::string& pn){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_none;
    e.std_t_m = std_string;
    e.disp_hex = false;
    e.pn = pn;
    ls.push_back(e);
}

void sig_j_ls::add(bool& v, const std::string& pn){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_none;
    e.std_t_m = std_bool;
    e.disp_hex = false;
    e.pn = pn;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sig_b& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_b;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sig_c& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_c;
    e.disp_hex = false;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sig_f& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sig_f;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_i& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_i;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_ui& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_ui;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_ui64& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_ui64;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_b& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_b;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_f& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_f;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sa_c& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sa_c;
    e.disp_hex = false;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sb_i& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sb_i;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sb_b& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sb_b;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sb_c& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sb_c;
    e.disp_hex = false;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sb_f& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sb_f;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sc_i& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sc_i;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sc_b& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sc_b;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sc_c& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sc_c;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

void sig_j_ls::add(SIG::sc_f& v, const bool& disp_hex){
    sig_j_elem e;
    e.ptr = (void*)&v;
    e.sig_t_m = sig_sc_f;
    e.disp_hex = disp_hex;
    e.pn = v.par().name.node;
    ls.push_back(e);
}

template<class T>
void sig_j_ls::_load(SIG::sig<T>& v, nlohmann::json& j){
    std::string n = v.par().name.node;
    nlohmann::json::iterator it = j.find(n);
    if (it != j.end()){
        if (typeid(T) == typeid(bool)){
            itpp::bvec s = it->get<std::string>();
            it_assert(s.size()==1, v.par().name.node + " size exceeds");
            v.v = (bool) s(0);
        }
        else {
            itpp::Vec<T> s = it->get<std::string>();
            it_assert(s.size()==1, v.par().name.node + " size exceeds");
            v.v = s(0);
        }
    }
    else {
        it_warning("cannot find " + n);
    }
}

template<class T>
void sig_j_ls::_load(T &v, const std::string& pn, nlohmann::json& j){
    std::string v_n = pn;
    nlohmann::json::iterator it = j.find(v_n);
    if (it != j.end()){
        if (typeid(T) == typeid(bool)){
            itpp::bvec s = it->get<std::string>();
            it_assert(s.size()==1, v_n + " size exceeds");
            v = (bool) s(0);
        }
        else if (typeid(T) == typeid(unsigned int)){
            itpp::ivec s = it->get<std::string>();
            it_assert(s.size()==1, v_n + " size exceeds");
            v = s(0);
        }
        else{
            itpp::Vec<T> s = it->get<std::string>();
            it_assert(s.size()==1, v_n + " size exceeds");
            v = s(0);
        }
    }
    else {
        it_warning("cannot find " + v_n);
    }
}

template<>
void sig_j_ls::_load(std::string& v, const std::string& pn, nlohmann::json& j){
    std::string v_n = pn;
    nlohmann::json::iterator it = j.find(v_n);
    if (it != j.end()){
        v = it->get<std::string>();
    }
    else {
        it_warning("cannot find " + v_n);
    }
}

template void sig_j_ls::_load(bool& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_load(int& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_load(unsigned int& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_load(std::string& v, const std::string& pn, nlohmann::json& j);

template void sig_j_ls::_load(SIG::sig<bool>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sig<int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sig<double>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sig<std::complex<double>>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sig<unsigned int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sig<uint64_t>& v, nlohmann::json& j);


template <class T>
void sig_j_ls::_load(SIG::sa<T>& v, nlohmann::json& j){
    std::string v_n = v.par().name.node;
    nlohmann::json::iterator it = j.find(v_n);
    if (it != j.end()){
        if (typeid(T) == typeid(bool)){
            itpp::bvec s = it->get<std::string>();
            for (int i = 0; i < s.size(); i++){
                v.v(i) = (bool) s(i);
            }
        }
        else {
            itpp::Vec<T> s = it->get<std::string>();
            for (int i = 0; i < s.size(); i++){
                v.v(i) = s(i);
            }
        }
    }
    else {
        it_warning("cannot find " + v_n);
    }
}


template void sig_j_ls::_load(SIG::sa<bool>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sa<int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sa<double>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sa<std::complex<double>>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sa<unsigned int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sa<uint64_t>& v, nlohmann::json& j);

template <class T>
void sig_j_ls::_load(SIG::sb<T>& v, nlohmann::json& j){
    std::string v_n = v.par().name.node;
    nlohmann::json::iterator it = j.find(v_n);
    if (it != j.end()){
        if (typeid(T) == typeid(bool)){
            itpp::bmat s = it->get<std::string>();
            for (int r = 0; r < s.rows(); r++){
                for (int c = 0; c < s.cols(); c++){
                    v.v(r, c) = (bool) s(r, c);
                }
            }
        }
        else {
            itpp::Mat<T> s = it->get<std::string>();
            for (int r = 0; r < s.rows(); r++){
                for (int c = 0; c < s.cols(); c++){
                    v.v(r, c) = s(r, c);
                }
            }
        }
    }
    else {
        it_warning("cannot find " + v_n);
    }
}

template void sig_j_ls::_load(SIG::sb<bool>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sb<int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sb<double>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sb<std::complex<double>>& v, nlohmann::json& j);

template <class T>
void sig_j_ls::_load(SIG::sc<T>& v, nlohmann::json& j){
    std::string v_n = v.par().name.node;
    auto it = j.find(v_n);
    if (it != j.end()){
        it_warning("load for sc not implemented: " + v_n);
    } else {
        it_warning("cannot find " + v_n);
    }
}

template void sig_j_ls::_load(SIG::sc<bool>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sc<int>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sc<double>& v, nlohmann::json& j);
template void sig_j_ls::_load(SIG::sc<std::complex<double>>& v, nlohmann::json& j);

template <class T>
void sig_j_ls::_show(SIG::sig<T>& v, nlohmann::json& j, const bool& disp_hex){
    std::string v_n = v.par().name.node;
    std::ostringstream o;
    if (disp_hex){
        o << std::hex;
    }
    else{
        o << std::dec;
    }
    o << v.v.v;
    j[v_n] = o.str();
}

template void sig_j_ls::_show(SIG::sig<bool>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sig<int>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sig<double>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sig<std::complex<double>>& v, nlohmann::json& j, const bool& disp_hex);



template<class T>
void sig_j_ls::_show(SIG::sa<T>& v, nlohmann::json& j, const bool& disp_hex){
    std::string v_n = v.par().name.node;
    std::ostringstream o;
    if (disp_hex){
        o << std::hex;
    }
    else{
        o << std::dec;
    }
    for (int i = 0; i < v.v.size()-1; i++){
        o << v.v(i).v << ", ";
    }
    o << v.v(v.v.size()-1).v;
    j[v_n] = o.str();
}

template void sig_j_ls::_show(SIG::sa<bool>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sa<int>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sa<double>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sa<std::complex<double>>& v, nlohmann::json& j, const bool& disp_hex);

template<class T>
void sig_j_ls::_show(T& v, const std::string& pn, nlohmann::json& j){
    std::string v_n = pn;
    std::ostringstream o;

    o << std::dec;
    o << v;
    j[v_n] = o.str();
}

template void sig_j_ls::_show(bool& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_show(int& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_show(unsigned int& v, const std::string& pn, nlohmann::json& j);
template void sig_j_ls::_show(std::string& v, const std::string& pn, nlohmann::json& j);

template <class T>
void sig_j_ls::_show(SIG::sb<T>& v, nlohmann::json& j, const bool& disp_hex){
    std::string v_n = v.par().name.node;
    std::ostringstream o;
    if (disp_hex){
        o << std::hex;
    }
    else{
        o << std::dec;
    }
    for (int r = 0; r < v.v.rows(); r++){
        for (int c = 0; c < v.v.cols()-1; c++){
            o << v.v(r, c).v << ", ";
        }
        o << v.v(r, v.v.cols()-1).v<<";";
    }
    o << v.v(v.v.rows()-1, v.v.cols()-1).v;
    j[v_n] = o.str();
}

template void sig_j_ls::_show(SIG::sb<bool>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sb<int>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sb<double>& v, nlohmann::json& j, const bool& disp_hex);
template void sig_j_ls::_show(SIG::sb<std::complex<double>>& v, nlohmann::json& j, const bool& disp_hex);

std::string get_last(std::string s, const std::string& c = "."){
    return s.substr(s.find_last_of(c) + 1);
}
std::string get_first(std::string s, const std::string& c = "."){
    return s.substr(0, s.find_first_of(c));
}

std::string sig_j_ls::_find_ignore_mid_name(const std::string& pn_in){
    std::string o = "nan";

    for (auto& a : ls){
        std::string first_name = get_first(a.pn);
        std::string last_word = get_last(a.pn);
        std::string in_first_name = get_first(pn_in);
        std::string in_last_word = get_last(pn_in);
        if (first_name == in_first_name && last_word == in_last_word){
            o = a.pn;
        }
    }
    return o;
}

void sig_j_ls::loadj(nlohmann::json& j_in, const load_opt_t& load_opt){
    nlohmann::json j;

    if (load_opt == load_opt_t::load_opt_precise){
        j = j_in;
    }
    else if (load_opt == load_opt_t::load_opt_ignore_mid){
        for (auto it = j_in.begin(); it != j_in.end(); ++it){
            std::string pn = it.key();
            std::string key = _find_ignore_mid_name(pn);
            if (key != "nan"){
                j[_find_ignore_mid_name(pn)] = *it;
            }
        }
    }
    else{
        j = j_in;
    }

    for (auto& a : ls){
        if (a.sig_t_m != sig_none){
            switch (a.sig_t_m){
                case sig_sig_i:
                    _load(*(SIG::sig_i*)a.ptr, j);
                    break;
                case sig_sig_b:
                    _load(*(SIG::sig_b*)a.ptr, j);
                    break;
                case sig_sig_c:
                    _load(*(SIG::sig_c*)a.ptr, j);
                    break;
                case sig_sig_f:
                    _load(*(SIG::sig_f*)a.ptr, j);
                    break;
                case sig_sa_i:
                    _load(*(SIG::sa_i*)a.ptr, j);
                    break;
                case sig_sa_b:
                    _load(*(SIG::sa_b*)a.ptr, j);
                    break;
                case sig_sa_c:
                    _load(*(SIG::sa_c*)a.ptr, j);
                    break;
                case sig_sa_f:
                    _load(*(SIG::sa_f*)a.ptr, j);
                    break;
                case sig_sb_i:
                    _load(*(SIG::sb_i*)a.ptr, j);
                    break;
                case sig_sb_b:
                    _load(*(SIG::sb_b*)a.ptr, j);
                    break;
                case sig_sb_c:
                    _load(*(SIG::sb_c*)a.ptr, j);
                    break;
                case sig_sb_f:
                    _load(*(SIG::sb_f*)a.ptr, j);
                    break;
                default:
                    break;
            }
        }
        else{
            switch (a.std_t_m){
                case std_int:
                    _load(*(int*)a.ptr, a.pn, j);
                    break;
                case std_unsigned_int:
                    _load(*(unsigned int*)a.ptr, a.pn, j);
                    break;
                case std_string:
                    _load(*(std::string*)a.ptr, a.pn, j);
                    break;
                case std_bool:
                    _load(*(bool*)a.ptr, a.pn, j);
                    break;
                default:
                    break;
            }
        }
    }
}

void sig_j_ls::showj(nlohmann::json& j){
    for (auto& a : ls){
        if (a.sig_t_m != sig_none){
            switch (a.sig_t_m){
                case sig_sig_i:
                    _show(*(SIG::sig_i*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sig_b:
                    _show(*(SIG::sig_b*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sig_c:
                    _show(*(SIG::sig_c*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sig_f:
                    _show(*(SIG::sig_f*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sa_i:
                    _show(*(SIG::sa_i*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sa_b:
                    _show(*(SIG::sa_b*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sa_c:
                    _show(*(SIG::sa_c*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sa_f:
                    _show(*(SIG::sa_f*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sb_i:
                    _show(*(SIG::sb_i*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sb_b:
                    _show(*(SIG::sb_b*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sb_c:
                    _show(*(SIG::sb_c*)a.ptr, j, a.disp_hex);
                    break;
                case sig_sb_f:
                    _show(*(SIG::sb_f*)a.ptr, j, a.disp_hex);
                    break;
                default:
                    break;
            }
        }
        else{
            switch (a.std_t_m){
                case std_int:
                    _show(*(int*)a.ptr, a.pn, j);
                    break;
                case std_unsigned_int:
                    _show(*(unsigned int*)a.ptr, a.pn, j);
                    break;
                case std_string:
                    _show(*(std::string*)a.ptr, a.pn, j);
                    break;
                case std_bool:
                    _show(*(bool*)a.ptr, a.pn, j);
                    break;
                default:
                    break;
            }
        }
    }
}

void sig_j_ls::add(sl_iot io, SIG::sig_list& sl){
    for (auto& v : sl.get(io)){
        std::visit([this](auto& arg){
            this->add(*arg._pt);
        }, *v);
    }
}

void sig_j_ls::add(std::vector<sl_iot> io_l, SIG::sig_list& l){
    for (auto& io : io_l){
        add(io, l);
    }
}

} // namespace SIG
