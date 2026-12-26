/*
 * sig_file.h
 *
 * Created on: 2017
 */

#ifndef _SIG_FILE_H_
#define _SIG_FILE_H_

#include "sig_com.h"
#include <vector>
#include <iostream>
#include <list>
#include <algorithm>

namespace SIG{

template<class T>
class sig_file{
    file_t _ctrl;

    double _scale;
    bool _flush_en = false;
    bool _buf_push_en = true;
    bool _write_en = false;

    std::string _dir_name;
    std::string _file_name;

    std::vector<T> buf;

    void _open_file(std::ofstream& fp, std::string fn);
    void _write_flt();
    void _write_fx();
    void _write_it();
    void _flush();
    void _drop();

public:
    ~sig_file();

    void set(std::string file_name){
        if(SIG::use_sig_filter){
            if(!SIG::sig_fx_filter.size())
                SIG::get_fx_filter();
        

            if(SIG::sig_fx_filter.size()){
                std::list<std::string>::iterator iter =
                    std::find(SIG::sig_fx_filter.begin(), SIG::sig_fx_filter.end(),
                              _dir_name.substr(12) + "/" + _file_name);

                if(iter != sig_fx_filter.end()){
                    if(_ctrl.t_format == ff_t::ff_off){
                        _ctrl.t_format = ff_t::fx;
                    }
                    _write_en = true;
                //    std::cout << "[ECTEST][V] dir: " << _dir_name << " , fn: "
                //              << _file_name << " toFile: " << std::to_string(_ctrl.t_dump)
                //              << ":" << std::to_string(_ctrl.t_format) << std::endl;
                }else{
                    _write_en = false;
                //    std::cout << "[ECTEST][X] dir: " << _dir_name << " , fn: "
                //              << _file_name << " toFile: " << std::to_string(_ctrl.t_dump)
                //              << ":" << std::to_string(_ctrl.t_format) << std::endl;
                }
            }
        }

        _file_name = file_name;
    }

    void set(par_t par);

    void buf_push(const bool& en){
        _buf_push_en = en;
        _write_en = _ctrl.t_format > 0 && _buf_push_en;
    }

    // en() describes the configured format. This is the effective write
    // gate, including buf_push(false) and signal filtering.
    bool writing() const { return _write_en && _ctrl.t_format != ff_off; }

    SIG_NOINLINE void write(T in)
    {
        if(_write_en){
            buf.emplace_back(in);
            if(buf.size() & 0x1000)
                _flush();
        }
    }

    void clear()
    {
        if(buf.size())
            buf.clear();
    }

    bool en()
    {
        if(_ctrl.t_format == ff_off)
            return false;
        else
            return true;
    }

    void flush(){ _flush(); }
    void drop(){ _drop(); }

    std::string get_dir_name(){ return _dir_name; }
    std::string get_file_name(){ return _file_name; }
};

} // namespace SIG

#endif /* _SIG_FILE_H_ */
