/*
 * sig_file.cpp
 */

#include "sig_file.h"
//#include "helper/helper_file.h"
#include <itpp/base/itfile.h>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <locale>

using namespace std;
using namespace SIG;

// Helper functions for file operations
inline void create_outdir(const string& dirname) {
    std::error_code ec;     // a failure shows up when the file is opened
    std::filesystem::create_directories(dirname, ec);
}

inline void open_outfile(ofstream& fp, const string& filename) {
    fp.open(filename.c_str(), ios::out);
}

inline void open_app_outfile(ofstream& fp, const string& filename) {
    fp.open(filename.c_str(), ios::app);
}

inline void close_outfile(ofstream& fp) {
    if (fp.is_open())
        fp.close();
}

inline void open_file(ofstream& fp, const string& filename) {
    fp.open(filename.c_str(), ios::out);
}

/* =====================================================
 * TEXT FORMATTING
 * Appends to a string, so that a whole buffer goes out in one write.
 * ===================================================== */

template<class U>
inline void append_hex_digits(string& out, U bits)      // fixed width, 2 digits per byte
{
    const int width = 2 * sizeof(U);
    char s[2 * sizeof(U)];
    for(int k = width - 1; k >= 0; --k){
        s[k] = "0123456789abcdef"[bits & 0xf];
        bits >>= 4;
    }
    out.append(s, width);
}

template<class T>
inline void append_hex(string& out, const T& in, const double&)
{
    append_hex_digits(out, (uint32_t)(int)(in));
}

inline void append_hex(string& out, const uint64_t& in, const double&)
{
    append_hex_digits(out, in);
}

inline void append_hex(string& out, const double& in, const double& scale)
{
    append_hex_digits(out, (uint32_t)(int)(in * scale));
}

inline void append_hex(string& out, const complex<double>& in, const double& scale)
{
    append_hex(out, in.real(), scale);
    out += '_';
    append_hex(out, in.imag(), scale);
}

// Same characters as ostream << value with the default stream format
template<class T>
inline void append_text(string& out, const T& in)       // integers and bool
{
    char s[24];
    out.append(s, std::to_chars(s, s + sizeof s, +in).ptr - s);
}

inline void append_text(string& out, const double& in)
{
    char s[32];
#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
    if(std::isfinite(in)){
        out.append(s, std::to_chars(s, s + sizeof s, in, std::chars_format::general, 6).ptr - s);
        return;
    }
#endif
    out.append(s, snprintf(s, sizeof s, "%g", in));
}

// IT++ style complex number: 1.5-2i
inline void append_text(string& out, const complex<double>& in)
{
    append_text(out, in.real());
    if(!std::signbit(in.imag()))
        out += '+';
    append_text(out, in.imag());
    out += 'i';
}

/* =====================================================
 * ITPP FILE FUNCTIONS
 * ===================================================== */

string replace_dot(const string& fn)
{
    string out(fn);
    for(size_t i = 0; i < out.size(); i++){
        if(out[i] == '.' || out[i] == ':')
            out[i] = '_';
    }
    return out;
}

string replace_backslash(const string& fn)
{
    string out(fn);
    for(size_t i = 0; i < out.size(); i++){
        if(out[i] == '\\' || out[i] == '/')
            out[i] = '_';
    }
    return out;
}

// it_file data is little endian: n values can be written as one block on a little
// endian host, and go through the byte-swapping stream operators otherwise.
template<class T>
void write_values(itpp::it_file& it_fd, const T* x, size_t n)
{
    const uint16_t probe = 1;
    if(*reinterpret_cast<const unsigned char*>(&probe) == 1)
        it_fd.low_level().write(reinterpret_cast<const char*>(x), n * sizeof(T));
    else
        for(size_t i = 0; i < n; i++)
            it_fd.low_level() << x[i];
}

template<class T>
void write_vector(itpp::it_file& it_fd, const char* type, const T* x, size_t n, size_t n_values)
{
    it_fd.write_data_header(type, sizeof(uint64_t) + n_values * sizeof(T));
    it_fd.low_level() << static_cast<uint64_t>(n);
    write_values(it_fd, x, n_values);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<bool>& v)
{
    const vector<char> bytes(v.begin(), v.end());
    write_vector(it_fd, "bvec", bytes.data(), v.size(), v.size());
}

