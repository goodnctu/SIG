/*
 * sig_json.h
 *
 * Created on: Dec 28, 2018
 * Author: R2060
 */

#ifndef _SIG_JSON_H_
#define _SIG_JSON_H_

#include "sig_com.h"
#include "nlohmann/json.hpp"

namespace SIG {

NLOHMANN_JSON_SERIALIZE_ENUM( su_t, {
    {Unsigned, "Unsigned"},
    {Signed,   "Signed"},
    {Signed1c, "Signed1c"}
});

NLOHMANN_JSON_SERIALIZE_ENUM( msb_t, {
    {Wrap, "wrap"},
    {Sat,  "Sat"},
    {SymS, "Syms"}
});

NLOHMANN_JSON_SERIALIZE_ENUM( lsb_t, {
    {Rnd,      "Rnd"},
    {Trun,     "Trun"},
    {Rnd_Zero, "Rnd_Zero"},
    {Trun_Zero,"Trun_Zero"}
});

NLOHMANN_JSON_SERIALIZE_ENUM( dump_t, {
    {w_def, "w_def"},
    {w0, "w0"},
    {w1, "w1"},
    {w2, "w2"},
    {w3, "w3"},
    {c1, "c1"},
    {c2, "c2"}
});

NLOHMANN_JSON_SERIALIZE_ENUM( ff_t, {
    {ff_off, "ff_off"},
    {fl, "fl"},
    {fx, "fx"},
    {flx, "flx"},
    {it, "it"},
    {ff_all, "ff_all"}
});

struct par_t;
void to_json(nlohmann::json& j, const par_t& p);
void from_json(const nlohmann::json& j, par_t& p);

} // namespace SIG

#endif /* _SIG_JSON_H_ */
