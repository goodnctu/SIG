/*
 * sig_com.h
 *
 * Created on: Dec 28, 2018
 * Author: kchun
 */

#ifndef _SIG_COM_H_
#define _SIG_COM_H_

#include <cstdint>
#include <utility>
#include <iostream>
#include <string>
#include <list>
#include <fstream>

// Keep uncommon file and IT++ handling out of scalar arithmetic loops.
#if defined(__GNUC__) || defined(__clang__)
#define SIG_NOINLINE __attribute__((noinline))
#else
#define SIG_NOINLINE
#endif
#if (defined(__GNUC__) || defined(__clang__)) && defined(__OPTIMIZE__)
#define SIG_HOT_INLINE inline __attribute__((always_inline))
#else
#define SIG_HOT_INLINE inline
#endif

namespace SIG{

struct name_t{
    std::string module;   // module name
    std::string node;     // signal object name
};

struct dim_t{
    int d;
    int l;
    int c;
    int r;
};

enum ff_t:uint8_t{            // file format
    ff_off = 0,
    fl = 1,
    fx = 2,
    flx = 3,
    it = 4,
    ff_all = fl + fx + it
};

enum su_t:uint8_t{
    Unsigned = 0,
    Signed,
    Signed1c   // 1's complement
};

enum msb_t:uint8_t{
    Wrap = 0,
    Sat,
    SymS
};

enum lsb_t:uint8_t{
    Rnd = 0,
    Trun,
    Rnd_Zero,
    Trun_Zero,
    Biased_Rnd
};

enum dump_t:uint8_t{
    w_def = 0,
    w0, w1, w2, w3,
    c1, c2
};

struct fx_t{
    bool en;
    unsigned char tb;
    signed char fb;
    su_t s;
    msb_t o;
    lsb_t q;
};

struct fx_bw_t{
    unsigned char tb;
    signed char fb;
    su_t s;
    msb_t o;
    lsb_t q;
    fx_bw_t(){tb = 1; fb = 0; s = Signed; o = Sat; q = Rnd;}
    bool operator==(const fx_bw_t& p){ return p.fb == this->fb && p.tb == this->tb && p.s == this->s && p.o == this->o && p.q == this->q; }
};

struct file_t{
    dump_t t_dump;
    ff_t t_format;
    std::string tail_name;
};

struct par_t{
    name_t name;
    dim_t dim;
    fx_t fx;
    file_t file;
};

inline name_t name_(std::string module, std::string node)
{
    name_t n;
    n.module = std::move(module);
    n.node = std::move(node);
    return n;
}

inline dim_t dim_(int r, int c, int l = 0)
{
    dim_t dim;

    if(l == 0){  // sb
        dim.d = 2;
        dim.l = 1;
    }
    else{        // sc
        dim.d = 3;
        dim.l = l;
    }

    dim.r = r;
    dim.c = c;
    return dim;
}

inline dim_t dim_(int l = 0)
{
    dim_t dim;

    if(l == 0){  // sig
        dim.d = 0;
        dim.l = 1;
    }
    else{        // sa
        dim.d = 1;
        dim.l = l;
    }

    dim.r = 1;
    dim.c = 1;
    return dim;
}

inline fx_t fx_(bool en, const fx_bw_t& bw = fx_bw_t())
{
    fx_t fx;
    fx.en = en;
    fx.tb = bw.tb;
    fx.fb = bw.fb;
    fx.s = bw.s;
    fx.o = bw.o;
    fx.q = bw.q;
    return fx;
}
inline fx_bw_t fx_bw_(su_t su = Signed, int tb = 1, int fb = 0, msb_t o = Sat, lsb_t q = Rnd)
{
    fx_bw_t fx_bw;
    fx_bw.tb = tb;
    fx_bw.fb = fb;
    fx_bw.s = su;
    fx_bw.o = o;
    fx_bw.q = q;
    return fx_bw;
}

inline fx_t fx_(bool en = false, su_t su = Signed, int tb = 1, int fb = 0, msb_t o = Sat, lsb_t q = Rnd)
{
    fx_t fx;
    fx.en = en;
    fx.tb = tb;
    fx.fb = fb;
    fx.s = su;
    fx.o = o;
    fx.q = q;
    return fx;
}

inline file_t fi_(unsigned char file_format = ff_off, dump_t dump_format = w_def)
{
    file_t fi;
    fi.t_format = (ff_t)file_format;
    fi.t_dump = dump_format;
    return fi;
}

inline par_t par_()
{
    par_t par;
    par.dim = dim_();
    par.fx = fx_();
    par.file = fi_();
    return par;
}

// ===== filter functions =====

inline bool use_sig_filter = false;
inline std::string fx_filter_fn = "output_data/sig_fx_filter.txt";
inline std::list<std::string> sig_fx_filter;

inline void set_fx_filter_fn(std::string fn) {
    std::string command = "mkdir -p ./output_data";
    system(command.c_str());
    std::ifstream inf(fn);
    std::ofstream outf(fx_filter_fn);
    outf << inf.rdbuf();
    use_sig_filter = true;
}

inline void get_fx_filter() {
    std::string line;
    std::ifstream inf(fx_filter_fn);
    for (unsigned int i = 1; std::getline(inf, line); ++i)
        sig_fx_filter.push_back(line);
}

} // namespace SIG
#endif /* _SIG_COM_H_ */