void write_bfstream(itpp::it_file& it_fd, const vector<int>& v)
{
    write_vector(it_fd, "ivec", v.data(), v.size(), v.size());
}

void write_bfstream(itpp::it_file& it_fd, const vector<unsigned int>& v)
{
    write_vector(it_fd, "uivec", v.data(), v.size(), v.size());
}

void write_bfstream(itpp::it_file& it_fd, const vector<uint64_t>& v)
{
    write_vector(it_fd, "ulvec", v.data(), v.size(), v.size());
}

void write_bfstream(itpp::it_file& it_fd, const vector<double>& v)
{
    write_vector(it_fd, "dvec", v.data(), v.size(), v.size());
}

void write_bfstream(itpp::it_file& it_fd, const vector<complex<double>>& v)
{
    write_vector(it_fd, "dcvec", reinterpret_cast<const double*>(v.data()), v.size(), 2 * v.size());
}

template<class T>
void sig_file<T>::_flush()
{
    if(buf.size()){
        create_outdir(_dir_name);
        if(_ctrl.t_format & fl) _write_flt();
        if(_ctrl.t_format & fx) _write_fx();
        if(_ctrl.t_format & it) _write_it();
        buf.clear();
        _flush_en = true;
    }
}

template<class T>
void sig_file<T>::_drop(){
    ofstream _outfile;
    if(!_write_en)
        return;

    create_outdir(_dir_name);

    if(_ctrl.t_format & fl){
        open_outfile(_outfile, _dir_name + "/" + _file_name + ".txt");
        close_outfile(_outfile);
    }
    if(_ctrl.t_format & fx){
        open_outfile(_outfile, _dir_name + "/" + _file_name + ".hex");
        close_outfile(_outfile);
    }
}

template<class T>
sig_file<T>::~sig_file()
{
    _flush();
}

template<class T>
void sig_file<T>::_open_file(ofstream& fp, std::string fn){
    if(_flush_en){
        open_app_outfile(fp, fn);
    }
    else{
        open_outfile(fp, fn);
    }
}

template<class T>
void sig_file<T>::_write_flt()
{
    ofstream _outfile;
    open_file(_outfile, _dir_name + "/" + _file_name + ".txt");
    if(_outfile.getloc() == std::locale::classic()){
        string out;
        out.reserve(buf.size() * 12);
        for(const T in : buf){
            append_text(out, in);
            out += '\n';
        }
        _outfile.write(out.data(), out.size());
    }
    else{   // locale-specific number format
        for(size_t i = 0; i < buf.size(); i++)
            _outfile << buf[i] << "\n";
    }
    close_outfile(_outfile);
}

template<class T>
void sig_file<T>::_write_fx()
{
    ofstream _outfile;
    string out;
    open_file(_outfile, _dir_name + "/" + _file_name + ".hex");
    out.reserve(buf.size() * 18);
    for(const T in : buf){
        append_hex(out, in, _scale);
        out += '\n';
    }
    _outfile.write(out.data(), out.size());
    close_outfile(_outfile);
}

template<class T>
void sig_file<T>::_write_it()
{
    itpp::it_file _outfile(_dir_name + "/sig_log.it");
    _outfile << itpp::Name(replace_dot(replace_backslash(_dir_name)) + "_" +
                           replace_dot(_file_name));
    write_bfstream(_outfile, buf);
    _outfile.close();
}

template<class T>
void sig_file<T>::set(par_t par)
{
    _ctrl = par.file;
    _scale = std::pow(2, par.fx.fb);
    _dir_name = "output_data/" + par.name.module;
    _write_en = _ctrl.t_format > 0 && _buf_push_en;
}

/* =====================================================
 * Class template explicit instantiation
 * ===================================================== */

template class SIG::sig_file<bool>;
template class SIG::sig_file<int>;
template class SIG::sig_file<double>;
template class SIG::sig_file<std::complex<double>>;
template class SIG::sig_file<unsigned int>;
template class SIG::sig_file<uint64_t>;
