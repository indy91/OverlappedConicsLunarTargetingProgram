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

#include <cmath>
#include <string>
#include "VectorMath.h"

namespace OrbMech
{
	struct SunMoonEphemerisTable
	{
		SunMoonEphemerisTable();

		int EPOCH;
		//MJD of first entry
		double MJD;
		//71 sets of data, 12 hours apart, covering 35 days, starting 5 days before midnight of launch day
		//0-2: Sun position vector (Er), 3-5: Moon position vector (Er), 6-8: Moon velocity vector (Er/hr), 9-17: Moon libration matrix (MCT to MCI)
		double data[71][18];
	};

	// Calculate day in year of launch from year, month, day
	int DayOfYear(int Y, int M, int D);
	// Julian date from year, month, day
	double TJUDAT(int Y, int M, int D);
	// Greenwich hour angle from epoch, year, day in year
	double HANGLE(int E, int Y, int D);
	// Initialize ephemerides table
	int InitializeEphemerides(int Epoch, double MJD, SunMoonEphemerisTable& table);
	// Get ephemeris data
	bool JPLEPH(const SunMoonEphemerisTable& table, double GMTBASE, int IND, double HOUR, VECTOR3* R_EM, VECTOR3* V_EM, VECTOR3* R_ES, MATRIX3* PNL);
	// Latitude and longitude from position vector
	void latlong_from_r(VECTOR3 R, double& lat, double& lng);
	// Vector from latitude and longitude
	VECTOR3 r_from_latlong(double lat, double lng);
	// Vector rotation
	VECTOR3 TVECT(VECTOR3 a, VECTOR3 b, double alpha, double gamma);
	// Earth-Moon Plane rotation matrix (MCI to EMP)
	MATRIX3 EMP_Matrix(VECTOR3 R, VECTOR3 V);
	// Spherical coordinates conversion
	void PICSSC(bool vecinp, VECTOR3& R, VECTOR3& V, double& r, double& v, double& lat, double& lng, double& gamma, double& azi);
	// Time from periapsis to radius
	double timetoperi(VECTOR3 R, VECTOR3 V, double mu);
	// Time of flight to radius
	void PITFPC(double MU, int K, double AINV, double p, double rad, double& TIME, double& PER, double& e);
	// Kepler routine
	void KEPLER(VECTOR3 R1, VECTOR3 V1, double dt, double mu, VECTOR3& R2, VECTOR3& V2);
	// Orbital elements from state vector
	void ELEMENTS(VECTOR3 R, VECTOR3 V, double mu, double& SMA, double& ECC, double& INC, double& RAN, double& APF, double& TA);
	// State vector from orbital elements
	void STATEVECTOR(double a, double e, double incl, double RA, double w, double TA, double mu, VECTOR3& R, VECTOR3& V);
	// Simulate impulsive burn
	void BURN(VECTOR3 R, VECTOR3 V, double dv, double dgamma, double dpsi, double& dv_R, VECTOR3& RF, VECTOR3& VF);
	// State vector update through true anomaly
	void rv_from_r0v0_ta(VECTOR3 R0, VECTOR3 V0, double dtheta, double mu, VECTOR3& R, VECTOR3& V);
	void SolveQuartic(double* A, double* R, int& N);
	double XDOTX2(VECTOR3 a, VECTOR3 b, double DIFG);

	// CURVE FITTING
	// Least squares curve fit
	void LeastSquares(double* x, double* y, int n, int m, double* beta);

	// TEXT FORMATTING
	std::string FixedWidthString(std::string str, unsigned len);
	void SStoHHMMSS(double time, int& hours, int& minutes, double& seconds);

	template <typename T> int sign(T val);
	void normalizeAngle(double& a, bool positive = true);
	double cot(double x);

	class Lambert
	{
	public:
		Lambert();
		void Solve(VECTOR3 R1, VECTOR3 R2, double dt, bool prog, double mu, VECTOR3& V1, VECTOR3& V2);
	private:

		double y(double z) const;
		double F(double z, double t) const;
		double dFdz(double z) const;
		double C(double z) const;
		double S(double z) const;

		double r1;
		double r2;
		double A;
		double mu;
	};
}