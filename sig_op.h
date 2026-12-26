/*
 * sig_op.h
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#ifndef _SIG_OP_H_
#define _SIG_OP_H_

#include "sig_fx.h"
#include "sig_file.h"

//#define FX_OVERFLOW_CHECK_REPORT   // define for fx overflow check report in log
//#define SKIP_FW

namespace SIG{

template<class T>
class sig_op{
    sig_file<T> *_file = nullptr;
    sig_fx<T>   *_fix  = nullptr;

public:
    void set(sig_fx<T>& f){ _fix  = &f; }
    void set(sig_file<T>& f){ _file = &f; }

    void assign(T& in)
    {
        if(_fix->en()){

#if defined(FX_OVERFLOW_CHECK_REPORT)
            bool ov_flag = false;

            if( in > max_val(_fix->get_fx()) || in < min_val(_fix->get_fx()) ){
                ov_flag = true;

                if(_file != nullptr && _file->en()){
                    std::cout << "=== overflow report ===" << std::endl;
                    std::cout << "dir_name : " << _file->get_dir_name()  << std::endl;
                    std::cout << "file_name : " << _file->get_file_name() << std::endl;
                }
                else{
                    std::cout << "_file not exist !!! need to trace issue !!!" << std::endl;
                }

                bool sign = (_fix->get_fx().s == su_t::Signed);
                int  tb   = (int)_fix->get_fx().tb;
                int  fb   = (int)_fix->get_fx().fb;

                if(_fix->get_fx().s == su_t::Signed){
                    std::cout << "WL : ("  << tb << " , " << fb << ")" << std::endl;
                }
                else if(_fix->get_fx().s == su_t::Unsigned){
                    std::cout << "WL U:(" << tb << " , " << fb << ")" << std::endl;
                }

                std::cout << "in (" << in << ") exceed WL range!!!" << std::endl;
                std::cout << "max_val (" << max_val(_fix->get_fx()) << ")" << std::endl;
                std::cout << "min_val (" << min_val(_fix->get_fx()) << ")" << std::endl;
            }
#endif

            _fix->run(in,in);    // fxa shall be merge with fix to calculate the error value.

#if defined(FX_OVERFLOW_CHECK_REPORT)
            if(ov_flag){
                std::cout << "out (" << in << ")" << std::endl;
            }
#endif
        }

#ifndef SKIP_FW
        if(_file != nullptr && _file->en()){
            _file->write(in);
        }
#endif
    }

    // assign() on n contiguous values, in place and in order
    void assign_block(T* x, int n)
    {
#if defined(FX_OVERFLOW_CHECK_REPORT)
        for(int i = 0; i < n; ++i)
            assign(x[i]);
#else
        if(_fix->en())
            _fix->run_block(x, n);
        if(dumping())
            for(int i = 0; i < n; ++i)
                _file->write(x[i]);
#endif
    }

    // true if assigned values are also written to a file
    bool dumping() const
    {
#ifndef SKIP_FW
        return _file != nullptr && _file->en();
#else
        return false;
#endif
    }

    const fx_t& get_fx() const{
        return _fix->get_fx();
    }
};

template<>
class sig_op<std::complex<double>>{
    sig_file<std::complex<double>> *_file = nullptr;
    sig_fx<std::complex<double>>   *_fix  = nullptr;

public:
    void set(sig_fx<std::complex<double>>& f){ _fix  = &f; }
    void set(sig_file<std::complex<double>>& f){ _file = &f; }

    void assign(std::complex<double>& in)
    {
        if(_fix->en()){
            _fix->run(in,in);    // fxa shall be merge with fix to calculate the error value.
        }

#ifndef SKIP_FW
        if(_file != nullptr && _file->en()){
            _file->write(in);
        }
#endif
    }

    // assign() on n contiguous values, in place and in order
    void assign_block(std::complex<double>* x, int n)
    {
#if defined(FX_OVERFLOW_CHECK_REPORT)
        for(int i = 0; i < n; ++i)
            assign(x[i]);
#else
        if(_fix->en())
            _fix->run_block(x, n);
        if(dumping())
            for(int i = 0; i < n; ++i)
                _file->write(x[i]);
#endif
    }

    // true if assigned values are also written to a file
    bool dumping() const
    {
#ifndef SKIP_FW
        return _file != nullptr && _file->en();
#else
        return false;
#endif
    }

    const fx_t& get_fx() const{
        return _fix->get_fx();
    }
};

} // namespace SIG

#endif /* _SIG_OP_H_ */
