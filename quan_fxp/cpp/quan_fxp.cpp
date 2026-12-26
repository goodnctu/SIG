#include "../header/quan_fxp.h"

QZ_OBJ QUAN::set_qz(const enum Sign_type &sign_type, const int &ibw, const int &fbw, const enum Sat_type &sat_type, const enum Rnd_type &rnd_type, const bool &fxp_enb) {
	
	return set_qz(sign_type, ibw, fbw, sat_type, rnd_type, fxp_enb, false);
}

QZ_OBJ QUAN::set_qz(const enum Sign_type &sign_type, const int &ibw, const int &fbw, const enum Sat_type &sat_type, const enum Rnd_type &rnd_type, const bool &fxp_enb, const bool &btr_enb) {

	QZ_OBJ qz_obj;
	qz_obj.sign_type = sign_type;
	qz_obj.ibw = ibw;
	qz_obj.fbw = fbw;
	qz_obj.sat_type = sat_type;
	qz_obj.rnd_type = rnd_type;
	qz_obj.fxp_enb = fxp_enb;
	qz_obj.btr_enb = btr_enb;

	return qz_obj;
}

int QUAN::quan(const int &quan_in, const QZ_OBJ &qz_obj) {

	return (int)quan(static_cast<double> (quan_in), qz_obj);
}

