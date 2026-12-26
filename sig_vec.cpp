/*
 * sig_vec.cpp
 *
 * Created on: Aug 18, 2017
 * Author: kchun
 */

#include "sig_vec.h"

namespace SIG {

template<class T>
void sig_base<T>::_regular_dump()
{
    dump_t type = w0;
    dump_t limit_dump = w0;

    if (_ctrl.file.t_dump == w_def)
        _ctrl.file.t_dump = type;

    switch (_ctrl.dim.d) {
        case 0:
            limit_dump = w0;
            break;
        case 1:
            limit_dump = w1;
            break;
        case 2:
            limit_dump = w2;
            break;
        case 3:
            limit_dump = c2;
            break;
    }

    if (type > limit_dump)
        _ctrl.file.t_dump = limit_dump;
}

template<class T>
void sig_base<T>::_alloc_file()
{
    switch (_ctrl.file.t_dump) {
    case w_def:
        _alloc(_file, 1);
        break;
    case w0:
        _alloc(_file, 1);
        break;
    case w1:
        if (_ctrl.dim.d == 1)
            _alloc(_file, _ctrl.dim.l);
        else
            _alloc(_file, _ctrl.dim.r);
        break;
    case w2:
        _alloc(_file, _ctrl.dim.r * _ctrl.dim.c);
        break;
    case w3:
        _alloc(_file, _ctrl.dim.c * _ctrl.dim.l * _ctrl.dim.r);
        break;
    case c1:
        _alloc(_file, _ctrl.dim.l);
        break;
    case c2:
        _alloc(_file, _ctrl.dim.l * _ctrl.dim.r);
        break;
    default:
        break;
    }
}

template<class T>
void sig_base<T>::_set_file_op()
{
    switch (_ctrl.file.t_dump) {
    case w0:
    case w_def:
        for (size_t k = 0; k < _op.size(); k++)
            _op[k].set(_file[0]);
        break;
    case w1:
        if (_ctrl.dim.d == 1) {
            for (size_t k = 0; k < _op.size(); k++)
                _op[k].set(_file[k]);
        } else if (_ctrl.dim.d == 2) { // sb
            for (int r = 0; r < _ctrl.dim.r; r++)
                for (int c = 0; c < _ctrl.dim.c; c++)
                    _op[idx(r, c, _ctrl.dim.c)].set(_file[r]);
        } else { // sc case
            for (int r = 0; r < _ctrl.dim.r; r++)
                for (int c = 0; c < _ctrl.dim.c; c++)
                    for (int l = 0; l < _ctrl.dim.l; l++)
                        _op[idx(r, c, l, _ctrl.dim.l, _ctrl.dim.c)]
                            .set(_file[r]);
        }
        break;
    case w2:
        if (_ctrl.dim.d == 2) {
            for (size_t k = 0; k < _op.size(); k++)
                _op[k].set(_file[k]);
        } 
        else { // sc
            for (int r = 0; r < _ctrl.dim.r; r++)
                for (int c = 0; c < _ctrl.dim.c; c++)
                    for (int l = 0; l < _ctrl.dim.l; l++)
                        _op[idx(r, c, l, _ctrl.dim.r, _ctrl.dim.c)]
                            .set(_file[idx(r, c, _ctrl.dim.c)]);
        }
        break;
    case w3:
        for (size_t k = 0; k < _op.size(); k++)
            _op[k].set(_file[k]);
        break;
    case c1:
        for (int r = 0; r < _ctrl.dim.r; r++)
            for (int c = 0; c < _ctrl.dim.c; c++)
                for (int l = 0; l < _ctrl.dim.l; l++)
                    _op[idx(r, c, l, _ctrl.dim.r, _ctrl.dim.c)]
                        .set(_file[l]);
        break;
    case c2:
        for (int l = 0; l < _ctrl.dim.l; l++)
            for (int r = 0; r < _ctrl.dim.r; r++)
                for (int c = 0; c < _ctrl.dim.c; c++)
                    _op[idx(r, c, l, _ctrl.dim.r, _ctrl.dim.c)]
                        .set(_file[idx(l, r, _ctrl.dim.r)]);
        break;
    }
}

template<class T>
void sig_base<T>::_set_file_name(const std::string node)
{
    if (_ctrl.file.t_dump == w0) {
        for (size_t l = 0; l < _file.size(); l++)
            _file[l].set(node);
    } 
    else if (_ctrl.file.t_dump == w1) {
        for (size_t l = 0; l < _file.size(); l++)
            _file[l].set(node + "_" + std::to_string(l));
    } 
    else if (_ctrl.file.t_dump == w2) {
        for (int r = 0; r < _ctrl.dim.r; r++){
            for (int c = 0; c < _ctrl.dim.c; c++){
                _file[idx(r, c, _ctrl.dim.c)]
                    .set(node + "_" + std::to_string(r) + "_" + std::to_string(c));
            }
        }
    } 
    else if (_ctrl.file.t_dump == c1) {
        for (size_t l = 0; l < _file.size(); l++)
            _file[l].set(node + "_" + std::to_string(l));
    } 
    else if (_ctrl.file.t_dump == c2) {
        for (size_t l = 0; l < _ctrl.dim.l; l++){
            for (size_t r = 0; r < _ctrl.dim.r; r++){
                _file[idx(l, r, _ctrl.dim.r)]
                    .set(node + "_" + std::to_string(l) + "_" + std::to_string(r));
            }
        }
    }
    else {//c3
        for (int r = 0; r < _ctrl.dim.r; r++){
            for (int c = 0; c < _ctrl.dim.c; c++){
                for (int l = 0; l < _ctrl.dim.l; l++){
                    _file[idx(r, c, l, _ctrl.dim.r, _ctrl.dim.c)]
                        .set(node + "_" + std::to_string(r) + "_" + std::to_string(c) + "_" + std::to_string(l));
                }
            }
        }
    } // end of case c3
}

template<class T>
void sig_base<T>::set_par(par_t p)
{
    _ctrl = p;
    _fx.set(_ctrl.fx);

    // Without a file, or with one file for the whole signal, all the elements can
    // share a single sig_op.
    const bool shared = !_ctrl.file.t_format || _ctrl.file.t_dump == w0 || _ctrl.file.t_dump == w_def;
    size_t vol = shared ? 1 : _ctrl.dim.c * _ctrl.dim.l * _ctrl.dim.r;
    _alloc(_op, vol);

#if 0
    std::cout << "CTRL Name.node = " << _ctrl.name.node << std::endl;
    std::cout << "CTRL Name.node = " << _ctrl.name.node
              << " c=" << _ctrl.dim.c
              << " l=" << _ctrl.dim.l
              << " r=" << _ctrl.dim.r << std::endl;
#endif

    if (_ctrl.file.t_format) {
        _regular_dump();
        _alloc_file();

        for (size_t k = 0; k < _file.size(); k++)
            _file[k].set(_ctrl);

        _set_file_op();
        _set_file_name(_ctrl.name.node);
    }

    for (size_t k = 0; k < vol; k++)
        _op[k].set(_fx);
}

template<class T>
void sig_base<T>::apply_par()
{
    _fx.set(_ctrl.fx);

    // Use vector size instead of t_format if value changes from non-zero to zero.
    if (_file.empty() == false) {
        for (size_t k = 0; k < _file.size(); k++)
            _file[k].set(_ctrl);
    }
}

template<class T>
void sig_base<T>::clear_WBuf()
{
    if (_file.empty() == false)
        for (size_t k = 0; k < _file.size(); k++)
            _file[k].clear();
}

template<class T>
void sig_base<T>::flush()
{
    if (_file.empty() == false)
        for (size_t k = 0; k < _file.size(); k++)
            _file[k].flush();
}

template<class T>
void sig_base<T>::drop()
{
    if (_file.empty() == false)
        for (size_t k = 0; k < _file.size(); k++)
            _file[k].drop();
}

template<class T>
void sig_base<T>::buf_push(const bool& en)
{
    if (_file.empty() == false)
        for (size_t k = 0; k < _file.size(); k++)
            _file[k].buf_push(en);
}
} // namespace SIG
// ------------------------------------------------------------
// Class template explicit instantiation
// ------------------------------------------------------------
template class SIG::sig_base<bool>;
template class SIG::sig_base<int>;
template class SIG::sig_base<double>;
template class SIG::sig_base<std::complex<double>>;
template class SIG::sig_base<unsigned int>;
template class SIG::sig_base<uint64_t>;

template class SIG::sig<bool>;
template class SIG::sig<int>;
template class SIG::sig<double>;
template class SIG::sig<std::complex<double>>;
template class SIG::sig<unsigned int>;
template class SIG::sig<uint64_t>;

template class SIG::sa<bool>;
template class SIG::sa<int>;
template class SIG::sa<double>;
template class SIG::sa<std::complex<double>>;
template class SIG::sa<unsigned int>;
template class SIG::sa<uint64_t>;

template class SIG::sb<bool>;
template class SIG::sb<int>;
template class SIG::sb<double>;
template class SIG::sb<std::complex<double>>;

template class SIG::sc<bool>;
template class SIG::sc<int>;
template class SIG::sc<double>;
template class SIG::sc<std::complex<double>>;

