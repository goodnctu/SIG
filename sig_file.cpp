/*
 * sig_file.cpp
 */

#include "sig_file.h"
//#include "helper/helper_file.h"
#include <itpp/base/itfile.h>
#include <iomanip>

using namespace std;
using namespace SIG;

// Helper functions for file operations
inline void create_outdir(const string& dirname) {
    string cmd = "mkdir -p " + dirname;
    system(cmd.c_str());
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

template<class T>
void to_hex_string(string& outstring, const T& in, const double& scale)
{
    stringstream ss;
    ss << setfill('0') << setw(8) << hex;
    ss << (int)(in);
    outstring = ss.str();
}

template<>
void to_hex_string(string& outstring, const uint64_t& in, const double& scale)
{
    stringstream ss;
    ss << setfill('0') << setw(16) << hex;
    ss << (long long)(in);
    outstring = ss.str();
}

template<>
void to_hex_string(string& outstring, const int& in, const double& scale)
{
    stringstream ss;
    ss << setfill('0') << setw(8) << hex;
    ss << (int)(in);
    outstring = ss.str();
}

template<>
void to_hex_string(string& outstring, const double& in, const double& scale)
{
    stringstream ss;
    int setw_s = 8;
    ss << setfill('0') << setw(setw_s) << hex;
    ss << (int)(in * scale);
    outstring = ss.str();
}

template<>
void to_hex_string(string& outstring, const complex<double>& in, const double& scale)
{
    stringstream ss;
    ss << setfill('0') << setw(8) << hex;
    ss << (int)(real(in) * scale);
    ss << "_";
    ss << setfill('0') << setw(8) << hex;
    ss << (int)(imag(in) * scale);
    outstring = ss.str();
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

void write_bfstream(itpp::it_file& it_fd, const vector<bool>& v)
{
    it_fd.write_data_header("bvec", sizeof(uint64_t) + v.size() * sizeof(char));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<char>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<int>& v)
{
    it_fd.write_data_header("ivec", sizeof(uint64_t) + v.size() * sizeof(int32_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<int32_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<unsigned int>& v)
{
    it_fd.write_data_header("uivec", sizeof(uint64_t) + v.size() * sizeof(uint32_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<uint32_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<uint64_t>& v)
{
    it_fd.write_data_header("ulvec", sizeof(uint64_t) + v.size() * sizeof(int64_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<int64_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<int64_t>& v)
{
    it_fd.write_data_header("lvec", sizeof(uint64_t) + v.size() * sizeof(int64_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<int64_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<uint8_t>& v)
{
    it_fd.write_data_header("u8vec", sizeof(uint64_t) + v.size() * sizeof(uint8_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<uint8_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<int8_t>& v)
{
    it_fd.write_data_header("i8vec", sizeof(uint64_t) + v.size() * sizeof(int8_t));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << static_cast<int8_t>(v[i]);
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<double>& v)
{
    it_fd.write_data_header("dvec", sizeof(uint64_t) + v.size() * sizeof(double));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++)
        it_fd.low_level() << v[i];
    it_fd.flush();
}

void write_bfstream(itpp::it_file& it_fd, const vector<complex<double>>& v)
{
    it_fd.write_data_header("dcvec", sizeof(uint64_t) + v.size() * 2 * sizeof(double));
    it_fd.low_level() << static_cast<uint64_t>(v.size());
    for(size_t i = 0; i < v.size(); i++){
        it_fd.low_level() << v[i].real();
        it_fd.low_level() << v[i].imag();
    }
    it_fd.flush();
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
    string outstring;
    open_file(_outfile, _dir_name + "/" + _file_name + ".txt");
    for(size_t i = 0; i < buf.size(); i++)
        _outfile << buf[i] << "\n";
    close_outfile(_outfile);
}

template<class T>
void sig_file<T>::_write_fx()
{
    ofstream _outfile;
    string outstring;
    open_file(_outfile, _dir_name + "/" + _file_name + ".hex");
    for(size_t i = 0; i < buf.size(); i++){
        to_hex_string(outstring, buf[i], _scale);
        _outfile << outstring << "\n";
    }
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
