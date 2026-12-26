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

    const sig_fx<T>* plain_fx() const { return _file ? nullptr : _fix; }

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

    using value_type = std::complex<double>;

    // An externally rebound element can use a different quantizer or a
    // different file. Inspect live bindings, including after apply_par().
    const sig_fx<value_type>* plain_fx() const { return _file ? nullptr : _fix; }

    SIG_HOT_INLINE value_type apply(const value_type& x) const {
#if !SIG_USE_ITPP_SIG_FX_DOUBLE
        if (!_file) {
            if (const auto* pair = _fix->rounded_pair()) return (*pair)(x);
            if (!_fix->en()) return x;
        }
#endif
        return apply_other(x);
    }

    void assign(value_type& in) { in = apply(in); }

private:
    SIG_NOINLINE value_type apply_other(value_type x) const {
        if (_fix->en()) _fix->run(x, x);
#ifndef SKIP_FW
        if (_file && _file->en()) _file->write(x);
#endif
        return x;
    }

public:
    const fx_t& get_fx() const{
        return _fix->get_fx();
    }
};

} // namespace SIG

#endif /* _SIG_OP_H_ */
