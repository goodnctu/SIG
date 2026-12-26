/*
 * sig_list.h
 *
 * Created on: Aug 15, 2017
 * Author: R5714
 */

#ifndef _SIG_LIST_H_
#define _SIG_LIST_H_

#include "sig_vec.h"
#include "sig_json.h"
#include <variant>
#include <list>
#define varName(x) #x

namespace SIG{

enum sig_j_elem_t{sig_sig_i = 0, sig_sig_b = 1, sig_sig_c = 2, sig_sig_f = 3, sig_sig_ui = 4, sig_sig_ui64 = 5,
sig_sa_i, sig_sa_b, sig_sa_c, sig_sa_f, sig_sa_ui, sig_sa_ui64,
sig_sb_i, sig_sb_b, sig_sb_c, sig_sb_f,
sig_sc_i, sig_sc_b, sig_sc_c, sig_sc_f, sig_none};

enum sl_iot : uint8_t {
    in = 0,
    out,
    iv,
    tbl
};

template<class T>
struct sig_elm{
    T *_pt;
    sl_iot _io;
    sig_j_elem_t _t;

    sig_elm(T* p, sl_iot io, sig_j_elem_t t){
        _pt = p;
        _io = io;
        _t = t;
    }
};

using sig_stdbool  = sig_elm<sig_b>;
using sig_stdint   = sig_elm<sig_i>;
using sig_stddouble= sig_elm<sig_f>;
using sig_stdcomplex= sig_elm<sig_c>;
using sig_stduint  = sig_elm<sig_ui>;
using sig_stdui64  = sig_elm<sig_ui64>;

using sig_Vecbin   = sig_elm<sa_b>;
using sig_Vecint   = sig_elm<sa_i>;
using sig_Vecdouble= sig_elm<sa_f>;
using sig_Veccomplex= sig_elm<sa_c>;
using sig_Vecuint  = sig_elm<sa_ui>;
using sig_Vecui64  = sig_elm<sa_ui64>;

using sig_Matbin   = sig_elm<sb_b>;
using sig_Matint   = sig_elm<sb_i>;
using sig_Matdouble= sig_elm<sb_f>;
using sig_Matcomplex= sig_elm<sb_c>;

using sig_Cubebin   = sig_elm<sc_b>;
using sig_Cubeint   = sig_elm<sc_i>;
using sig_Cubedouble= sig_elm<sc_f>;
using sig_Cubecomplex= sig_elm<sc_c>;

using sig_t = std::variant<
    sig_stdbool, sig_stdint, sig_stddouble, sig_stdcomplex, sig_stduint, sig_stdui64,
    sig_Vecbin, sig_Vecint, sig_Vecdouble, sig_Veccomplex, sig_Vecuint, sig_Vecui64,
    sig_Matbin, sig_Matint, sig_Matdouble, sig_Matcomplex,
    sig_Cubebin, sig_Cubeint, sig_Cubedouble, sig_Cubecomplex
>;

class sig_list{
    std::list<sig_t> buf;

public:
    template<typename T>
    void add(sl_iot io, T* in){
        sig_j_elem_t t = sig_sig_i;
        if(typeid(T) == typeid(sig_i))
            t = sig_sig_i;
        else if(typeid(T) == typeid(sig_b))
            t = sig_sig_b;
        else if(typeid(T) == typeid(sig_c))
            t = sig_sig_c;
        else if(typeid(T) == typeid(sig_f))
            t = sig_sig_f;
        else if(typeid(T) == typeid(sig_ui))
            t = sig_sig_ui;
        else if(typeid(T) == typeid(sig_ui64))
            t = sig_sig_ui64;
        else if(typeid(T) == typeid(sa_i))
            t = sig_sa_i;
        else if(typeid(T) == typeid(sa_b))
            t = sig_sa_b;
        else if(typeid(T) == typeid(sa_c))
            t = sig_sa_c;
        else if(typeid(T) == typeid(sa_f))
            t = sig_sa_f;
        else if(typeid(T) == typeid(sa_ui))
            t = sig_sa_ui;
        else if(typeid(T) == typeid(sa_ui64))
            t = sig_sa_ui64;
        else if(typeid(T) == typeid(sb_i))
            t = sig_sb_i;
        else if(typeid(T) == typeid(sb_b))
            t = sig_sb_b;
        else if(typeid(T) == typeid(sb_c))
            t = sig_sb_c;
        else if(typeid(T) == typeid(sb_f))
            t = sig_sb_f;
        else if(typeid(T) == typeid(sc_i))
            t = sig_sc_i;
        else if(typeid(T) == typeid(sc_b))
            t = sig_sc_b;
        else if(typeid(T) == typeid(sc_c))
            t = sig_sc_c;
        else if(typeid(T) == typeid(sc_f))
            t = sig_sc_f;
        else
            abort();

        buf.emplace_back(sig_t(std::in_place_type<sig_elm<T>>, in, io, t));
    }

