/***************************************************************************
This file is part of the Overlapped Conics Lunar Targeting Program.

The Overlapped Conics Lunar Targeting Program is free software: you can redistribute it
and/or modify it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

The Overlapped Conics Lunar Targeting Program is distributed in the hope that it will
be useful,but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public Licensealong with
the Overlapped Conics Lunar Targeting Program. If not, see <https://www.gnu.org/licenses/>.

**************************************************************************/

#include "Constants.h"
#include "OrbMech.h"
#include <string>
#include <iostream>
#include <fstream>
#include <algorithm>

using namespace MathConstants;

namespace OrbMech
{
	SunMoonEphemerisTable::SunMoonEphemerisTable()
	{
		EPOCH = 0;
		MJD = 0.0;

		for (int i = 0; i < 71; i++)
		{
			for (int j = 0; j < 18; j++)
			{
				data[i][j] = 0.0;
			}
		}
	}

	int DayOfYear(int Y, int M, int D)
	{
		int RefDay;
		int m[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
		double Y_J = (double)Y + 0.001;
		double J = Y_J - 1960.0;
		int K = (int)(J / 4);
		J = floor(J);
		if (((int)J) == 4 * K)
		{
			m[1] = 29;
		}
		double T = (double)D + 0.5;
		J = floor(T);
		double T_apo = (double)M - 0.5;
		K = (int)T_apo;
		RefDay = (int)J;

		if (K != 0)
		{
			for (int i = 0; i < K; i++)
			{
				RefDay += m[i];
			}
		}
		return RefDay;
	}

	double TJUDAT(int Y, int M, int D)
	{
		int Y_apo = Y - 1900;
		int TMM[] = { 0,31,59,90,120,151,181,212,243,273,304,334 };

		int Z = Y_apo / 4;
		if (Y_apo % 4 == 0)
		{
			Z = Z - 1;
			for (int i = 2; i < 12; i++)
			{
				TMM[i] += 1;
			}
		}
		return 2415020.5 + (double)(365 * Y_apo + Z + TMM[M - 1] + D - 1);
	}

	double HANGLE(int E, int Y, int D)
	{
		//E - Epoch year
		//Y - Year
		//D - Day

		int XN;
		static const double A = 0.0929;
		static const double B = 8640184.542;
		static const double W1 = 1.720217954160054e-2;
		double C, T, DE, BHA, DI, DELTA;

		XN = (E - 1901) / 4;
		C = -86400.0 * (double)(E - 1900) - 74.164;
		T = 2 * C / (-B - sqrt(B * B - 4 * A * C));
		DE = 36525.0 * T - 365.0 * (double)(E - 1900) + 0.5 - (double)XN;
		if (Y == E)
		{
			DI = D;
		}
		else
		{
			int X = Y % 4;
			if (X == 0)
			{
				DI = D - 366.0;
			}
			else
			{
				DI = D - 365.0;
			}
		}
		DELTA = DI - DE;
		BHA = PI2 / 3.6 + W1 * DELTA;
		return BHA;
	}

	int InitializeEphemerides(int Epoch, double MJD, SunMoonEphemerisTable& table)
	{
		// Ephemerides path
		std::string path = "../data/Ephemerides/";

		table.EPOCH = Epoch;

		//Table starts 5 days before input MJD
		table.MJD = MJD - 5.0;

		//Open ephemerides files

		std::string line;

		char Buff[128];
		snprintf(Buff, 128, "%sMoonEphemeris%d.txt", path.c_str(), Epoch);

		std::ifstream moonfile(Buff);
		if (!moonfile.is_open()) return 1;

		//Go to second line
		std::getline(moonfile, line);
		std::getline(moonfile, line);

		double MJD0;
		if (sscanf_s(line.c_str(), "%lf", &MJD0) != 1) return 1;

		//Calculate first line of ephemerides to read
		int num = 2 * (int)(table.MJD - MJD0);

		int line_no = 0;
		while (line_no != num && std::getline(moonfile, line)) {
			++line_no;
		}

		for (int i = 0; i < 71; i++)
		{
			std::getline(moonfile, line);
			if (sscanf_s(line.c_str(), "%lf %lf %lf %lf %lf %lf", &table.data[i][3], &table.data[i][4], &table.data[i][5], &table.data[i][6], &table.data[i][7], &table.data[i][8]) != 6)
			{
				return 2;
			}
		}

		moonfile.close();

		//Read Sun ephemeris
		snprintf(Buff, 128, "%sSolarEphemeris%d.txt", path.c_str(), Epoch);

		std::ifstream sunfile(Buff);
		if (!sunfile.is_open()) return 1;

		//Go to second line
		std::getline(sunfile, line);
		std::getline(sunfile, line);

		if (sscanf_s(line.c_str(), "%lf", &MJD0) != 1) return 1;

		//Calculate first line of ephemerides to read
		num = 2 * (int)(table.MJD - MJD0);

		line_no = 0;
		while (line_no != num && std::getline(sunfile, line)) {
			++line_no;
		}

		for (int i = 0; i < 71; i++)
		{
			std::getline(sunfile, line);
			if (sscanf_s(line.c_str(), "%lf %lf %lf", &table.data[i][0], &table.data[i][1], &table.data[i][2]) < 3)
			{
				return 2;
			}
		}

		sunfile.close();

		//Read Moon libration matrix

		snprintf(Buff, 128, "%sMoonLibration%d.txt", path.c_str(), Epoch);

		std::ifstream moonlibfile(Buff);
		if (!moonlibfile.is_open()) return 1;

		//Go to second line
		std::getline(moonlibfile, line);
		std::getline(moonlibfile, line);

		if (sscanf_s(line.c_str(), "%lf", &MJD0) != 1) return 1;

		//Calculate first line of ephemerides to read
		num = 2 * (int)(table.MJD - MJD0);

		line_no = 0;
		while (line_no != num && std::getline(moonlibfile, line)) {
			++line_no;
		}

		for (int i = 0; i < 71; i++)
		{
			std::getline(moonlibfile, line);
			if (sscanf_s(line.c_str(), "%lf %lf %lf %lf %lf %lf %lf %lf %lf", &table.data[i][9], &table.data[i][10], &table.data[i][11],
				&table.data[i][12], &table.data[i][13], &table.data[i][14], &table.data[i][15], &table.data[i][16], &table.data[i][17]) < 9)
			{
				return 2;
			}
		}

		moonlibfile.close();

		return 0;
	}

	bool JPLEPH(const SunMoonEphemerisTable& table, double GMTBASE, int IND, double HOUR, VECTOR3* R_EM, VECTOR3* V_EM, VECTOR3* R_ES, MATRIX3* PNL)
	{
		//INPUTS:
		//IND: 1 = Sun and Moon ephemerides. 2 = all data. 3 = all Moon data. 4 = Moon ephemerides. 5 = libration matrix only
		double T, C[6];
		int i, j, k;

		//T is 0 to 1, from last to next 12 hour interval
		T = (HOUR - floor(HOUR / 12.0) * 12.0) / 12.0;
		C[0] = -((T + 1.0) * T * (T - 1.0) * (T - 2.0) * (T - 3.0)) / 120.0;
		C[1] = ((T + 2.0) * T * (T - 1.0) * (T - 2.0) * (T - 3.0)) / 24.0;
		C[2] = -((T + 2.0) * (T + 1.0) * (T - 1.0) * (T - 2.0) * (T - 3.0)) / 12.0;
		C[3] = ((T + 2.0) * (T + 1.0) * T * (T - 2.0) * (T - 3.0)) / 12.0;
		C[4] = -((T + 2.0) * (T + 1.0) * T * (T - 1.0) * (T - 3.0)) / 24.0;
		C[5] = ((T + 2.0) * (T + 1.0) * T * (T - 1.0) * (T - 2.0)) / 120.0;

		//Calculate MJD from GMT
		double MJD = GMTBASE + HOUR / 24.0;
		//Calculate position of time in array
		i = (int)((MJD - table.MJD) * 2.0);
		//Calculate starting point in the array
		j = i - 2;
		//Is time contained in Sun/Moon data array?
		if (j < 0 || j > 65) return true; //Error return

		double x[18] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
		bool des[4] = { false, false, false, false };

		//Which data to get?
		switch (abs(IND))
		{
		case 1:
			des[0] = des[1] = des[2] = true;
			break;
		case 2:
			des[0] = des[1] = des[2] = des[3] = true;
			break;
		case 3:
			des[1] = des[2] = des[3] = true;
			break;
		case 4:
			des[1] = des[2] = true;
			break;
		case 5:
			des[3] = true;
			break;
		default:
			return true; //Error return
		}

		for (k = 0; k < 18; k++)
		{
			if (k < 3)
			{
				//Sun position
				if (des[0] == false) continue;
			}
			else if (k < 6)
			{
				//Moon position
				if (des[1] == false) continue;
			}
			else if (k < 9)
			{
				//Moon velocity
				if (des[2] == false) continue;
			}
			else
			{
				//Moon libration
				if (des[3] == false) break;
			}
			x[k] = C[0] * table.data[j][k] + C[1] * table.data[j + 1][k] + C[2] * table.data[j + 2][k] + C[3] * table.data[j + 3][k] + C[4] * table.data[j + 4][k] + C[5] * table.data[j + 5][k];
		}
		if (des[0] && R_ES)
		{
			*R_ES = _V(x[0], x[1], x[2]);
		}
		if (des[1] && R_EM)
		{
			*R_EM = _V(x[3], x[4], x[5]);
		}
		if (des[2] && V_EM)
		{
			*V_EM = _V(x[6], x[7], x[8]);
		}
		if (des[3] && PNL)
		{
			*PNL = _M(x[9], x[10], x[11], x[12], x[13], x[14], x[15], x[16], x[17]);
		}

		return false;
	}

	void latlong_from_r(VECTOR3 R, double& lat, double& lng)
	{
		VECTOR3 u;

		u = unit(R);
		lat = atan2(u.z, sqrt(u.x * u.x + u.y * u.y));
		lng = atan2(u.y, u.x);
	}

	VECTOR3 r_from_latlong(double lat, double lng)
	{
		return _V(cos(lng) * cos(lat), sin(lng) * cos(lat), sin(lat));
	}

	VECTOR3 TVECT(VECTOR3 a, VECTOR3 b, double alpha, double gamma)
	{
		// INPUTS:
		// a: Input unit vector
		// b: Input unit vector
		// alpha: Angle between a and b, measured positive when the direction from a to b is counter-clockwise
		// gamma: Angle from a to c, measured positive when the direction from a to c is counter-clockwise
		VECTOR3 Y_apo, y_unit, c;
		double y_apo;

		Y_apo = b - a * cos(alpha);
		y_apo = length(Y_apo);
		alpha = fmod(alpha, PI2);
		if (alpha < 0)
		{
			alpha += PI2;
		}
		y_unit = Y_apo / y_apo * sign(PI - alpha);
		c = a * cos(gamma) + y_unit * sin(gamma);
		return c;
	}

	MATRIX3 EMP_Matrix(VECTOR3 R, VECTOR3 V)
	{
		VECTOR3 X_EMP, Y_EMP, Z_EMP;

		X_EMP = -unit(R);
		Z_EMP = unit(crossp(R, V));
		Y_EMP = crossp(Z_EMP, X_EMP);
		return _M(X_EMP.x, X_EMP.y, X_EMP.z, Y_EMP.x, Y_EMP.y, Y_EMP.z, Z_EMP.x, Z_EMP.y, Z_EMP.z);
	}

	void PICSSC(bool vecinp, VECTOR3& R, VECTOR3& V, double& r, double& v, double& lat, double& lng, double& gamma, double& azi)
	{
		if (vecinp)
		{
			r = length(R);
			lat = asin(R.z / r);
			lng = atan2(R.y, R.x);
			if (lng < 0)
			{
				lng += PI2;
			}
			VECTOR3 TEMP = mul(_M(cos(lng) * cos(lat), sin(lng) * cos(lat), sin(lat), -sin(lng), cos(lng), 0, -sin(lat) * cos(lng), -sin(lat) * sin(lng), cos(lat)), V);
			v = length(TEMP);
			gamma = asin(TEMP.x / v);
			azi = atan2(TEMP.y, TEMP.z);
			if (azi < 0)
			{
				azi += PI2;
			}
		}
		else
		{
			R = _V(cos(lat) * cos(lng), cos(lat) * sin(lng), sin(lat)) * r;
			V = mul(_M(cos(lat) * cos(lng), -sin(lng), -sin(lat) * cos(lng), cos(lat) * sin(lng), cos(lng), -sin(lat) * sin(lng), sin(lat), 0, cos(lat)), _V(sin(gamma), cos(gamma) * sin(azi), cos(gamma) * cos(azi)) * v);
		}
	}

	double timetoperi(VECTOR3 R, VECTOR3 V, double mu)
	{
		VECTOR3 H;
		double r, v, eps, ainv, p, e, PER, h, dt;

		r = length(R);
		v = length(V);
		eps = v * v / 2.0 - mu / r;

		H = crossp(R, V);
		h = length(H);

		ainv = 2.0 / r - v * v / mu;
		p = h * h / mu;

		PITFPC(mu, 0, ainv, p, r, dt, PER, e);
		return dt;
	}

	void PITFPC(double MU, int K, double AINV, double p, double rad, double& TIME, double& PER, double& e)
	{
		// INPUT:
		// MU: gravitational constant
		// K: outward leg (0.) and return lef (1.) flag
		// AINV: inverse of semimajor axis
		// p: semi-latus rectum
		// rad: radial distance from focus
		// OUTPUT:
		// TIME: Time from periapsis to the desired radial distance
		// PER: Orbital period, only calculated if orbit is elliptic
		// e = Eccentricity

		const double tol = 1e-12;

		//Calculate eccentricity
		e = sqrt(1.0 - p * AINV);
		//Set period to zero
		PER = 0.0;

		if (e > (1.0 + tol))
		{
			//Hyperbolic
			double coshE, a, E;

			a = 1.0 / AINV;
			coshE = 1.0 / e * (1.0 - rad * AINV);
			E = log(coshE + sqrt(coshE * coshE - 1.0));
			TIME = a * sqrt(abs(a) / MU) * (E - e * (exp(E) - exp(-E)) / 2.0);
		}
		else if (e < (1.0 - tol))
		{
			//Elliptical
			double a, E;

			a = 1.0 / AINV;
			E = acos(1.0 / e * (1.0 - rad * AINV));
			PER = PI2 * a * sqrt(a / MU);
			TIME = a * sqrt(a / MU) * (E - e * sin(E));
		}
		else
		{
			//Parabolic
			double eta_apo, TEMP1;

			//Calculate true anomaly at given distance r
			eta_apo = acos(p / rad - 1.0);
			//Temporary variable
			TEMP1 = tan(eta_apo / 2.0);
			//Time
			TIME = p / 2.0 * sqrt(p / MU) * (TEMP1 + 1.0 / 3.0 * pow(TEMP1, 3.0));
		}

		if (K != 0)
		{
			TIME = -TIME;
		}
	}

	void KEPLER(VECTOR3 R1, VECTOR3 V1, double t, double mu, VECTOR3& R2, VECTOR3& V2)
	{
		if (t == 0.0)
		{
			R2 = R1;
			V2 = V1;
			return;
		}

		VECTOR3 R1U, V1U;
		double Q, r1, v1, cos_alpha, v12, cot_alpha, A, P, x_min, X, x_max, ERR0, X0, Arg;
		double SArg, CArg, s1, s2, XZN, C1, C2, T, ERRt, dx, r2, Arg1, ERR;
		int ITG, ITX, ITXK;

		const double eps_t = 1e-12;
		const double eps_stumpff = 1e-9;

		Q = t / abs(t);
		t = Q * t;
		V1 = V1 * Q;
		dx = 1.0;
		ITG = 0;
		r1 = length(R1);
		v1 = length(V1);
		R1U = R1 / r1;
		V1U = V1 / v1;
		cos_alpha = dotp(R1U, V1U);
		v12 = dotp(V1, V1);
		if ((1.0 - abs(cos_alpha)) < 0.0001)
		{
			cot_alpha = 10000.0 * cos_alpha / abs(cos_alpha);
		}
		else
		{
			cot_alpha = cos_alpha / sqrt(1.0 - cos_alpha * cos_alpha);
		}
		A = 2.0 - v1 * v1 * r1 / mu;
		P = v1 * v1 * r1 / (mu * (1.0 + cot_alpha * cot_alpha));
		x_min = 0.0;
		X = x_min;
		if (abs(A) > 1e-6)
		{
			if (A > 0.0)
			{
				x_max = PI2 / sqrt(A);
				// Modify for multiple revs
				double ainv = A / r1;
				double Period = PI2 * sqrt(1.0 / (ainv * ainv * ainv * mu));
				t = fmod(t, Period);
			}
			else
			{
				x_max = 4.0 * PI / sqrt(abs(A));
			}
		}
		else
		{
			x_max = 10000.0;
		}
		ITX = 0;
		ITXK = 0;
		ERR0 = 0;
		X0 = 0.1 * (x_min + x_max);
		while (true)
		{
			Arg = X * X * A;
			ITXK++;
			if (X == 0.0)
			{
				SArg = 1.0 / 6.0;
				CArg = 0.5;
			}
			else
			{
				SArg = 1.0 / 6.0;
				s2 = SArg;
				XZN = 3.0;
				while (true)
				{
					s1 = -Arg / ((XZN + 1.0) * (XZN + 2.0));
					s2 = s2 * s1;
					if (abs(s2) < eps_stumpff) break;
					SArg = SArg + s2;
					XZN += 2.0;
				}
				CArg = 0.5;
				C2 = CArg;
				XZN = 2.0;
				while (true)
				{
					C1 = -Arg / ((XZN + 1.0) * (XZN + 2.0));
					C2 = C2 * C1;
					if (abs(C2) < eps_stumpff) break;
					CArg = CArg + C2;
					XZN += 2.0;
				}
			}
			T = (X * X * sqrt(P) * CArg * cot_alpha + (1.0 - A) * X * X * X * SArg + X) * sqrt(r1 * r1 * r1 / mu);
			ERRt = T - t;
			if (abs(ERRt) < eps_t || dx == 0.0 || ITXK > 100)
			{
				break;
			}
			ERR = ERRt;
			dx = -ERR * (X - X0) / (ERR - ERR0);
			if (dx == 0.0) break;
			X0 = X;
			X = X + dx;
			ERR0 = ERR;
			if (X < 0)
			{
				X = (X0 + x_min) / 2.0;
			}
			if (X > x_max)
			{
				X = (X0 + x_max) / 2.0;
			}
		}
		// Output calculations
		Arg = 1.0 - X * X * CArg;
		Arg1 = t - X * X * X * SArg * sqrt(r1 * r1 * r1 / mu);
		R2 = R1 * Arg + V1 * Arg1;
		r2 = length(R2);
		Arg = X / r2 * sqrt(mu / r1) * (SArg * X * X * A - 1.0);
		Arg1 = 1.0 - r1 / r2 * X * X * CArg;
		V2 = (R1 * Arg + V1 * Arg1) * Q;
	}

	void ELEMENTS(VECTOR3 R, VECTOR3 V, double mu, double& SMA, double& ECC, double& INC, double& RAN, double& APF, double& TA)
	{
		VECTOR3 H, K, N, E, EU, NU, HU, RU;
		double r, v, eps;

		const double tol = 1e-6;

		r = length(R);
		v = length(V);
		RU = R / r;

		H = crossp(R, V);
		HU = unit(H);
		E = crossp(V, H) / mu - R / r;
		K = _V(0, 0, 1);
		N = unit(crossp(K, H));
		NU = unit(N);

		ECC = length(E);
		EU = E / ECC;

		eps = v * v / 2.0 - mu / r;

		if (abs(ECC - 1.0) < tol)
		{
			SMA = 0.0;
		}
		else
		{
			SMA = -mu / (2.0 * eps);
		}
		INC = acos(HU.z);
		RAN = acos(NU.x);
		if (N.y < 0.0)
		{
			RAN = PI2 - RAN;
		}

		if (ECC < tol)
		{
			APF = TA = 0.0;
		}
		else
		{
			APF = acos(dotp(NU, EU));
			if (E.z < 0.0)
			{
				APF = PI2 - APF;
			}
			TA = acos(dotp(EU, RU));
			if (dotp(R, V) < 0.0)
			{
				TA = PI2 - TA;
			}
		}
	}

	void STATEVECTOR(double a, double e, double incl, double RA, double w, double TA, double mu, VECTOR3& R, VECTOR3& V)
	{
		MATRIX3 R3_W, R1_i, R3_w, R2, Q_Xp;
		VECTOR3 rp, vp;
		double p, h, rp_factor, vp_factor;

		p = a * (1.0 - e * e);
		h = sqrt(p * mu);

		rp_factor = h * h / (mu * (1.0 + e * cos(TA)));
		rp.x = rp_factor * cos(TA);
		rp.y = rp_factor * sin(TA);
		rp.z = 0;

		vp_factor = mu / h;
		vp.x = -vp_factor * sin(TA);
		vp.y = vp_factor * (e + cos(TA));
		vp.z = 0;

		R3_W = _M(cos(RA), sin(RA), 0.0, -sin(RA), cos(RA), 0.0, 0.0, 0.0, 1.0);
		R1_i = _M(1, 0, 0, 0, cos(incl), sin(incl), 0, -sin(incl), cos(incl));
		R3_w = _M(cos(w), sin(w), 0, -sin(w), cos(w), 0, 0, 0, 1);
		R2 = mul(R3_w, R1_i);
		Q_Xp = mul(R2, R3_W);

		R = tmul(Q_Xp, rp);
		V = tmul(Q_Xp, vp);
	}

	void BURN(VECTOR3 R, VECTOR3 V, double dv, double dgamma, double dpsi, double& dv_R, VECTOR3& RF, VECTOR3& VF)
	{
		double r, v;
		RF = R;

		r = length(R);
		v = length(V);

		VECTOR3 Rdot1, Rdot2;
		double d, h;

		d = dotp(R, V);
		h = length(crossp(R, V));
		Rdot1 = V * cos(dgamma) + (R * v * v - V * d) / h * sin(dgamma);
		Rdot2 = R * 2.0 * dotp(R, Rdot1) / r / r * pow(sin(dpsi / 2.0), 2) + Rdot1 * cos(dpsi) - crossp(R, Rdot1) / r * sin(dpsi);
		VF = Rdot2 * (1.0 + dv / v);
		dv_R = sqrt(dv * dv + 4.0 * v * (v + dv) * (pow(sin(dgamma / 2.0), 2) + (h * h * cos(dgamma) - h * d * sin(dgamma)) / (r * r * v * v) * pow(sin(dpsi / 2.0), 2)));
	}

	void rv_from_r0v0_ta(VECTOR3 R0, VECTOR3 V0, double dtheta, double mu, VECTOR3& R, VECTOR3& V)
	{
		double h, r0, vr0, s, c, r, f, g, fdot, gdot;

		// Angular momentum
		h = length(crossp(R0, V0));
		// Initial radius
		r0 = length(R0);
		// Radial rate
		vr0 = dotp(V0, R0) / r0;
		// Sine and cosine of delta true anomaly
		s = sin(dtheta);
		c = cos(dtheta);
		// Final radius
		r = h * h / mu / (1.0 + (h * h / mu / r0 - 1.0) * c - h * vr0 * s / mu);
		// F and g
		f = 1.0 - mu * r * (1.0 - c) / (h * h);
		g = r * r0 * s / h;
		// F-dot and G-dot
		fdot = mu / h * (vr0 / h * (1.0 - c) - s / r0);
		gdot = 1.0 - mu * r0 / (h * h) * (1.0 - c);
		// Final state vector
		R = R0 * f + V0 * g;
		V = R0 * fdot + V0 * gdot;
	}

	void SolveQuartic(double* A, double* R, int& N)
	{
		double a, b, c, d, e, p, q, delta, delta0, delta1, S;

		a = A[0];
		b = A[1];
		c = A[2];
		d = A[3];
		e = A[4];

		p = (8.0 * a * c - 3.0 * b * b) / (8.0 * a * a);
		q = (b * b * b - 4.0 * a * b * c + 8.0 * a * a * d) / (8.0 * a * a * a);

		delta0 = c * c - 3.0 * b * d + 12.0 * a * e;
		delta1 = 2.0 * c * c * c - 9.0 * b * c * d + 27.0 * b * b * e + 27.0 * a * d * d - 72.0 * a * c * e;

		delta = (delta1 * delta1 - 4.0 * delta0 * delta0 * delta0) / (-27.0);

		if (delta > 0)
		{
			double P, D;

			P = 8.0 * a * c - 3.0 * b * b;
			D = 64.0 * a * a * a * e - 16.0 * a * a * c * c + 16.0 * a * b * b * c - 16.0 * a * a * b * d - 3.0 * b * b * b * b;
			if (P < 0 && D < 0)
			{
				N = 4;

				double x1, x2, x3, x4, phi;

				phi = acos(delta1 / (2.0 * sqrt(delta0 * delta0 * delta0)));
				S = 0.5 * sqrt(-2.0 / 3.0 * p + 2.0 / 3.0 / a * sqrt(delta0) * cos(phi / 3.0));

				x1 = -b / 4.0 / a - S + 0.5 * sqrt(-4.0 * S * S - 2.0 * p + q / S);
				x2 = -b / 4.0 / a - S - 0.5 * sqrt(-4.0 * S * S - 2.0 * p + q / S);
				x3 = -b / 4.0 / a + S + 0.5 * sqrt(-4.0 * S * S - 2.0 * p - q / S);
				x4 = -b / 4.0 / a + S - 0.5 * sqrt(-4.0 * S * S - 2.0 * p - q / S);

				if (x4 < x2)
				{
					R[0] = x4;

					if (x3 < x2)
					{
						R[1] = x3;
						R[2] = x2;
						R[3] = x1;
					}
					else
					{
						R[1] = x2;

						if (x3 < x1)
						{
							R[2] = x3;
							R[3] = x1;
						}
						else
						{
							R[2] = x1;
							R[3] = x3;
						}
					}
				}
				else
				{
					R[0] = x2;

					if (x1 < x4)
					{
						R[1] = x1;
						R[2] = x4;
						R[3] = x3;
					}
					else
					{
						R[1] = x4;

						if (x1 < x3)
						{
							R[2] = x1;
							R[3] = x3;
						}
						else
						{
							R[2] = x3;
							R[3] = x1;
						}
					}
				}
			}
			else
			{
				N = 0;
			}
		}
		else
		{
			N = 2;

			double Q;

			Q = pow((delta1 + sqrt(-27.0 * delta)) / 2.0, 1.0 / 3.0);
			S = 0.5 * sqrt(-2.0 / 3.0 * p + 1.0 / 3.0 / a * (Q + delta0 / Q));

			if (-4.0 * S * S - 2.0 * p + q / S > 0)
			{
				R[0] = -b / 4.0 / a - S - 0.5 * sqrt(-4.0 * S * S - 2.0 * p + q / S);
				R[1] = -b / 4.0 / a - S + 0.5 * sqrt(-4.0 * S * S - 2.0 * p + q / S);
				R[2] = -b / 4.0 / a + S;
				R[3] = 0.5 * sqrt((-1.0) * (-4.0 * S * S - 2.0 * p - q / S));
			}
			else
			{
				R[0] = -b / 4.0 / a + S - 0.5 * sqrt(-4.0 * S * S - 2.0 * p - q / S);
				R[1] = -b / 4.0 / a + S + 0.5 * sqrt(-4.0 * S * S - 2.0 * p - q / S);
				R[2] = -b / 4.0 / a - S;
				R[3] = 0.5 * sqrt((-1.0) * (-4.0 * S * S - 2.0 * p + q / S));
			}
		}
	}

	double acos2(double _X)
	{
		return acos(std::min(1.0, std::max(-1.0, _X)));
	}

	double XDOTX2(VECTOR3 a, VECTOR3 b, double DIFG)
	{
		//Calculate alpha given a, b, and DIFG

		double alpha, k;

		alpha = acos2(dotp(unit(a), unit(b)));
		k = DIFG * (a.x * b.y - a.y * b.x);
		if (k < 0)
		{
			alpha = PI2 - alpha;
		}
		return alpha;
	}

	void LUPInvert(double** A, int* P, int N, double** IA) {

		for (int j = 0; j < N; j++) {
			for (int i = 0; i < N; i++) {
				if (P[i] == j)
					IA[i][j] = 1.0;
				else
					IA[i][j] = 0.0;

				for (int k = 0; k < i; k++)
					IA[i][j] -= A[i][k] * IA[k][j];
			}

			for (int i = N - 1; i >= 0; i--) {
				for (int k = i + 1; k < N; k++)
					IA[i][j] -= A[i][k] * IA[k][j];

				IA[i][j] = IA[i][j] / A[i][i];
			}
		}
	}

	int LUPDecompose(double** A, int N, double Tol, int* P)
	{

		int i, j, k, imax;
		double maxA, * ptr, absA;

		for (i = 0; i <= N; i++)
			P[i] = i; //Unit permutation matrix, P[N] initialized with N

		for (i = 0; i < N; i++) {
			maxA = 0.0;
			imax = i;

			for (k = i; k < N; k++)
				if ((absA = fabs(A[k][i])) > maxA) {
					maxA = absA;
					imax = k;
				}

			if (maxA < Tol)
			{
				return 0; //failure, matrix is degenerate
			}

			if (imax != i) {
				//pivoting P
				j = P[i];
				P[i] = P[imax];
				P[imax] = j;

				//pivoting rows of A
				ptr = A[i];
				A[i] = A[imax];
				A[imax] = ptr;

				//counting pivots starting from N (for determinant)
				P[N]++;
			}

			for (j = i + 1; j < N; j++) {
				A[j][i] /= A[i][i];

				for (k = i + 1; k < N; k++)
					A[j][k] -= A[j][i] * A[i][k];
			}
		}

		return 1;  //decomposition done
	}

	void LeastSquares(double* x, double* y, int n, int m, double* beta)
	{
		// INPUTS:
		// x = X-array
		// y = Y-array
		// n = Size of x and y
		// m = Order of resulting polynomial
		// OUTPUTS:
		// beta = Polynomial coefficients

		int i, j, k;

		double** X = new double* [n];
		for (i = 0; i < n; i++)
		{
			X[i] = new double[m];
		}

		double** XTX = new double* [m];
		double** XTXI = new double* [m];
		for (i = 0; i < m; i++)
		{
			XTX[i] = new double[m];
			XTXI[i] = new double[m];
		}

		double** XTXIXT = new double* [m];
		for (i = 0; i < m; i++)
		{
			XTXIXT[i] = new double[n];
		}
		int* P = new int[m + 1];

		//Get X matrix (n x m)
		for (i = 0; i < n; i++)
		{
			for (j = 0; j < m; j++)
			{
				X[i][j] = pow(x[i], j);
			}
		}

		//Get XTX matrix (m x m)
		for (i = 0; i < m; i++)
		{
			for (j = 0; j < m; j++)
			{
				XTX[i][j] = 0.0;

				for (k = 0; k < n; k++)
				{
					XTX[i][j] += X[k][i] * X[k][j];
				}
			}
		}

		//Invert XTX (m x m)
		LUPDecompose(XTX, m, 0.0, P);
		LUPInvert(XTX, P, m, XTXI);

		//Multiply with XT (m x n)
		for (i = 0; i < m; i++)
		{
			for (j = 0; j < n; j++)
			{
				XTXIXT[i][j] = 0.0;

				for (k = 0; k < m; k++)
				{
					XTXIXT[i][j] += XTXI[k][i] * X[j][k];
				}
			}
		}

		//Get vector
		for (i = 0; i < m; i++)
		{
			beta[i] = 0.0;
			for (j = 0; j < n; j++)
			{
				beta[i] += XTXIXT[i][j] * y[j];
			}
		}

		delete[] X;
		delete[] XTX;
		delete[] XTXI;
		delete[] XTXIXT;
		delete[] P;
	}

	std::string FixedWidthString(std::string str, unsigned len)
	{
		if (str.length() > len) return str;

		std::string str2;
		for (unsigned i = 0; i < len - str.length(); i++)
		{
			str2.append(" ");
		}
		str2.append(str);
		return str2;
	}

	void SStoHHMMSS(double time, int& hours, int& minutes, double& seconds)
	{
		double mins;

		hours = (int)trunc(time / 3600.0);
		mins = fmod(time / 60.0, 60.0);
		minutes = (int)trunc(mins);
		seconds = (mins - minutes) * 60.0;
	}

	template <typename T> int sign(T val) {
		return (T(0) < val) - (val < T(0));
	}

	void normalizeAngle(double& a, bool positive)
	{
		a = fmod(a, PI2);
		if (a < 0)
			a += PI2;
		if (!positive)
		{
			if (a > PI)
			{
				a -= PI2;
			}
		}
	}

	double cot(double x)
	{
		return cos(x) / sin(x);
	}

	Lambert::Lambert()
	{
		r1 = r2 = A = mu = 0.0;
	}

	void Lambert::Solve(VECTOR3 R1, VECTOR3 R2, double dt, bool prog, double mu, VECTOR3& V1, VECTOR3& V2)
	{
		VECTOR3 c12, R1u, R2u;
		double theta, z, tol, ratio, f, g, gdot;
		int nmax, n;

		this->mu = mu;

		r1 = length(R1);
		r2 = length(R2);

		R1u = R1 / r1;
		R2u = R2 / r2;

		c12 = crossp(R1, R2);
		theta = acos(dotp(R1u, R2u));

		if (prog)
		{
			if (c12.z <= 0.0)
			{
				theta = PI2 - theta;
			}
		}
		else
		{
			if (c12.z >= 0.0)
			{
				theta = PI2 - theta;
			}
		}

		A = sin(theta) * sqrt(r1 * r2 / (1.0 - cos(theta)));
		z = 1.0; // Changed from -100
		while (F(z, dt) < 0.0)
		{
			z = z + 0.1;
		}

		tol = 1.e-8;
		nmax = 5000;

		ratio = 1.0;
		n = 0;

		while (abs(ratio) > tol && n <= nmax)
		{
			n = n + 1;
			ratio = F(z, dt) / dFdz(z);
			z = z - ratio;
		}

		f = 1.0 - y(z) / r1;
		g = A * sqrt(y(z) / mu);
		gdot = 1.0 - y(z) / r2;

		V1 = (R2 - R1 * f) * 1.0 / g;
		V2 = (R2 * gdot - R1) * 1.0 / g;
	}

	double Lambert::y(double z) const
	{
		return r1 + r2 + A * (z * S(z) - 1.0) / sqrt(C(z));
	}

	double Lambert::F(double z, double t) const
	{
		return pow(y(z) / C(z), 1.5) * S(z) + A * sqrt(y(z)) - sqrt(mu) * t;
	}

	double Lambert::dFdz(double z) const
	{
		if (z == 0.0)
		{
			return sqrt(2.0) / 40.0 * pow(y(0.0), 1.5) + A / 8.0 * (sqrt(y(0.0)) + A * sqrt(1.0 / 2.0 / y(0.0)));
		}
		return pow(y(z) / C(z), 1.5) * (1.0 / 2.0 / z * (C(z) - 3.0 * S(z) / 2.0 / C(z))
			+ 3.0 * pow(S(z), 2) / 4.0 / C(z)) + A / 8.0 * (3.0 * S(z) / C(z) * sqrt(y(z)) + A * sqrt(C(z) / y(z)));
	}

	double Lambert::C(double z) const
	{
		if (z > 0.0)
		{
			return (1.0 - cos(sqrt(z))) / z;
		}
		else if (z < 0.0)
		{
			return (cosh(sqrt(-z)) - 1.0) / (-z);
		}
		return 1.0 / 2.0;
	}

	double Lambert::S(double z) const
	{
		if (z > 0.0)
		{
			return (sqrt(z) - sin(sqrt(z))) / pow(sqrt(z), 3);
		}
		else if (z < 0.0)
		{
			return (sinh(sqrt(-z)) - sqrt(-z)) / pow(sqrt(-z), 3);
		}
		return 1.0 / 6.0;
	}
}