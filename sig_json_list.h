/*
 * sig_json_list.h
 *
 * Created on: Sep 09, 2021
 * Author: R5484
 */

#ifndef _SIG_JSON_LIST_H_
#define _SIG_JSON_LIST_H_

#include "nlohmann/json.hpp"
#include "sig_vec.h"
#include "sig_list.h"
#include <string>

namespace SIG {

    enum std_t { std_int, std_unsigned_int, std_string, std_bool };

    struct sig_j_elem {
        void *ptr;
        sig_j_elem_t sig_t_m;
        std_t std_t_m;
        bool disp_hex;
        std::string pn;
    };

    class sig_j_ls {
    public:
        void add(SIG::sig_i& v, const bool& disp_hex = false);
        void add(SIG::sig_b& v, const bool& disp_hex = false);
        void add(SIG::sig_c& v, const bool& disp_hex = false);
        void add(SIG::sig_f& v, const bool& disp_hex = false);
        void add(SIG::sig_ui& v, const bool& disp_hex = false);
        void add(SIG::sig_ui64& v, const bool& disp_hex = false);

        void add(SIG::sa_i& v, const bool& disp_hex = false);
        void add(SIG::sa_b& v, const bool& disp_hex = false);
        void add(SIG::sa_c& v, const bool& disp_hex = false);
        void add(SIG::sa_f& v, const bool& disp_hex = false);
        void add(SIG::sa_ui& v, const bool& disp_hex = false);
        void add(SIG::sa_ui64& v, const bool& disp_hex = false);

        void add(SIG::sb_i& v, const bool& disp_hex = false);
        void add(SIG::sb_b& v, const bool& disp_hex = false);
        void add(SIG::sb_c& v, const bool& disp_hex = false);
        void add(SIG::sb_f& v, const bool& disp_hex = false);

        void add(SIG::sc_i& v, const bool& disp_hex = false);
        void add(SIG::sc_b& v, const bool& disp_hex = false);
        void add(SIG::sc_c& v, const bool& disp_hex = false);
        void add(SIG::sc_f& v, const bool& disp_hex = false);

        void add(int& v, const std::string& pn);
        void add(unsigned int& v, const std::string& pn);
        void add(std::string& v, const std::string& pn);
        void add(bool& v, const std::string& pn);

        void add(sl_iot io, SIG::sig_list& l);
        void add(std::vector<sl_iot> io_l, SIG::sig_list& l);
        void add(std::vector<sl_iot> io, SIG::sig_j_ls& l);

        enum load_opt_t { load_opt_precise, load_opt_ignore_mid };

        void loadj(nlohmann::json& j, const load_opt_t& load_opt = load_opt_precise);
        void showj(nlohmann::json& j);

    private:
        template<class T>
        void _load(SIG::sig<T>& v, nlohmann::json& j);
        template<class T>
        void _load(SIG::sa<T>& v, nlohmann::json& j);
        template<class T>
        void _load(SIG::sb<T>& v, nlohmann::json& j);
        template<class T>
        void _load(SIG::sc<T>& v, nlohmann::json& j);

        template<class T>
        void _load(T &v,const std::string& pn, nlohmann::json& j);
        template<>
        void _load(std::string &v, const std::string& pn, nlohmann::json& j);

        template<class T>
        void _show(SIG::sig<T>& v, nlohmann::json& j, const bool& disp_hex);
        template<class T>
        void _show(SIG::sa<T>& v, nlohmann::json& j, const bool& disp_hex);
        template<class T>
        void _show(SIG::sb<T>& v, nlohmann::json& j, const bool& disp_hex);
        
        template<class T>
        void _show(T &v, const std::string& pn, nlohmann::json& j);

        std::vector<sig_j_elem> ls;
        std::string _find_ignore_mid_name(const std::string& pn_in);
    };

} // namespace SIG

#endif
