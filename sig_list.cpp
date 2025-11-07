/*
 * sig_list.cpp
 *
 * Created on: Dec 28, 2018
 * Author: R2600
 */

#include "sig_list.h"
#include "nlohmann/json.hpp"

namespace SIG {

void sig_list::reset(sl_iot io)
{
    for (auto &v : buf) {
        std::visit([&](auto &w) {
            if (w._io == io)
                w._pt->reset();
        }, v);
    }
}

void sig_list::reset()
{
    for (auto &v : buf) {
        std::visit([](auto &&w) {
            if (w._io == in || w._io == tbl)
                w._pt->reset();
        }, v);
    }
}

bool sig_list::set(const std::string &key, nlohmann::json &j)
{
    bool b_match;
    for (auto &v : buf) {
        b_match = std::visit([&](auto &&arg) -> bool {
            if (arg._pt->par().name.node == key) {
                from_json(j, arg._pt->par());
                arg._pt->apply_par();
                return true;
            } else
                return false;
        }, v);
        if (b_match)
            break;
    }
    return b_match;
}

void sig_list::drop()
{
    for (auto &v : buf) {
        std::visit([](auto &&arg) {
            arg._pt->drop();
        }, v);
    }
}

std::vector<sig_t*> sig_list::get(sl_iot io)
{
    std::vector<sig_t*> o;
    for (auto &v : buf) {
        std::visit([&](auto &&arg) {
            if (arg._io == io)
                o.push_back(&v);
        }, v);
    }
    return o;
}

void sig_list::flush()
{
    for (auto &v : buf) {
        std::visit([](auto &&arg) {
            arg._pt->flush();
        }, v);
    }
}

void sig_list::buf_push(bool en)
{
    for (auto &v : buf) {
        std::visit([en](auto &&arg) {
            arg._pt->buf_push(en);
        }, v);
    }
}

// --------------------------------------------------------------------
// Function template explicit instantiation
// --------------------------------------------------------------------
template sig_i   *_bind_sx<sig_i> (sig_i& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sig_b   *_bind_sx<sig_b> (sig_b& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sig_c   *_bind_sx<sig_c> (sig_c& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sig_f   *_bind_sx<sig_f> (sig_f& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sig_ui  *_bind_sx<sig_ui> (sig_ui& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sig_ui64*_bind_sx<sig_ui64> (sig_ui64& sx, name_t name, dim_t dim, fx_t fx, file_t file);

template sa_i   *_bind_sx<sa_i> (sa_i& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sa_b   *_bind_sx<sa_b> (sa_b& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sa_c   *_bind_sx<sa_c> (sa_c& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sa_f   *_bind_sx<sa_f> (sa_f& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sa_ui  *_bind_sx<sa_ui> (sa_ui& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sa_ui64*_bind_sx<sa_ui64> (sa_ui64& sx, name_t name, dim_t dim, fx_t fx, file_t file);

template sb_i   *_bind_sx<sb_i> (sb_i& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sb_b   *_bind_sx<sb_b> (sb_b& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sb_c   *_bind_sx<sb_c> (sb_c& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sb_f   *_bind_sx<sb_f> (sb_f& sx, name_t name, dim_t dim, fx_t fx, file_t file);

template sc_i   *_bind_sx<sc_i> (sc_i& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sc_b   *_bind_sx<sc_b> (sc_b& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sc_c   *_bind_sx<sc_c> (sc_c& sx, name_t name, dim_t dim, fx_t fx, file_t file);
template sc_f   *_bind_sx<sc_f> (sc_f& sx, name_t name, dim_t dim, fx_t fx, file_t file);

} // namespace SIG
