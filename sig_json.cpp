/*
 * sig_json.cpp
 *
 * Created on: Aug 15, 2017
 * Author: R5714
 */

#include "sig_com.h"
#include "sig_json.h"

namespace SIG{

void from_json(const nlohmann::json& j, fx_t& fx)
{
    if(fx.en == false)
        return;

    auto it_fx_en = j.find("fxp_en");
    if(it_fx_en != j.end())
        fx.en = *it_fx_en;

    if(fx.en == false)
        return;

    auto it_tb = j.find("tot_bit");
    if(it_tb != j.end())
        fx.tb = *it_tb;

    auto it_frac = j.find("frac_bit");
    if(it_frac != j.end())
        fx.fb = *it_frac;

    auto it_sign = j.find("sign");
    if(it_sign != j.end())
        fx.s = it_sign->get<su_t>();

    auto it_msb = j.find("msb_op");
    if(it_msb != j.end())
        fx.o = it_msb->get<msb_t>();

    auto it_lsb = j.find("lsb_op");
    if(it_lsb != j.end())
        fx.q = it_lsb->get<lsb_t>();
}

void from_json(const nlohmann::json& j, file_t& fi)
{
    if(fi.t_format == ff_off)
        return;

    auto it_fft = j.find("fw_mod");
    if(it_fft != j.end())
        fi.t_format = it_fft->get<ff_t>();
}

void to_json(nlohmann::json& j, const par_t& p)
{
    j["dump_format"] = p.file.t_dump;
    j["fw_mod"] = p.file.t_format;

    j["fxp_en"] = p.fx.en;
    j["tot_bit"] = p.fx.tb;
    j["frac_bit"] = p.fx.fb;

    j["sign"] = p.fx.s;
    j["msb_op"] = p.fx.o;
    j["lsb_op"] = p.fx.q;
}

void from_json(const nlohmann::json& j, par_t& p)
{
    from_json(j, p.fx);
    from_json(j, p.file);
}

} // namespace SIG