// Same as quan(double, QZ_OBJ), going through the step-by-step implementation that
// reports unsupported settings.
double QUAN::quan_checked(const double &quan_in, const QZ_OBJ &qz_obj) {

	double quan_out = 0.0;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

#if QUAN_FXP_ENABLE_ADVANCED_API
cpx QUAN::quan(const cpx &quan_in, const QZ_OBJ &qz_obj) {

	cpx quan_out = cpx(0.0, 0.0);
	if (qz_obj.fxp_enb){
		QZ_OBJ qz_obj_cpy = qz_obj;
		qz_obj_cpy.btr_enb = false;
		quan_out = quan(quan_in, qz_obj_cpy, "");
	}
	else{
		quan_out = quan_in;
	}

	return quan_out;
}

i1D QUAN::quan(const i1D &quan_in, const QZ_OBJ &qz_obj) {

	i1D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

r1D QUAN::quan(const r1D &quan_in, const QZ_OBJ &qz_obj) {

	r1D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

c1D QUAN::quan(const c1D &quan_in, const QZ_OBJ &qz_obj) {

	c1D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

i2D QUAN::quan(const i2D &quan_in, const QZ_OBJ &qz_obj) {

	i2D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

r2D QUAN::quan(const r2D &quan_in, const QZ_OBJ &qz_obj) {

	r2D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

c2D QUAN::quan(const c2D &quan_in, const QZ_OBJ &qz_obj) {

	c2D quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in, qz_obj_cpy, "");

	return quan_out;
}

Matrix QUAN::quan(const Matrix &quan_in, const QZ_OBJ &qz_obj) {

	Matrix quan_out;
	QZ_OBJ qz_obj_cpy = qz_obj;
	qz_obj_cpy.btr_enb = false;
	quan_out = quan(quan_in.getMat(), qz_obj_cpy, "");

	return quan_out;
}
#endif

#if !QUAN_FXP_ENABLE_ADVANCED_API
void QUAN::btr_dump(const double &dump_val) {
	(void)dump_val;
}
#endif

int QUAN::quan(const int &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	double quan_out = quan(static_cast<double> (quan_in), qz_obj, btr_name);
	return static_cast<int> (quan_out);
}

double QUAN::quan(const double &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {
    if (qz_obj.fxp_enb) {
		par.qz_obj = qz_obj;
		// To get ther upper bound & lower bound of output value
		UB_LB_dec();

		// quantization process
		in.quan_in = quan_in;
		quan();
	} else {
		out.quan_out = quan_in;
	}

	return out.quan_out;
}

#if QUAN_FXP_ENABLE_ADVANCED_API
cpx QUAN::quan(const cpx &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {
	double quan_out_re = 0.0, quan_out_im = 0.0;
	cpx quan_out = cpx(quan_out_re, quan_out_im);
	if (qz_obj.fxp_enb) {
	    par.qz_obj = qz_obj;

	    // To get ther upper bound & lower bound of output value
	    UB_LB_dec();

	    // quantization process
	    in.quan_in = quan_in.real();
	    quan();
	    quan_out_re = out.quan_out;

	    in.quan_in = quan_in.imag();
	    quan();
	    quan_out_im = out.quan_out;

	    quan_out = cpx(quan_out_re, quan_out_im);

	    if (par.qz_obj.btr_enb == true) {
	    	par.btr_name = btr_name;
	    	btr_dump(quan_out);
	    }
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

i1D QUAN::quan(const i1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {
	
	int Nsize = quan_in.size();
	i1D quan_out(Nsize, 0);
	if (qz_obj.fxp_enb) {
		std::string btr_name_out;
		for (int isize = 0; isize < Nsize; isize++) {
			if (qz_obj.btr_enb){
				btr_name_out = btr_name + "_" + std::to_string(isize);
			}
			quan_out[isize] = quan(quan_in[isize], qz_obj, btr_name_out);
		}
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

r1D QUAN::quan(const r1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	int Nsize = quan_in.size();
	r1D quan_out(Nsize, 0.0);
	if (qz_obj.fxp_enb) {
		std::string btr_name_out;
		for (int isize = 0; isize < Nsize; isize++) {
			if (qz_obj.btr_enb){
				btr_name_out = btr_name + "_" + std::to_string(isize);
			}
			quan_out[isize] = quan(quan_in[isize], qz_obj, btr_name_out);
		}
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

c1D QUAN::quan(const c1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	int Nsize = quan_in.size();
	c1D quan_out(Nsize, cpx(0.0, 0.0));
	if (qz_obj.fxp_enb) {
		std::string btr_name_out;
		for (int isize = 0; isize < Nsize; isize++) {
			if (qz_obj.btr_enb){
				btr_name_out = btr_name + "_" + std::to_string(isize);
			}
			quan_out[isize] = quan(quan_in[isize], qz_obj, btr_name_out);
		}
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

i2D QUAN::quan(const i2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	int Nrow = quan_in.size(), Ncol = quan_in[0].size();
	i2D quan_out(Nrow, i1D(Ncol, 0));

	std::string btr_name_out;
	for (int irow = 0; irow < Nrow; irow++) {
		for (int icol = 0; icol < Ncol; icol++) {
			btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
			quan_out[irow][icol] = quan(quan_in[irow][icol], qz_obj, btr_name_out);
		}
	}

	return quan_out;
}

r2D QUAN::quan(const r2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	int Nrow = quan_in.size(), Ncol = quan_in[0].size();
	r2D quan_out(Nrow, r1D(Ncol, 0.0));
	if (qz_obj.fxp_enb) {
		std::string btr_name_out;
		for (int irow = 0; irow < Nrow; irow++) {
			for (int icol = 0; icol < Ncol; icol++) {
				if (qz_obj.btr_enb){
					btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
				}
				quan_out[irow][icol] = quan(quan_in[irow][icol], qz_obj, btr_name_out);
			}
		}
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

c2D QUAN::quan(const c2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	int Nrow = quan_in.size(), Ncol = quan_in[0].size();
	c2D quan_out(Nrow, c1D(Ncol, cpx(0.0, 0.0)));
	if (qz_obj.fxp_enb) {
		std::string btr_name_out;
		for (int irow = 0; irow < Nrow; irow++) {
			for (int icol = 0; icol < Ncol; icol++) {
				if (qz_obj.btr_enb){
					btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
				}
				quan_out[irow][icol] = quan(quan_in[irow][icol], qz_obj, btr_name_out);
			}
		}
	} else {
		quan_out = quan_in;
	}

	return quan_out;
}

Matrix QUAN::quan(const Matrix &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	Matrix quan_out;
	quan_out = quan(quan_in.getMat(), qz_obj, btr_name);

	return quan_out;
}
#endif

void QUAN::quan() {

	if (par.qz_obj.fxp_enb == false) {
		out.quan_out = in.quan_in;
	} else {
		if ((par.qz_obj.sat_type == ASYMSAT) || (par.qz_obj.sat_type == SYMSAT)) {
			if (par.qz_obj.rnd_type == ROUND) {
				quan_SR();
			} else if (par.qz_obj.rnd_type == TRUNC){
				quan_ST();
			}
		} else if (par.qz_obj.sat_type == WRAP) {
			if (par.qz_obj.rnd_type == ROUND) {
				quan_WR();
			} else if (par.qz_obj.rnd_type == TRUNC) {
				quan_WT();
			}
		} else {
			std::cout << "quan() error: non-support quantizaiton operation type" << std::endl;
			exit(1);
		}
	}
}

#if QUAN_FXP_ENABLE_ADVANCED_API
void QUAN::btr_dump(const int &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	btr_dump(static_cast<double>(quan_in), qz_obj, btr_name);
}

void QUAN::btr_dump(const double &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	if (qz_obj.btr_enb){
		par.btr_name = btr_name;
		par.qz_obj = qz_obj;
		btr_dump(quan_in);
	}
}

void QUAN::btr_dump(const cpx &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	if (qz_obj.btr_enb){
		par.btr_name = btr_name;
		par.qz_obj = qz_obj;
		btr_dump(quan_in);
	}
}

void QUAN::btr_dump(const i1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int isize = 0; isize < quan_in.size(); isize++) {
		std::string btr_name_out = btr_name + "_" + std::to_string(isize);
		btr_dump(quan_in[isize], qz_obj, btr_name_out);
	}
}

void QUAN::btr_dump(const r1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int isize = 0; isize < quan_in.size(); isize++) {
		std::string btr_name_out = btr_name + "_" + std::to_string(isize);
		btr_dump(quan_in[isize], qz_obj, btr_name_out);
	}
}

void QUAN::btr_dump(const c1D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int isize = 0; isize < quan_in.size(); isize++) {
		std::string btr_name_out = btr_name + "_" + std::to_string(isize);
		btr_dump(quan_in[isize], qz_obj, btr_name_out);
	}
}

void QUAN::btr_dump(const i2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int irow = 0; irow < quan_in.size(); irow++) {
		for (int icol = 0; icol < quan_in[0].size(); icol++) {
			std::string btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
			btr_dump(quan_in[irow][icol], qz_obj, btr_name_out);
		}
	}
}

void QUAN::btr_dump(const r2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int irow = 0; irow < quan_in.size(); irow++) {
		for (int icol = 0; icol < quan_in[0].size(); icol++) {
			std::string btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
			btr_dump(quan_in[irow][icol], qz_obj, btr_name_out);
		}
	}
}

void QUAN::btr_dump(const c2D &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int irow = 0; irow < quan_in.size(); irow++) {
		for (int icol = 0; icol < quan_in[0].size(); icol++) {
			std::string btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
			btr_dump(quan_in[irow][icol], qz_obj, btr_name_out);
		}
	}
}

void QUAN::btr_dump(const Matrix &quan_in, const QZ_OBJ &qz_obj, const std::string &btr_name) {

	for (int irow = 0; irow < quan_in.getRows(); irow++) {
		for (int icol = 0; icol < quan_in.getCols(); icol++) {
			std::string btr_name_out = btr_name + "_" + std::to_string(irow) + "_" + std::to_string(icol);
			btr_dump(quan_in(irow, icol), qz_obj, btr_name_out);
		}
	}
}
#endif

void QUAN::UB_LB_dec() {

	par.bit_total = par.qz_obj.ibw + par.qz_obj.fbw + (par.qz_obj.sign_type == SIGNED);

	if (par.qz_obj.sign_type == SIGNED) {
		par.val_quan_ub = static_cast<long long> ((1LL << (par.bit_total - 1)) - 1);
		if (par.qz_obj.sat_type == ASYMSAT) {
			par.val_quan_lb = static_cast<long long> (-(1LL << (par.bit_total - 1)));
		} else if ((par.qz_obj.sat_type == SYMSAT) || (par.qz_obj.sat_type == WRAP)) {
			par.val_quan_lb = -par.val_quan_ub;
		} else {
			std::cout << "UB_LB_dec error: non-support quantizaiton sat_type = " << par.qz_obj.sat_type  << std::endl;
			exit(1);
		}
	} else if (par.qz_obj.sign_type == UNSIGNED) {
		par.val_quan_ub = static_cast<long long> ((1LL << par.bit_total) - 1);
		par.val_quan_lb = 0;
	} else {
		std::cout << "UB_LB_dec error: non-support quantizaiton sat_type = " << par.qz_obj.sat_type << std::endl;
		exit(1);
	}
}

void QUAN::quan_SR() {

	long long val_quan = static_cast<long long> (std::round(in.quan_in * (1LL << par.qz_obj.fbw)));

	if (val_quan > par.val_quan_ub) {
		val_quan = par.val_quan_ub;
	} else if (val_quan < par.val_quan_lb) {
		val_quan = par.val_quan_lb;
	}
	out.quan_out = static_cast<double> (val_quan) / (1LL << par.qz_obj.fbw);
}

void QUAN::quan_WR() {

	long long val_quan = 0.0;
	val_quan = std::round(in.quan_in * (1LL << par.qz_obj.fbw));
	val_quan = static_cast<long long> (val_quan & ((1LL << par.bit_total) - 1));

	if (val_quan > par.val_quan_ub) {
		val_quan = val_quan - (1LL << par.bit_total);
	}
	out.quan_out = static_cast<double> (val_quan) / (1LL << par.qz_obj.fbw);
}

void QUAN::quan_ST() {

	long long val_quan = static_cast<long long> (std::floor(in.quan_in * (1LL << par.qz_obj.fbw)));

	if (val_quan > par.val_quan_ub) {
		val_quan = par.val_quan_ub;
	} else if (val_quan < par.val_quan_lb) {
		val_quan = par.val_quan_lb;
	}
	out.quan_out = static_cast<double> (val_quan) / (1LL << par.qz_obj.fbw);
}

void QUAN::quan_WT() {

	long long val_quan = 0.0;
	val_quan = std::floor(in.quan_in * (1LL << par.qz_obj.fbw));
	val_quan = (static_cast<long long> (val_quan) & ((1LL << par.bit_total) - 1));

	if (val_quan > par.val_quan_ub) {
		val_quan = val_quan - (1LL << par.bit_total);
	}
	out.quan_out = static_cast<double> (val_quan) / (1LL << par.qz_obj.fbw);
}

#if QUAN_FXP_ENABLE_ADVANCED_API
std::string QUAN::sgn_flt_to_usgn_int(const double &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type) {

	std::string quan_out = "";
	double quan_out_int = 0.0;

	if ((qz_obj.sign_type == SIGNED) && (quan_in < 0)) {
		quan_out_int = (quan_in + (1LL << (qz_obj.ibw + 1))) * (1LL << qz_obj.fbw);
	} else {
		quan_out_int = quan_in * (1LL << qz_obj.fbw);
	}

	if ( (quan_out_int - static_cast<long long>(quan_out_int)) != 0 ) {
		std::cout << "sgn_flt_to_usgn_int error: quan_out_int must be integer" << std::endl;
		if (qz_obj.btr_enb) {
			std::cout << "btr dump fail, par.btr_name = " << par.btr_name << std::endl;
		}
		exit(1);
	}

	if (out_type == DEC) {
		quan_out = std::to_string(static_cast<long long> (quan_out_int));
	} else if (out_type == BIN) {
		quan_out = dec2bin(static_cast<long long> (quan_out_int));
	} else if (out_type == HEX) {
		quan_out = dec2hex(static_cast<long long> (quan_out_int));
	}

	return quan_out;
}

std::pair<s1D, s1D> QUAN::sgn_flt_to_usgn_int(const c1D &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type) {

	int Nsize = quan_in.size();
	s1D quan_out_I(Nsize, ""), quan_out_Q(Nsize, "");

	for (int isize = 0; isize < Nsize; isize++) {
		quan_out_I[isize] = sgn_flt_to_usgn_int(quan_in[isize].real(), qz_obj, out_type);
		quan_out_Q[isize] = sgn_flt_to_usgn_int(quan_in[isize].imag(), qz_obj, out_type);
	}

	return std::make_pair(quan_out_I, quan_out_Q);
}

s1D QUAN::sgn_flt_to_usgn_int(const r1D &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type) {

	int Nsize = quan_in.size();
	s1D quan_out(Nsize, "");

	for (int isize = 0; isize < Nsize; isize++) {
		quan_out[isize] = sgn_flt_to_usgn_int(quan_in[isize], qz_obj, out_type);
	}

	return quan_out;
}

std::pair<s2D, s2D> QUAN::sgn_flt_to_usgn_int(const c2D &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type) {

	int Nrow = quan_in.size(), Ncol = quan_in[0].size();
	s2D quan_out_I(Nrow, s1D(Ncol, "")), quan_out_Q(Nrow, s1D(Ncol, ""));

	for (int irow = 0; irow < Nrow; irow++) {
		for (int icol = 0; icol < Ncol; icol++) {
			quan_out_I[irow][icol] = sgn_flt_to_usgn_int(quan_in[irow][icol].real(), qz_obj, out_type);
			quan_out_Q[irow][icol] = sgn_flt_to_usgn_int(quan_in[irow][icol].imag(), qz_obj, out_type);
		}
	}

	return std::make_pair(quan_out_I, quan_out_Q);
}

s2D QUAN::sgn_flt_to_usgn_int(const r2D &quan_in, const QZ_OBJ &qz_obj, const enum Data_type &out_type) {

	int Nrow = quan_in.size(), Ncol = quan_in[0].size();
	s2D quan_out(Nrow, s1D(Ncol, ""));

	for (int irow = 0; irow < Nrow; irow++) {
		for (int icol = 0; icol < Ncol; icol++) {
			quan_out[irow][icol] = sgn_flt_to_usgn_int(quan_in[irow][icol], qz_obj, out_type);
		}
	}

	return quan_out;
}

double QUAN::usgn_int_to_sgn_flt(const std::string &quan_in, const QZ_OBJ &qz_obj) {

	int quan_in_int = std::stoi(quan_in);

	double quan_out = 0.0;
	if (qz_obj.sign_type == SIGNED) {
		int sign_bit = (quan_in_int >> (qz_obj.ibw + qz_obj.fbw)) & 0x1;
		quan_out = static_cast<double>(quan_in_int) / ((1LL << qz_obj.fbw) - sign_bit * (1LL << (qz_obj.ibw + 1)));
	} else {
		quan_out = static_cast<double>(quan_in_int) / (1LL << qz_obj.fbw);
	}

	std::string quan_out_verify = sgn_flt_to_usgn_int(quan_out, qz_obj, DEC);
	if (quan_in != quan_out_verify) {
		std::cout << "usgn_int_to_sgn_flt error: quan_out_verify is not equal to quan_in" << std::endl; exit(1);
	}

	return quan_out;
}

std::string QUAN::dec2bin(int dec_in) {

	std::string bin_out = "";
	while (dec_in != 0) {
		bin_out = ((dec_in % 2 == 0) ? "0" : "1") + bin_out;
		dec_in = dec_in >> 1;
	}

	return bin_out;
}

std::string QUAN::dec2hex(int dec_in) {

	std::string hex_out = "";
	while (dec_in != 0) {
		int rem = dec_in % 16;
		if (rem < 10) {
			hex_out = char(rem + '0') + hex_out;
		} else {
			hex_out = char(rem + 'A' - 10) + hex_out;
		}
		dec_in = dec_in >> 4;
	}

	return hex_out;
}

std::string QUAN::btr_hex_convert(std::string &bin_in, const QZ_OBJ &qz_obj) {

	int bit_len = (qz_obj.sign_type == SIGNED) + qz_obj.ibw + qz_obj.fbw;

	// to fill input binary string so that length = bit_len
	bin_in = std::string(bit_len - bin_in.length(), '0') + bin_in;

	// to fill input binary string so that length = 32
	char fill_bit = ((bin_in[0] == '1') && (qz_obj.sign_type == SIGNED)) ? '1' : '0';
	bin_in = std::string(32 - bin_in.length(), fill_bit) + bin_in;

	// to check whether the length of bin_in is 32
	if (bin_in.length() != 32) {
		std::cerr << "Error: bit_in length is not 32 after padding" << std::endl; exit(1);
	}

	// convert binary string into heximal string
	std::stringstream hex_stream;
	for (size_t k = 0; k < 32; k += 4) {
		std::bitset<4> bits(bin_in.substr(k, 4));
		hex_stream << std::hex << bits.to_ulong();
	}
	std::string hex_out = hex_stream.str();

	return hex_out;
}

void QUAN::set_btr_dump_path(const std::string &btr_dump_path) {
	par.btr_dump_path = btr_dump_path;
}

void QUAN::btr_dump(const cpx &dump_val) {

	std::string bin_str_I, bin_str_Q, btr_hex_str_I, btr_hex_str_Q;

	// set btr dump path
	btr_fid.set_file_path(par.btr_dump_path);

	// real part
	bin_str_I     = sgn_flt_to_usgn_int(dump_val.real(), par.qz_obj, BIN);
	btr_hex_str_I = btr_hex_convert(bin_str_I, par.qz_obj);

	// real part
	bin_str_Q     = sgn_flt_to_usgn_int(dump_val.imag(), par.qz_obj, BIN);
	btr_hex_str_Q = btr_hex_convert(bin_str_Q, par.qz_obj);

	btr_fid.file_write_btr(par.btr_name);
	btr_fid << btr_hex_str_I << "_" << btr_hex_str_Q << std::endl;
}

void QUAN::btr_dump(const double &dump_val) {

	std::string bin_str, btr_hex_str;;

	// set btr dump path
	btr_fid.set_file_path(par.btr_dump_path);

	// real part
	bin_str = sgn_flt_to_usgn_int(dump_val, par.qz_obj, BIN);
	btr_hex_str = btr_hex_convert(bin_str, par.qz_obj);

	btr_fid.file_write_btr(par.btr_name);
	btr_fid << btr_hex_str << std::endl;
}
#endif