    void reset();
    void reset(sl_iot io);
    bool set(const std::string& key, nlohmann::json& j);
    void drop();
    std::vector<sig_t*> get(sl_iot io);
    void flush();
    void buf_push(bool en);
};

inline void dump_fxp_cfg(const std::string& name, const fx_t& fx, const file_t& file){
    if(file.t_format != ff_t::ff_off){
        auto get_fxp_cfg = [&](fx_t fxp){
            bool sign_bit = fxp.s == su_t::Signed ? 1 : 0;
            bool round = fxp.q == lsb_t::Rnd ? 1 : 0;
            int ov_type = fxp.o == msb_t::Sat ? 0 : fxp.o == msb_t::SymS ? 1 : 2;
            return " = {1'b"+std::to_string(sign_bit)+", 1'b"+std::to_string(round)+", 2'd"+std::to_string(ov_type)+",8'd"+std::to_string(int(fxp.fb))+",8'd"+std::to_string(int(fxp.tb))+"};";
        };
        auto update_node_name = [&](std::string node_name){
            size_t pos = 0;
            while( node_name.find(".", pos) != std::string::npos){
                pos = node_name.find(".", pos);
                node_name.replace(pos, 1, "_");
            }
            return node_name;
        };
        std::string name_node = update_node_name(name);
        std::string path_global = std::string("output_data/fxp") + name_node + ".txt";
        std::ofstream fxp_file(path_global, std::ios::app);
        std::string path_local = std::string("output_data/fxp") + name_node + "_local.txt";
        std::ofstream local_file(path_local, std::ios::app);
    
        fxp_file << "parameter " << name_node;
        fxp_file << get_fxp_cfg(fx) << std::endl;
        fxp_file << "parameter " << name_node+"_WL" << " = " << std::to_string(int(fx.tb)) << ";" << std::endl;
        fxp_file.close();
        fxp_file.clear();
        
        local_file << "parameter " << name_node;
        local_file << get_fxp_cfg(fx) << std::endl;
        local_file << "parameter " << name_node+"_WL" << " = " << std::to_string(int(fx.tb)) << ";" << std::endl;
        local_file.close();
        local_file.clear();

    }


}

// helper for writing parameter files
template<typename T>
T* _bind_sx(T& sx, name_t name, dim_t dim, fx_t fx, file_t file)
{
    par_t par;
    par.name = std::move(name);
    par.dim = dim;
    par.fx = fx;
    par.file = file;
    if (file.t_format != ff_off)
        dump_fxp_cfg(par.name.module + "_" + par.name.node, fx, file);
    sx.set(std::move(par));
    return &sx;
}

} // namespace SIG
#define bind_sx(x, _mod_name, dim, fx, file) \
    SIG::_bind_sx(x, SIG::name_(_mod_name,#x), dim, fx, file)


#endif /* _SIG_LIST_H_ */
