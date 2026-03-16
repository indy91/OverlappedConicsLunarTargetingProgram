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

#include "../util/Constants.h"
#include "OCLTP.h"

using namespace MathConstants;
using namespace TimeConstants;

namespace OCLTP
{
	OCLTPInputs::OCLTPInputs()
	{
		Profile = 0;
		Year = 0;
		Month = 0;
		Day = 0;
		MULP = 28.608389;
		LAMLP = -80.604333;
		ALP = 72.0;
		HCOP = 100.0;
		HIP = 155.08;
		BETIP = 6.5867;
		EPF1P = 26.49;
		EPF2P = 25.56;
		TPF1P = 0.197911;
		TPF2P = 0.0894056;
		KC = 5; //Pacific, 1st opportunity
		EMPAZP = 270.0;
		TLIENP = -8000000.0;

		HLLSP = 0.0;
		HPCP = 60.0;

		WriteSFP = true;
		WriteLVObjectives = true;
		GeneratePresettings = true;
	}

	OCLTP::OCLTP() : 
		FT2SEC2_to_ER2HR2(pow(0.3048 / 6378165.0 * 3600.0, 2))
	{
		OMU300 = 0.0;
		PI00M = 0.0;
		PI200M = 0.0;
		MUL = SINMUL = COSMUL = 0.0;
		LAML = AL = 0.0;
		IV = COSIV = 0.0;
		XCO = XI = 0.0;
		BETAI = TPF1 = TPF2 = ETPF1 = ETPF2 = THETAL = 0.0;
		MJD0 = GHA = 0.0;
		EMPAZ = 0.0;
		TLIEN = 0.0;
		R_PC = 0.0;
		RADLLS = 0.0;
		DayOfYear = 0;
		sprintf(Buffer, "");
	}

	void OCLTP::MAIN(const OCLTPConstants& cnst, const std::vector<OCLTPInputs>& in, OCLTPOutputs& out)
	{
		JobInit(cnst);

		std::vector<HETLPOutputs> CommonTLIDataArray;

		for (unsigned i = 0; i < in.size(); i++)
		{
			RunInit(in[i]);
			RunCalculation(out);
			if (Status.Data.size() > 0U) return;

			// Store extra data for multi-case
			CommonTLIDataArray.push_back(CommonTLIData);
		}

		// Generate presettings
		if (in[0].GeneratePresettings) GenerateLVDCPresettings(CommonTLIDataArray);

		SetOutput(out, true);
	}

	void OCLTP::MAIN(const OCLTPConstants& cnst, const OCLTPInputs& in, OCLTPOutputs& out)
	{
		JobInit(cnst);
		RunInit(in);

		int Error;

		RunCalculation(out);

		SetOutput(out, false);
	}

	void OCLTP::JobInit(const OCLTPConstants& cnst)
	{
		// Store constants
		constants = cnst;

		// Reset SFP
		SFP.Title = "Skeleton Flight Plan Table";
		SFP.Data.clear();
		// Reset LV Targeting Objectives
		LVTargObjectives.Title = "L/V Targeting Objectives";
		LVTargObjectives.Data.clear();
		LVTargObjectives.Data.push_back("END COMMENTS");
		// Clear timeline
		AbbreviatedTimeline.Title = "Timeline";
		AbbreviatedTimeline.Data.clear();
		AbbreviatedTimeline.Data.push_back("OVERLAPPED CONICS LUNAR TARGETING PROGRAM");
		//
		LVDCPresettings.Title = "LVDC Presettings";
		LVDCPresettings.Data.clear();
	}

	void OCLTP::RunInit(const OCLTPInputs& in)
	{
		// Store inputs
		inputs = in;

		// Clear output data
		DetailedOutput.Title = "Detailed Data";
		DetailedOutput.Data.clear();
		Status.Title = "Status";
		Status.Data.clear();
	}

	void OCLTP::RunCalculation(OCLTPOutputs& out)
	{
		// Assumes constants and inputs have been stored

		// Choose the epoch
		int Epoch = inputs.Year;
		if (inputs.Month >= 7)
		{
			Epoch = Epoch + 1;
		}
		// Calculate day in year of launch
		DayOfYear = OrbMech::DayOfYear(inputs.Year, inputs.Month, inputs.Day);
		// Calculate MJD at midnight preceeding launch
		MJD0 = OrbMech::TJUDAT(inputs.Year, inputs.Month, inputs.Day) - 2400000.5;
		// Calculate Greenwich hour angle
		GHA = OrbMech::HANGLE(Epoch, inputs.Year, DayOfYear);
		// Initialize ephemerides
		if (OrbMech::InitializeEphemerides(Epoch, MJD0, EPHEMERIDES))
		{
			Status.Data.push_back("Error: Could not initialize ephemerides");
			SetOutput(out, false);
			return;
		}

		//Calculate more constants from inputs
		OMU300 = 300.0 * RAD / constants.w_Earth;
		PI00M = PI / constants.w_Earth;
		PI200M = PI2 / constants.w_Earth;
		MUL = inputs.MULP * RAD;
		SINMUL = sin(MUL);
		COSMUL = cos(MUL);
		LAML = inputs.LAMLP * RAD;
		AL = inputs.ALP * RAD;
		COSIV = COSMUL * sin(AL);
		IV = acos(COSIV);
		XCO = constants.R_Earth + inputs.HCOP * NM_TO_ER;
		XI = constants.R_Earth + inputs.HIP * NM_TO_ER;
		BETAI = inputs.BETIP * RAD;
		ETPF1 = inputs.EPF1P * RAD;
		ETPF2 = inputs.EPF2P * RAD;
		TPF1 = inputs.TPF1P;
		TPF2 = inputs.TPF2P;
		EMPAZ = inputs.EMPAZP * RAD;
		TLIEN = inputs.TLIENP * FT2SEC2_to_ER2HR2;

		RADLLS = constants.R_Moon + inputs.HLLSP * NM_TO_ER;
		R_PC = RADLLS + inputs.HPCP * NM_TO_ER;

		if (inputs.Profile < 2)
		{
			// Earth orbit geometry
			if (AL == 0)
			{
				THETAL = 0;
			}
			else if (AL == PI05)
			{
				if (MUL >= 0)
				{
					THETAL = PI05;
				}
				else
				{
					THETAL = PI302;
				}
			}
			else if (AL == PI)
			{
				THETAL = PI;
			}
			else if (AL == PI302)
			{
				if (MUL >= 0)
				{
					THETAL = PI302;
				}
				else
				{
					THETAL = PI05;
				}
			}
			else
			{
				THETAL = atan2(sin(MUL), cos(AL) / sin(AL));

				if (AL > PI)
				{
					THETAL = THETAL + PI;
				}
			}
		}
		else
		{
			// Direct Ascent
			// Combined launch and TLI times/arcs
			ETPF1 = ETPF1 + ETPF2;
			TPF1 = TPF1 + TPF2;
		}

		switch (inputs.Profile)
		{
		case 0: // Flight to lunar encounter with given TLI energy
			Profile1();
			break;
		case 1: // Flyby
			Profile2();
			break;
		case 2: // Direct Ascent, flight to lunar encounter with given TLI energy
			Profile11();
			break;
		case 3: // Direct Ascent, flyby
			Profile12();
			break;
		}
	}

	void OCLTP::Profile1()
	{
		HEOPTOutputs hhout;
		int Error = HEOPT(TLIEN, EMPAZ, R_PC, hhout);

		if (Error)
		{
			PrintErrorCode(Error);
		}
		else
		{
			UpToPericynthionDebugPrint(hhout, false);

			VECTOR3 R_PG, V_PG;
			double t_PG;
			PericynthionToReturnPerigee(hhout.R_PC, hhout.V_PC, hhout.t_PC, R_PG, V_PG, t_PG);
			DetailedOutput.Data.push_back("PERIGEE");
			PrintStateVector(R_PG, V_PG, t_PG, hhout.HETLP_out.t_LO, 0);

			CommonTLIData = hhout.HETLP_out;
		}
	}

	void OCLTP::Profile2()
	{
		FreeReturnTrajectoryOutputs frout;
		int Error = FreeReturnTrajectory(false, EMPAZ, R_PC, frout);

		if (Error)
		{
			PrintErrorCode(Error);
		}
		else
		{
			FreeReturnDebugPrint(frout, false);
			CommonTLIData = frout.HEOPT_out.HETLP_out;
		}
	}

	void OCLTP::Profile11()
	{
		HEOPTOutputs hhout;
		int Error = HEOPT_DA(TLIEN, BETAI, EMPAZ, R_PC, hhout);

		if (Error)
		{
			PrintErrorCode(Error);
		}
		else
		{
			UpToPericynthionDebugPrint(hhout, true);

			VECTOR3 R_PG, V_PG;
			double t_PG;
			PericynthionToReturnPerigee(hhout.R_PC, hhout.V_PC, hhout.t_PC, R_PG, V_PG, t_PG);
			DetailedOutput.Data.push_back("PERIGEE");
			PrintStateVector(R_PG, V_PG, t_PG, hhout.HETLP_out.t_LO, 0);

			CommonTLIData = hhout.HETLP_out;
		}
	}

	void OCLTP::Profile12()
	{
		FreeReturnTrajectoryOutputs frout;
		int Error = FreeReturnTrajectory(true, EMPAZ, R_PC, frout);

		if (Error)
		{
			PrintErrorCode(Error);
		}
		else
		{
			FreeReturnDebugPrint(frout, true);
			CommonTLIData = frout.HEOPT_out.HETLP_out;
		}
	}

	int OCLTP::FreeReturnTrajectory(bool DA, double azimuth, double r_pc, FreeReturnTrajectoryOutputs& out) const
	{
		// Error returns
		// 1-5 = same as HEOPT, 6 = azimuth limits, 7 = no convergence

		HEOPTOutputs sol;
		VECTOR3 R_PG, V_PG;
		double energy, denergy, max_denergy, r_PG_DES, r_PG, energy_last, r_PG_last, t_PG;
		double r, v, lat, lng, gamma, azi;
		int N, NMAX, err;

		energy = -8000000 * FT2SEC2_to_ER2HR2; //Initial guess
		denergy = -50000 * FT2SEC2_to_ER2HR2;
		max_denergy = 1e6 * FT2SEC2_to_ER2HR2;
		N = 0;
		NMAX = 20;

		r_PG_DES = 1.0 + 20.0 * 1852.0 / 6378165.0;

		do
		{
			if (DA)
			{
				// Direct Ascent
				err = HEOPT_DA(energy, BETAI, azimuth, r_pc, sol);
			}
			else
			{
				// Parking Orbit
				err = HEOPT(energy, azimuth, r_pc, sol);
			}
			if (err)
			{
				return err;
			}

			//Overlapped conics from pericynthion to Earth return perigee
			PericynthionToReturnPerigee(sol.R_PC, sol.V_PC, sol.t_PC, R_PG, V_PG, t_PG);
			//Check azimuth limits
			OrbMech::PICSSC(true, R_PG, V_PG, r, v, lat, lng, gamma, azi);
			//double SMA, ECC, INC, RAN, APF, TA;
			//OrbMech::ELEMENTS(R_PG, V_PG, constants.mu_Earth, SMA, ECC, INC, RAN, APF, TA);
			if (azi < 0.0 || azi > PI)
			{
				return 6;
			}

			r_PG = length(R_PG);

			if (N > 0)
			{
				denergy = (r_PG_DES - r_PG) * (energy_last - energy) / (r_PG_last - r_PG);
				if (abs(denergy) > max_denergy)
				{
					denergy = OrbMech::sign(denergy) * max_denergy;
				}
			}

			energy_last = energy;
			r_PG_last = r_PG;

			//denergy
			energy = energy + denergy;

			N = N + 1;
		} while (N < NMAX && abs(r_PG - r_PG_DES) > constants.EPSP);

		if (N >= NMAX)
		{
			//Ran out of iterations
			return 7;
		}

		out.HEOPT_out = sol;
		out.R_PG = R_PG;
		out.V_PG = V_PG;
		out.t_PG = t_PG;

		return 0;
	}

	int OCLTP::HEOPT(double energy, double azimuth, double r_pc, HEOPTOutputs& out) const
	{
		// Error returns:
		// 1-4 = same as HETLP, 5 = no convergence

		HETLPOutputs sol;
		VECTOR3 R_i_old, R_i_star, DR, r_e, v_e, offset;
		double dpos, t_e;
		int N, err;

		N = 0;
		offset = _V(0, 0, 0);

		while (true)
		{
			//Design trajectory
			err = HETLP(energy, offset, sol);
			if (err)
			{
				return err;
			}
			//Save old geocentric pseudostate
			R_i_old = sol.R_i;
			//Calculate updated target position
			if (CalculateTargetVectorForFlyby(sol.R_i, sol.V_i, sol.t_i, azimuth, r_pc, R_i_star, r_e, v_e, t_e))
			{
				return 1;
			}
			//Calculate error
			DR = R_i_old - R_i_star;
			//Calculate correction
			offset = offset + DR;
			//Calculate convergence
			dpos = length(DR);

			if (dpos < constants.EPSP) break;
			N++;
			if (N >= 20) break;
		}

		if (N >= 20)
		{
			return 5;
		}

		//Outputs
		OrbMech::KEPLER(r_e, v_e, sol.t_i - t_e, constants.mu_Moon, out.R_PC, out.V_PC);
		out.t_PC = sol.t_i;
		out.Offset = offset;
		out.HETLP_out = sol;

		return 0;
	}

	int OCLTP::HETLP(double energy, VECTOR3 offset, HETLPOutputs& out) const
	{
		// Given a TLI energy and position vector (Moon or pseudostate) to target, design a trajectory from launch to the position
		// Error returns:
		// 1 = Ephemeris error, 2 = Declination of Moon greater than inclination, 3 = Injection energy not sufficient, 4 = no convergence

		VECTOR3 XM, UM, XS;				// Moon position, velocity, offset position, Er and Er/hrs
		double TSUBL;					// Launch time, hrs
		double TIDP;					// Injection time, hrs
		double ETACO;					// Angle from insertion to TLI ignition, rad
		double DT_TLI_POS;				// Time from injection to target position, hrs
		double DT_TLI_POS_old;			// Previous value of DT_TLI_POS, hrs
		double a;						// Semi-major axis of orbit after TLI, Er
		double p;						// Semi-latus rectum of orbit after TLI, Er
		double e;						// Eccentricity of orbit after TLI, nd
		double eta1;					// True anomaly at TLI cutoff, rad
		double DELTS, SINDLS, COSDLS;	// Declination of the target position, rad
		double ALPS;					// Right ascension of the target position, rad
		double xs;						// Length of XS, Er
		double THETSP;					// THETAS before modulo, rad
		double THETAS;					// Angle from ascending node to target position measured in equator, rad
		double DPHS;					// Precession due to oblateness, rad
		double DLETA;					// Precession due to oblateness measured in the orbit, rad
		double ALPLR;					// Right ascension of launch at time of injection without precession, rad
		double ALPL;					// Right ascension of launch at time of injection with oblateness precession, rad
		double ALA;						// Right ascension difference for Greenwich between reference time (usually midnight) and launch time, rad
		double TLNEW;					// New computed lift-off time, hrs
		double DTL;						// Difference between old and new launch times during iteration, hrs
		double ETAL;					// True anomaly of launch, rad
		double ETAS;					// True anomaly of the +x-axis, rad
		double ETALS;					// Central angle from launch to target position, rad
		double eta2;					// True anomaly at target, rad
		double E1;						// Eccentric anomaly at TLI cutoff, rad
		double E2;						// Eccentric anomaly at target position, rad
		double ME1;						// Mean anomaly at TLI cutoff, rad
		double ME2;						// Mean anomaly at target position, rad
		double T_P;						// Orbital period of post TLI orbit, hrs
		double DTL2;					// Difference between old and new translunar coast time during iteration, hrs
		double ETAIS;					// Central angle from injection to the positive x-axis, rad
		double TSBCO;					// Time of coast, hrs
		int C;							// Iteration counter

		//Null iteration variables
		C = 0;
		TSUBL = 0.0;
		ETACO = 0.0;
		TIDP = 0.0;

		//Initial guesses
		DT_TLI_POS = 2.0 * 24.0;

		//Precalculate constant parameters

		//Calculate semi-major axis of orbit
		a = -constants.mu_Earth / (2.0 * energy);
		//Calculate semi-latus rectum of orbit
		p = 2.0 * pow(cos(BETAI), 2) * XI * (XI * energy / constants.mu_Earth + 1.0);
		//Calculate eccentricity of orbit
		e = sqrt(1.0 - p / a);
		//Calculate true anomaly at injection
		eta1 = asin(p * tan(BETAI) / (e * XI));

		while (true)
		{
			// Increment iteration counter
			C++;
			// Read ephemeris at arrival time
			if (MoonEphemeris(TIDP + DT_TLI_POS, XM, UM))
			{
				//Error return
				return 1;
			}
			// Calculate offset position
			XS = XM - offset;
			// Convert to polar coordinates
			OrbMech::latlong_from_r(XS, DELTS, ALPS);
			xs = length(XS);
			SINDLS = sin(DELTS);
			COSDLS = cos(DELTS);
			// Error check on inclination
			if (IV <= abs(DELTS))
			{
				return 2;
			}

			//Calculate angle from ascending node to target measured in equator
			if (IV == PI05)
			{
				THETSP = 0;
			}
			else
			{
				THETSP = asin((SINDLS / COSDLS) / (sin(IV) / cos(IV)));
			}
			//Ascending or descending at injection
			if (inputs.KC % 2 == 0)
			{
				THETAS = THETSP;
			}
			else
			{
				THETAS = PI - THETSP;
			}

			//Calculate oblateness corrections
			//Precession due to oblateness
			DPHS = 1.5 * constants.J2_Earth * ETACO * COSIV * pow(constants.R_Earth / XCO, 2);
			//Precession due to oblateness measured in the orbit
			DLETA = atan((sin(DPHS) * COSIV) / cos(DPHS));
			//Right ascension of launch at time of injection without precession
			ALPLR = ALPS - THETAS + THETAL;
			//Right ascension of launch at time of injection with precession
			ALPL = ALPLR + DPHS;
			//Right ascension difference from Greenwich between 0 hrs and launch time
			ALA = ALPL - LAML - GHA;
			ALA = fmod(ALA, PI2);
			if (ALA < 0.0)
			{
				ALA += PI2;
			}
			//Calculate TLNEW
			TLNEW = ALA / constants.w_Earth;
			DTL = abs(TLNEW - TSUBL);
			if (DTL >= OMU300)
			{
				if (TLNEW >= PI00M)
				{
					TLNEW = TLNEW + PI200M;
					DTL = abs(PI200M - DTL);
				}
			}
			TSUBL = TLNEW;
			//Calculate ETALS
			ETAL = atan2((sin(THETAL) / COSIV), cos(THETAL));
			ETAS = atan2((sin(THETAS) / COSIV), cos(THETAS));
			if (ETAS <= -PI05)
			{
				ETAS = ETAS + PI2;
			}
			ETALS = ETAS - ETAL + PI2 * (double)(inputs.KC / 2);

			//Calculate injection orbit parameters

			//Calculate true anomaly at target
			eta2 = 1.0 / e * (p / xs - 1.0);
			//Error check
			if (abs(eta2) > 1.0)
			{
				return 3;
			}
			eta2 = acos(eta2);
			//Calculate eccentric anomaly at injection
			E1 = 2.0 * atan(sqrt((1.0 - e) / (1.0 + e)) * tan(eta1 / 2.0));
			//Calculate eccentric anomaly at target
			E2 = 2.0 * atan(sqrt((1.0 - e) / (1.0 + e)) * tan(eta2 / 2.0));
			//Calculate mean anomaly at injection
			ME1 = E1 - e * sin(E1);
			//Calculate mean anomaly at target
			ME2 = E2 - e * sin(E2);

			//Calculate orbital period of post TLI orbit
			T_P = PI2 / sqrt(constants.mu_Earth) * pow(a, 1.5);
			//Calculate time from TLI to MSI
			DT_TLI_POS_old = DT_TLI_POS;
			DT_TLI_POS = (ME2 - ME1) / PI2 * T_P;
			DTL2 = abs(DT_TLI_POS_old - DT_TLI_POS);

			//Calculate TIDP
			ETAIS = eta2 - eta1;
			ETACO = ETALS - ETPF1 - ETPF2 - ETAIS - DLETA;
			TSBCO = ETACO * sqrt(pow(XCO, 3) / constants.mu_Earth);
			TIDP = TSUBL + TPF1 + TPF2 + TSBCO;

			//Stop condition
			if (DTL <= constants.EPST && DTL2 <= constants.EPST && C > 1) break;
			C++;
			if (C >= 20) break;
		}

		//Ran out of iterations?
		if (C >= 20) return 4;

		//Calculate outputs
		VECTOR3 XBLU, XBLUR, XS_u;

		//Unit vector of launch position considering the effects of a simplified oblate earth model
		XBLU = _V(cos(ALPL) * COSMUL, sin(ALPL) * COSMUL, SINMUL);
		//Unit vector of launch position in the equatorial inertial coordinate system
		XBLUR = _V(cos(ALPLR) * COSMUL, sin(ALPLR) * COSMUL, SINMUL);
		//Unit vector of pseudostate position
		XS_u = unit(XS);
		//Calculate velocity at pseudostate
		double v_TGT = sqrt(2.0 * (energy + constants.mu_Earth / xs));
		//Calculate flight path angle at pseudostate
		double beta_TGT = PI05 - atan(e * sin(eta2) / (1.0 + e * cos(eta2)));
		//Unit velocity vector at pseudostate
		VECTOR3 VE_TGT_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS + beta_TGT);
		//Velocity vector at pseudostate (Earth centered)
		VECTOR3 VE_TGT = VE_TGT_u * v_TGT;

		//Launch state vector
		VECTOR3 R_LAUNCH, V_LAUNCH, R_INS_u, V_INS_u, R_INS, V_INS;
		double r, v, lat, lng, fpa, azi;

		r = XCO;
		v = sqrt(constants.mu_Earth / r);
		lat = MUL;
		lng = EarthFixedToInertialLongitude(LAML, TSUBL);
		fpa = 0.0;
		azi = AL;
		OrbMech::PICSSC(false, R_LAUNCH, V_LAUNCH, r, v, lat, lng, fpa, azi);
		//Insertion state vector
		R_INS_u = OrbMech::TVECT(unit(R_LAUNCH), unit(V_LAUNCH), PI05, ETPF1);
		R_INS = R_INS_u * XCO;
		V_INS_u = OrbMech::TVECT(unit(R_LAUNCH), unit(V_LAUNCH), PI05, ETPF1 + PI05);
		V_INS = V_INS_u * sqrt(constants.mu_Earth / XCO);
		//TLI ignition state vector
		// TBD
		//TLI cutoff state vector
		VECTOR3 R_inj_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS - ETAIS);
		VECTOR3 R_inj = R_inj_u * XI;
		double v_inj = sqrt(2.0 * (energy + constants.mu_Earth / XI));
		VECTOR3 V_inj_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS - ETAIS + (PI05 - BETAI));
		VECTOR3 V_inj = V_inj_u * v_inj;

		//Write outputs
		out.ALP = AL;
		out.t_LO = TSUBL;
		out.R_INS = R_INS;
		out.V_INS = V_INS;
		out.t_INS = TSUBL + TPF1;
		out.t_TLI_ig = TIDP - TPF2;
		out.R_TLI_cut = R_inj;
		out.V_TLI_cut = V_inj;
		out.t_TLI_cut = TIDP;
		out.R_i = XS;
		out.V_i = VE_TGT;
		out.t_i = TIDP + DT_TLI_POS;
		out.dv_TLI = v_inj - sqrt(constants.mu_Earth / XCO);
		out.BETAI = BETAI;

		//Verification
		/*
		//Launch state vector
		VECTOR3 R_LAUNCH, V_LAUNCH, R_INS, V_INS;
		OrbMech::CELEMENTS elem_launch, elem_INS;
		double r, v, lat, lng, fpa, azi;

		//State vector
		VECTOR3 R_LAUNCH_u = unit(R_LAUNCH);
		//Orbital elements
		elem_launch = OrbMech::GIMIKC(R_LAUNCH, V_LAUNCH, constants.mu_Earth);
		//Propagate to insertion
		elem_INS = elem_launch;
		elem_INS.l += ETPF1;
		OrbMech::normalizeAngle(elem_launch.l);
		//State vector
		OrbMech::GIMKIC(elem_INS, constants.mu_Earth, R_INS, V_INS);

		//Position vector at injection
		VECTOR3 R_inj_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS - ETAIS);
		VECTOR3 R_inj = R_inj_u * XI;
		//Velocity vector at injection
		double v_inj = sqrt(2.0 * (energy + constants.mu_Earth / XI));
		VECTOR3 V_inj_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS - ETAIS + (PI05 - BETAI));
		VECTOR3 V_inj = V_inj_u * v_inj;
		double t_inj = out.TIDP;

		VECTOR3 R_TLI, V_TLI;
		OrbMech::KEPLER(XS, VE_TGT, -DT_TLI_POS, constants.mu_Earth, R_TLI, V_TLI);
		double r_TLI = length(R_TLI);
		double r_TLI_error = r_TLI - XI; //This should be zero
		double R_TLI_err = length(R_TLI - R_inj) * EARTH_RADII_TO_M;
		double V_TLI_err = length(V_TLI - V_inj) * EARTH_RADII_TO_M / 3600.0;

		double Omega_dot = -sqrt(constants.mu_Earth) * constants.J2_Earth * pow(constants.R_Earth, 2) / pow(XCO, 3.5) * COSIV;
		double dOmega = -Omega_dot * TSBCO; //This should be identical to DPHS
		double DPHS_err = DPHS - dOmega;
		*/

		return 0;
	}

	int OCLTP::HEOPT_DA(double energy, double beta7, double azimuth, double r_pc, HEOPTOutputs& out) const
	{
		HETLPOutputs sol;
		VECTOR3 offset, R_i_old, R_i_star, DR, r_e, v_e;
		double dpos, t_e;
		int N, err;

		offset = _V(0, 0, 0); //TBD: For better performance this could be stored?
		N = 0;

		do
		{
			//Design trajectory
			err = HETLP_DA(energy, beta7, offset, sol);
			if (err)
			{
				return err;
			}
			//Save old geocentric pseudostate
			R_i_old = sol.R_i;
			//Calculate updated target position
			if (CalculateTargetVectorForFlyby(sol.R_i, sol.V_i, sol.t_i, azimuth, r_pc, R_i_star, r_e, v_e, t_e))
			{
				return 1;
			}
			//Calculate error
			DR = R_i_old - R_i_star;
			//Calculate correction
			offset = offset + DR;
			//Calculate convergence
			dpos = length(DR);

			if (dpos < constants.EPSP) break;
			N++;
		} while (N < 20);

		if (N >= 20)
		{
			return 1;
		}

		//Ouputs
		OrbMech::KEPLER(r_e, v_e, sol.t_i - t_e, constants.mu_Moon, out.R_PC, out.V_PC);
		out.t_PC = sol.t_i;
		out.HETLP_out = sol;
		return 0;
	}

	int OCLTP::HETLP_DA(double energy, double beta7, VECTOR3 offset, HETLPOutputs& out) const
	{
		VECTOR3 XM, UM, XS;				// Moon position, velocity, offset position, Er and Er/hrs
		double TSUBL;					// Launch time, hrs
		double TIDP;					// Injection time, hrs
		double DT_TLI_POS;				// Time from injection to target position, hrs
		double DT_TLI_POS_old;			// Previous value of DT_TLI_POS, hrs
		double VCO;						// Insertion velocity, Er/hrs
		double a;						// Insertion semi-major axis, Er
		double p;						// Insertion semi-latus rectum, Er
		double e;						// Insertion eccentricity, nd
		double eta1;					// Insertion true anomaly, rad
		double DELTS, SINDLS, COSDLS;	// Declination of the target position, rad
		double ALPS;					// Right ascension of the target position, rad
		double xs;						// Length of XS, Er
		double eta2;					// True anomaly at target, rad
		double SW1;						// Total sweep angle from launch to target minus 180 degrees, rad
		double ALP;						// Launch azimuth, rad
		double CC;						// auxiliary angle for calculation of launch right ascension, rad
		double RAL;						// Right ascension of launch vector, rad
		double ALA;						// Right ascension difference for Greenwich between reference time (usually midnight) and launch time, rad
		double TLNEW;					// New computed lift-off time, hrs
		double DTL;						// Difference between old and new launch times during iteration, hrs
		double E1;						// Eccentric anomaly at insertion, rad
		double E2;						// Eccentric anomaly at target position, rad
		double ME1;						// Mean anomaly at insertion, rad
		double ME2;						// Mean anomaly at target position, rad
		double T_P;						// Orbital period of post insertion orbit, hrs
		double DTL2;					// Difference between old and new translunar coast time during iteration, hrs
		int C;							// Iteration counter

		// Null iteration variables
		C = 0;
		TSUBL = 0.0;
		TIDP = 0.0;

		// Initial guesses
		DT_TLI_POS = 3.0 * 24.0;

		// Precalculate constant parameters
		VCO = sqrt(2.0 * (energy + constants.mu_Earth / XI));
		a = -constants.mu_Earth / (2.0 * energy);
		p = 2.0 * pow(cos(beta7), 2) * XI * (XI * energy / constants.mu_Earth + 1.0);
		e = sqrt(1.0 - p / a);
		eta1 = asin(p * tan(beta7) / (e * XI));

		do
		{
			//Increment iteration counter
			C++;
			//Read ephemeris at arrival time
			MoonEphemeris(TIDP + DT_TLI_POS, XM, UM);
			//Calculate offset position
			XS = XM - offset;
			//Convert to polar coordinates
			OrbMech::latlong_from_r(XS, DELTS, ALPS);
			xs = length(XS);
			SINDLS = sin(DELTS);
			COSDLS = cos(DELTS);
			//Calculate true anomaly at target
			eta2 = 1.0 / e * (p / xs - 1.0);
			//Error check
			if (abs(eta2) > 1.0)
			{
				return 1;
			}
			eta2 = acos(eta2);
			//Calculate sweep angle (angle from launch to arrival minus 180 degrees)
			SW1 = eta2 - eta1 - PI + ETPF1;
			//Calculate required launch azimuth
			ALP = (-SINDLS - sin(MUL) * cos(SW1)) / (cos(MUL) * sin(SW1));
			if (abs(ALP) > 1.0)
			{
				return 1;
			}
			ALP = acos(ALP);
			CC = asin(sin(ALP) * sin(SW1) / COSDLS);
			//Right ascension of launch vector
			RAL = ALPS - CC - PI;
			//Right ascension difference from Greenwich between 0 hrs and launch time
			ALA = RAL - LAML - GHA;
			ALA = fmod(ALA, PI2);
			if (ALA < 0.0)
			{
				ALA += PI2;
			}

			//Calculate new launch time
			TLNEW = ALA / constants.w_Earth;
			DTL = abs(TLNEW - TSUBL);
			TSUBL = TLNEW;

			//Calculate eccentric anomaly at injection
			E1 = 2.0 * atan(sqrt((1.0 - e) / (1.0 + e)) * tan(eta1 / 2.0));
			//Calculate eccentric anomaly at target
			E2 = 2.0 * atan(sqrt((1.0 - e) / (1.0 + e)) * tan(eta2 / 2.0));
			//Calculate mean anomaly at injection
			ME1 = E1 - e * sin(E1);
			//Calculate mean anomaly at target
			ME2 = E2 - e * sin(E2);
			//Calculate orbital period of post TLI orbit
			T_P = PI2 / sqrt(constants.mu_Earth) * pow(a, 1.5);
			//Calculate time from TLI to MSI
			DT_TLI_POS_old = DT_TLI_POS;
			DT_TLI_POS = (ME2 - ME1) / PI2 * T_P;
			DTL2 = abs(DT_TLI_POS_old - DT_TLI_POS);

			//Calculate new insertion time
			TIDP = TSUBL + TPF1;

			//Stop condition
			if (DTL <= constants.EPST && DTL2 <= constants.EPST && C > 1) break;
			C++;
		} while (C <= 20);

		//Ran out of iterations?
		if (C >= 20) return 1;

		//CALCULATE OUTPUTS
		VECTOR3 XBLUR, XS_u, VE_TGT_u, VE_TGT;
		double lng, ETALS, v_TGT, beta_TGT;

		//Calculate launch state vector
		lng = EarthFixedToInertialLongitude(LAML, TSUBL);
		out.t_LO = TSUBL;
		out.ALP = ALP;

		//Calculate state vector at pseudostate

		// Angle from launch to target/pseudostate
		ETALS = eta2 - eta1 + ETPF1;
		//Unit vector of launch position in the equatorial inertial coordinate system
		XBLUR = _V(cos(RAL) * COSMUL, sin(RAL) * COSMUL, SINMUL);
		//Unit vector of pseudostate position
		XS_u = unit(XS);
		//Calculate velocity at pseudostate
		v_TGT = sqrt(2.0 * (energy + constants.mu_Earth / xs));
		//Calculate flight path angle at pseudostate
		beta_TGT = PI05 - atan(e * sin(eta2) / (1.0 + e * cos(eta2)));
		//Unit velocity vector at pseudostate
		VE_TGT_u = OrbMech::TVECT(XBLUR, XS_u, ETALS, ETALS + beta_TGT);
		//Velocity vector at pseudostate (Earth centered)
		VE_TGT = VE_TGT_u * v_TGT;
		//Write output
		out.R_i = XS;
		out.V_i = VE_TGT;
		out.t_i = TIDP + DT_TLI_POS;

		//Calculate insertion state vector
		OrbMech::KEPLER(out.R_i, out.V_i, -DT_TLI_POS, constants.mu_Earth, out.R_INS, out.V_INS); //TBD: This could be done geometrically
		out.t_INS = TIDP;
		//Set TLI ignition and cutoff state vector to insertion state
		out.R_TLI_ig = out.R_TLI_cut = out.R_INS;
		out.V_TLI_ig = out.V_TLI_cut = out.V_INS;
		out.t_TLI_ig = out.t_TLI_cut = out.t_INS;
		out.BETAI = beta7;
		return 0;
	}

	int OCLTP::SelenocentricToGeocentric(VECTOR3 r, VECTOR3 v, double t, VECTOR3& R, VECTOR3& V) const
	{
		// INPUTS:
		// r = Selenocentric position vector
		// v = Selenocentric velocity vector
		// t = Time
		// OUTPUTS:
		// R = Geocentric position vector
		// V = Geocentric velocity vector

		VECTOR3 R_Moon, V_Moon;

		if (MoonEphemeris(t, R_Moon, V_Moon))
		{
			return 1;
		}

		R = r + R_Moon;
		V = v + V_Moon;
		return 0;
	}

	int OCLTP::GeocentricToSelenocentric(VECTOR3 R, VECTOR3 V, double t, VECTOR3& r, VECTOR3& v) const
	{
		// INPUTS:
		// R = Geocentric position vector
		// V = Geocentric velocity vector
		// t = Time
		// OUTPUTS:
		// r = Selenocentric position vector
		// v = Selenocentric velocity vector

		VECTOR3 R_Moon, V_Moon;

		if (MoonEphemeris(t, R_Moon, V_Moon))
		{
			return 1;
		}

		r = R - R_Moon;
		v = V - V_Moon;
		return 0;
	}

	void OCLTP::LinearPropagationToSpecifiedTime(VECTOR3 r1, VECTOR3 v1, double t1, double t2, VECTOR3& r2, VECTOR3& v2) const
	{
		// INPUTS:
		// r1 = Initial selenocentric pseudostate position vector
		// v1 = Initial selenocentric pseudostate velocity vector
		// t1 = Initial time
		// t2 = Final time
		// OUTPUTS:
		// r2 = Final selenocentric pseudostate position vector
		// v2 = Final selenocentric pseudostate velocity vector

		v2 = v1;
		r2 = r1 + v1 * (t2 - t1);
	}

	int OCLTP::LinearPropagationToSphereEntrancePoint(VECTOR3 r_i, VECTOR3 v_i, double t_i, VECTOR3& r_e, VECTOR3& v_e, double& t_e) const
	{
		// INPUTS:
		// r_i = Interior selenocentric pseudostate position vector
		// v_i = Interior selenocentric pseudostate velocity vector
		// t_i = Time of above
		// OUTPUTS:
		// r_e = Exterior selenocentric pseudostate position vector
		// v_e = Exterior selenocentric pseudostate velocity vector
		// t_e = Time of above

		double A, B, C, dt, val;

		A = dotp(v_i, v_i);
		B = dotp(v_i, r_i);
		C = constants.r_s * constants.r_s - dotp(r_i, r_i);
		val = B * B + A * C;

		if (val < 0.0) return 1;

		dt = (-B - sqrt(val)) / A;

		t_e = t_i + dt;
		r_e = r_i + v_i * dt;
		v_e = v_i;
		return 0;
	}

	void OCLTP::PostPericynthionToGeocentricPseudostate(VECTOR3 r_pc, VECTOR3 v_pc, double t_pc, VECTOR3& R_I, VECTOR3& V_I) const
	{
		// INPUTS:
		// r_pc = Selenocentric (real) position vector at pericynthion
		// v_pc = Selenocentric (real) velocity vector at pericynthion+
		// t_pc = Time of r_pc and v_pc
		// OUTPUTS:
		// R_I = Geocentric interior pseudostate position vector
		// V_I = Geocentric interior pseudostate velocity vector

		VECTOR3 H, r_E, v_E, r_I, v_I;
		double r, v, j, h, ainv, p, PER, dt, e, t_I, t_E;

		r = length(r_pc);
		v = length(v_pc);
		H = crossp(r_pc, v_pc);
		h = length(H);

		ainv = 2.0 / r - v * v / constants.mu_Moon;
		p = h * h / constants.mu_Moon;

		OrbMech::PITFPC(constants.mu_Moon, 0, ainv, p, constants.r_s, dt, PER, e);
		t_I = t_pc;
		t_E = t_I + dt;

		OrbMech::KEPLER(r_pc, v_pc, dt, constants.mu_Moon, r_E, v_E);

		//Project linearly backwards
		v_I = v_E;
		r_I = r_E - v_E * (t_E - t_I);

		//Convert to geocentric
		SelenocentricToGeocentric(r_I, v_I, t_I, R_I, V_I);
	}

	void OCLTP::PericynthionToReturnPerigee(VECTOR3 r_pc, VECTOR3 v_pc, double t_pc, VECTOR3& r_pg, VECTOR3& v_pg, double& t_pg) const
	{
		VECTOR3 R_I, V_I;
		double dt;

		// Convert to geocentric pseudostate
		PostPericynthionToGeocentricPseudostate(r_pc, v_pc, t_pc, R_I, V_I);
		// Propagate to perigee
		dt = OrbMech::timetoperi(R_I, V_I, constants.mu_Earth);
		OrbMech::KEPLER(R_I, V_I, dt, constants.mu_Earth, r_pg, v_pg);
		t_pg = t_pc + dt;
	}

	int OCLTP::CalculateTargetVectorForFlyby(VECTOR3 R_i, VECTOR3 V_i, double t_i, double azimuth, double r_pc, VECTOR3& R_i2, VECTOR3& r_e, VECTOR3& v_e, double& t_e) const
	{
		// Calculate updated target position to achieve azimuth at pseudostate transfer radius and specific pericynthion radius

		// INPUTS:
		// R_i = Geocentric pseudostate position
		// V_i = Geocentric pseudostate velocity
		// t_i = Time of R_i and V_i
		// azimuth = desired azimuth at pseudostate in EMP coordinates
		// OUTPUTS:
		// R_i2 = Updated, desired target vector (Geocentric, interior pseudostate position)
		// r_e = Selenocentric exterior pseudostate position vector
		// v_e = Selenocentric exterior pseudostate velocicy vector
		// t_e = Time of r_e and v_e

		MATRIX3 M_EMP;
		VECTOR3 R_Moon, V_Moon, r_e_EMP, v_e_EMP, r_e_star, r_i_star;
		// Selenocentric pseudostate at arrival time (interior)
		VECTOR3 r_i, v_i;
		double lat_MOP, lng_MOP, v, beta, dt;
		int err;

		//Convert to selenocentric
		err = MoonEphemeris(t_i, R_Moon, V_Moon);
		if (err)
		{
			return 1;
		}
		r_i = R_i - R_Moon;
		v_i = V_i - V_Moon;

		//Convert to PTS (exterior selenocentric pseudostate)
		LinearPropagationToSphereEntrancePoint(r_i, v_i, t_i, r_e, v_e, t_e);

		//Convert to EMP coordinates
		M_EMP = OrbMech::EMP_Matrix(R_Moon, V_Moon);
		r_e_EMP = mul(M_EMP, r_e);
		v_e_EMP = mul(M_EMP, v_e);

		//Get negative velocity vector pierce point
		OrbMech::latlong_from_r(-v_e_EMP, lat_MOP, lng_MOP);

		//Calculate updated pierce point
		v = length(v_e_EMP);
		beta = asin(r_pc / constants.r_s * sqrt(1.0 + 2.0 * constants.mu_Moon / (r_pc * v * v) * (1.0 - r_pc / constants.r_s)));
		lat_MOP = asin(sin(lat_MOP) * cos(beta) + cos(lat_MOP) * sin(beta) * cos(azimuth));
		lng_MOP = lng_MOP + asin(sin(azimuth) * sin(beta) / cos(lat_MOP));

		//Convert back to position vector
		r_e_EMP = OrbMech::r_from_latlong(lat_MOP, lng_MOP) * constants.r_s;
		//Convert to BRCS
		r_e_star = tmul(M_EMP, r_e_EMP);
		//Get updated selenocentric pseudostate
		dt = OrbMech::timetoperi(r_e_star, v_e, constants.mu_Moon);
		r_i_star = r_e_star + v_i * dt;

		//Update geocentric pseudostate position
		R_i2 = r_i_star + R_Moon;
		//Time at PTS
		t_e = t_i - dt;
		return 0;
	}

	double OCLTP::InertialtoEarthFixedLongitude(double lng_iner, double t) const
	{
		double lng;

		lng = lng_iner - (GHA + constants.w_Earth * t);
		OrbMech::normalizeAngle(lng, false);
		return lng;
	}

	double OCLTP::EarthFixedToInertialLongitude(double lng, double t) const
	{
		double lng_iner;

		lng_iner = lng + GHA + constants.w_Earth * t;
		OrbMech::normalizeAngle(lng_iner, false);
		return lng_iner;
	}

	bool OCLTP::MoonEphemeris(double GMT, VECTOR3& R_Moon, VECTOR3& V_Moon) const
	{
		//Get moon position and velocity vectors
		bool err = OrbMech::JPLEPH(EPHEMERIDES, MJD0, 4, GMT, &R_Moon, &V_Moon, NULL, NULL);

		if (err) return true;
		return false;
	}

	int OCLTP::GetMoonPNLMatrix(double t, MATRIX3& PNL) const
	{
		if (OrbMech::JPLEPH(EPHEMERIDES, MJD0, 5, t, NULL, NULL, NULL, &PNL)) return 1;
		return 0;
	}

	void OCLTP::UpToPericynthionDebugPrint(const HEOPTOutputs& out, bool DA)
	{
		AbbreviatedTimeline.Data.push_back("");
		sprintf(Buffer, "DATE: %02d %02d %04d ", inputs.Day, inputs.Month, inputs.Year);
		AbbreviatedTimeline.Data.push_back(Buffer);
		sprintf(Buffer, "TIME OF LAUNCH: %lf GMT", out.HETLP_out.t_LO);
		AbbreviatedTimeline.Data.push_back(Buffer);
		sprintf(Buffer, "LAUNCH AZIMUTH: %lf deg", out.HETLP_out.ALP * DEG);
		AbbreviatedTimeline.Data.push_back(Buffer);
		if (DA == false)
		{
			sprintf(Buffer, "WINDOW: %s", inputs.KC % 2 == 0 ? "Atlantic" : "Pacific");
			AbbreviatedTimeline.Data.push_back(Buffer);
			sprintf(Buffer, "OPPORTUNITY: %d", inputs.KC >= 6 ? 2 : 1);
			AbbreviatedTimeline.Data.push_back(Buffer);
		}

		sprintf(Buffer, "INSERTION: %lf GET", out.HETLP_out.t_INS - out.HETLP_out.t_LO);
		AbbreviatedTimeline.Data.push_back(Buffer);
		if (DA == false)
		{
			sprintf(Buffer, "TLI IGNITION: %lf GET", out.HETLP_out.t_TLI_ig - out.HETLP_out.t_LO);
			AbbreviatedTimeline.Data.push_back(Buffer);
			sprintf(Buffer, "TLI CUTOFF: %lf GET", out.HETLP_out.t_TLI_cut - out.HETLP_out.t_LO);
			AbbreviatedTimeline.Data.push_back(Buffer);
			sprintf(Buffer, "TLI DV: %.0lf ft/s", out.HETLP_out.dv_TLI * ERH_TO_FTS);
			AbbreviatedTimeline.Data.push_back(Buffer);
		}
		else
		{
			sprintf(Buffer, "FPA: %.4lf deg", out.HETLP_out.BETAI * DEG);
			AbbreviatedTimeline.Data.push_back(Buffer);
		}
		sprintf(Buffer, "PERICYNTHION: %lf GET", out.HETLP_out.t_i - out.HETLP_out.t_LO);
		AbbreviatedTimeline.Data.push_back(Buffer);

		DetailedOutput.Data.push_back("OVERLAPPED CONICS LUNAR TARGETING PROGRAM");
		DetailedOutput.Data.push_back("");
		sprintf(Buffer, "DATE: %02d %02d %04d ", inputs.Day, inputs.Month, inputs.Year);
		DetailedOutput.Data.push_back(Buffer);
		sprintf(Buffer, "TIME OF LAUNCH: %lf GMT", out.HETLP_out.t_LO);
		DetailedOutput.Data.push_back(Buffer);
		sprintf(Buffer, "LAUNCH AZIMUTH: %lf deg", out.HETLP_out.ALP * DEG);
		DetailedOutput.Data.push_back(Buffer);
		if (DA == false)
		{
			sprintf(Buffer, "WINDOW: %s", inputs.KC % 2 == 0 ? "Atlantic" : "Pacific");
			DetailedOutput.Data.push_back(Buffer);
			sprintf(Buffer, "OPPORTUNITY: %d", inputs.KC >= 6 ? 2 : 1);
			DetailedOutput.Data.push_back(Buffer);
		}
		else
		{
			sprintf(Buffer, "FPA: %.4lf deg", out.HETLP_out.BETAI * DEG);
			DetailedOutput.Data.push_back(Buffer);
		}
		DetailedOutput.Data.push_back("");
		DetailedOutput.Data.push_back("INSERTION");
		PrintStateVector(out.HETLP_out.R_INS, out.HETLP_out.V_INS, out.HETLP_out.t_INS, out.HETLP_out.t_LO, 0);
		DetailedOutput.Data.push_back("");
		DetailedOutput.Data.push_back("INJECTION");
		PrintStateVector(out.HETLP_out.R_TLI_cut, out.HETLP_out.V_TLI_cut, out.HETLP_out.t_TLI_cut, out.HETLP_out.t_LO, 0);
		DetailedOutput.Data.push_back("");
		//DetailedOutput.Data.push_back("PSEUDOSTATE");
		//PrintStateVector(out.HETLP_out.R_i, out.HETLP_out.V_i, out.HETLP_out.t_i, out.HETLP_out.t_LO, 0);
		DetailedOutput.Data.push_back("PERICYNTHION");
		PrintStateVector(out.R_PC, out.V_PC, out.t_PC, out.HETLP_out.t_LO, 1);
		DetailedOutput.Data.push_back("");
	}

	void OCLTP::FreeReturnDebugPrint(const FreeReturnTrajectoryOutputs& out, bool DA)
	{
		UpToPericynthionDebugPrint(out.HEOPT_out, DA);
		
		sprintf(Buffer, "PERIGEE: %lf GET", out.t_PG - out.HEOPT_out.HETLP_out.t_LO);
		AbbreviatedTimeline.Data.push_back(Buffer);

		DetailedOutput.Data.push_back("PERIGEE");
		PrintStateVector(out.R_PG, out.V_PG, out.t_PG, out.HEOPT_out.HETLP_out.t_LO, 0);
		DetailedOutput.Data.push_back("");

		if (inputs.WriteSFP)
		{
			SFPDataSet sfp = WriteFlybySFPDataSet(out);
			ExportSFPDataSet(sfp, SFP.Data);
		}

		if (inputs.WriteLVObjectives)
		{
			LVTargetingObjectives lvt = WriteLVTargetingObjectives(out.HEOPT_out);
			ExportLVDataSet(lvt, LVTargObjectives.Data);
		}
	}

	void OCLTP::PrintStateVector(VECTOR3 R, VECTOR3 V, double T, double T_Launch, int body)
	{
		char Buff[256];
		VECTOR3 RNM, VFT;
		double mu, R_E, r, v, lat, lng, gamma, azi, SMA, ECC, INC, RAN, APF, TA;

		// Convert to NM and ft/s
		RNM = R * ER_TO_NM;
		VFT = V * ERH_TO_FTS;

		// Get mu
		if (body == 0)
		{
			mu = constants.mu_Earth;
			R_E = constants.R_Earth * ER_TO_NM;
		}
		else
		{
			mu = constants.mu_Moon;
			R_E = RADLLS * ER_TO_NM;
		}

		sprintf(Buff, "T %lf GMT", T);
		DetailedOutput.Data.push_back(Buff);
		sprintf(Buff, "T %lf GET", T - T_Launch);
		DetailedOutput.Data.push_back(Buff);
		if (body == 0)
		{
			DetailedOutput.Data.push_back("GEOCENTRIC REFERENCE (NM, FT/S AND DEG)");
		}
		else
		{
			DetailedOutput.Data.push_back("SELENOCENTRIC REFERENCE (NM, FT/S AND DEG)");
		}
		sprintf(Buff, "  X %14.3lf   Y %14.3lf   Z %14.3lf  DX %14.6lf  DY %14.6lf  DZ %14.6lf", RNM.x, RNM.y, RNM.z, VFT.x, VFT.y, VFT.z);
		DetailedOutput.Data.push_back(Buff);

		OrbMech::PICSSC(true, RNM, RNM, r, v, lat, lng, gamma, azi);

		sprintf(Buff, "  R %14.3lf DEC %14.3lf  RA %14.3lf   V %14.6lf PTH %14.3lf  AZ %14.3lf", r, lat * DEG, lng * DEG, v, gamma * DEG, azi * DEG);
		DetailedOutput.Data.push_back(Buff);

		if (body == 0)
		{
			lng = InertialtoEarthFixedLongitude(lng, T);
		}

		sprintf(Buff, "ALT %14.3lf LAT %14.3lf LON %14.3lf", (r - R_E), lat * DEG, lng * DEG);
		DetailedOutput.Data.push_back(Buff);

		DetailedOutput.Data.push_back("KEPLERIAN OSCULATING ELEMENTS (KM AND DEG)");

		OrbMech::ELEMENTS(R, V, mu, SMA, ECC, INC, RAN, APF, TA);
		sprintf(Buff, "SMA %14.3lf ECC %14.6lf INC %14.3lf RAN %14.3lf APF %14.3lf  TA %14.3lf", SMA * ER_TO_NM, ECC, INC * DEG, RAN * DEG, APF * DEG, TA * DEG);
		DetailedOutput.Data.push_back(Buff);
	}

	void OCLTP::PrintManeuverData(VECTOR3 R, VECTOR3 V, VECTOR3 V_apo, double T, double T_Launch, int body)
	{
		double dv, r_bef, v_bef, lat_bef, lng_bef, gamma_bef, azi_bef, r_aft, v_aft, lat_aft, lng_aft, gamma_aft, azi_aft, dgam, dazi;

		dv = length(V_apo - V) * ERH_TO_FTS;

		DetailedOutput.Data.push_back("MANEUVER DATA");

		OrbMech::PICSSC(true, R, V, r_bef, v_bef, lat_bef, lng_bef, gamma_bef, azi_bef);
		OrbMech::PICSSC(true, R, V_apo, r_aft, v_aft, lat_aft, lng_aft, gamma_aft, azi_aft);

		dgam = gamma_aft - gamma_bef;
		dazi = azi_aft - azi_bef;

		sprintf(Buffer, "DV %.1lf ft/s  DGAM %.3lf DEG  DAZI %.3lf DEG", dv, dgam * DEG, dazi * DEG);
		DetailedOutput.Data.push_back(Buffer);
	}

	void OCLTP::PrintErrorCode(int err)
	{
		char Buff[128];

		sprintf(Buff, "Error %d!", err);
		Status.Data.push_back(Buff);
	}

	void OCLTP::SetOutput(OCLTPOutputs& out, bool multicase)
	{
		out.OutputData.clear();
		if (AbbreviatedTimeline.Data.size() > 0U) out.OutputData.push_back(AbbreviatedTimeline);
		if (multicase == false && DetailedOutput.Data.size() > 0U) out.OutputData.push_back(DetailedOutput);
		if (Status.Data.size() > 0U) out.OutputData.push_back(Status);
		if (inputs.WriteSFP && SFP.Data.size() > 0U) out.OutputData.push_back(SFP);
		if (inputs.WriteLVObjectives && LVTargObjectives.Data.size() > 0U) out.OutputData.push_back(LVTargObjectives);
		if (inputs.GeneratePresettings && LVDCPresettings.Data.size() > 0U) out.OutputData.push_back(LVDCPresettings);
	}

	SFPDataSet OCLTP::WriteFlybySFPDataSet(const FreeReturnTrajectoryOutputs& out) const
	{
		SFPDataSet set;

		set.Year = inputs.Year;
		set.Day = DayOfYear;
		if (inputs.KC >= 6)
		{
			set.Opportunity = 2;
		}
		else
		{
			set.Opportunity = 1;
		}
		set.LaunchAzimuth = out.HEOPT_out.HETLP_out.ALP;
		if (inputs.KC % 2 == 0)
		{
			set.Window = 2;
		}
		else
		{
			set.Window = 1;
		}

		VECTOR3 R_Moon, V_Moon;
		MoonEphemeris(out.HEOPT_out.t_PC, R_Moon, V_Moon);
		MATRIX3 M_EMP = OrbMech::EMP_Matrix(R_Moon, V_Moon);

		VECTOR3 R_PC_EMP = mul(M_EMP, out.HEOPT_out.R_PC);

		double lat, lng;
		OrbMech::latlong_from_r(R_PC_EMP, lat, lng);

		set.lat_PC1 = set.lat_PC2 = set.lat_ND = lat;
		set.lng_PC1 = set.lng_PC2 = set.lng_ND = lng;
		set.h_PC1 = set.h_PC2 = set.h_ND = length(R_PC_EMP) - RADLLS;
		set.GET_TLI = out.HEOPT_out.HETLP_out.t_TLI_ig - out.HEOPT_out.HETLP_out.t_LO;
		set.dpsi_LOI = set.dpsi_TEI = set.gamma_LOI = set.T_LO = set.DT_LLS = set.ApproachAzimuth = set.lat_LLS = set.lng_LLS = set.dv_TEI = 0.0;
		set.R_LLS = RADLLS;
		set.T_TE = out.t_PG - out.HEOPT_out.t_PC;
		set.I_FR = 0.0;
		set.GMT_PC1 = set.GMT_PC2 = set.GMT_ND = out.HEOPT_out.t_PC;

		return set;
	}

	void OCLTP::ExportSFPDataSet(const SFPDataSet& set, std::vector<std::string>& text) const
	{
		char Buff[128];
		std::string tempstr, ID;
		std::string columns[5];
		std::string cards[8];

		//ID
		ID = " " + std::to_string(set.Year % 100);
		snprintf(Buff, 17, "%03d", set.Day);
		ID.append(Buff);
		ID += std::to_string(set.Opportunity);
		snprintf(Buff, 17, "%03.0lf", set.LaunchAzimuth * DEG);
		ID.append(Buff);
		if (set.Window == 1)
		{
			tempstr = "P";
		}
		else
		{
			tempstr = "A";
		}
		ID += tempstr;

		//Card 1
		tempstr = std::to_string(set.Day);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);
		tempstr = std::to_string(set.Opportunity);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.LaunchAzimuth * DEG);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		if (set.Window == 1)
		{
			tempstr = "P";
		}
		else
		{
			tempstr = "A";
		}
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);
		columns[4] = ID + "1";

		cards[0] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 2
		snprintf(Buff, 17, "%.9E", set.lat_PC1 * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.lng_PC1 * DEG);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.h_PC1 / MathConstants::NM_TO_ER);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.GET_TLI);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "2";

		cards[1] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 3
		snprintf(Buff, 17, "%.9E", set.lat_PC2 * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.lng_PC2 * DEG);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.h_PC2 / MathConstants::NM_TO_ER);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		tempstr = "";
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "3";

		cards[2] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 4
		snprintf(Buff, 17, "%.9E", set.dpsi_LOI * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.gamma_LOI * DEG);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.T_LO);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.DT_LLS);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "4";

		cards[3] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 5
		snprintf(Buff, 17, "%.9E", set.ApproachAzimuth * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.lat_LLS * DEG);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.lng_LLS * DEG);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.R_LLS / MathConstants::NM_TO_ER);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "5";

		cards[4] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 6
		snprintf(Buff, 17, "%.9E", set.dpsi_TEI * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.dv_TEI * MathConstants::ERH_TO_FTS);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.T_TE);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.I_FR * DEG);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "6";

		cards[5] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 7
		snprintf(Buff, 17, "%.9E", set.GMT_PC1);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.GMT_PC2);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.GMT_ND);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		tempstr = "";
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "7";

		cards[6] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//Card 8
		snprintf(Buff, 17, "%.9E", set.lat_ND * DEG);
		tempstr.assign(Buff);
		columns[0] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.lng_ND * DEG);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 17U);

		snprintf(Buff, 17, "%.9E", set.h_ND / MathConstants::NM_TO_ER);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 17U);

		tempstr = "";
		columns[3] = OrbMech::FixedWidthString(tempstr, 17U);

		columns[4] = ID + "8";

		cards[7] = columns[0] + columns[1] + columns[2] + columns[3] + columns[4];

		//text.clear();
		for (unsigned i = 0; i < 8; i++)
		{
			text.push_back(cards[i]);
		}
	}

	LVTargetingObjectives OCLTP::WriteLVTargetingObjectives(const HEOPTOutputs& out) const
	{
		// Calculations
		MATRIX3 M_EMP;
		VECTOR3 R_Moon, V_Moon, R_PC_EMP;
		double r, v, C3, lat_EMP, lng_EMP;

		r = length(out.HETLP_out.R_TLI_cut);
		v = length(out.HETLP_out.V_TLI_cut);
		C3 = v * v - 2.0 * constants.mu_Earth / r;
		
		MoonEphemeris(out.t_PC, R_Moon, V_Moon);
		M_EMP = OrbMech::EMP_Matrix(R_Moon, V_Moon);

		R_PC_EMP = mul(M_EMP, out.R_PC);
		OrbMech::latlong_from_r(R_PC_EMP, lat_EMP, lng_EMP);

		LVTargetingObjectives set;

		set.Year = inputs.Year;
		set.Month = inputs.Month;
		set.Day = inputs.Day;
		if (inputs.KC >= 6)
		{
			set.Opportunity = 2;
		}
		else
		{
			set.Opportunity = 1;
		}
		set.LTS = out.HETLP_out.t_LO;
		set.TC = out.HETLP_out.t_TLI_ig - out.HETLP_out.t_LO;
		set.C3 = C3;
		set.AZ = out.HETLP_out.ALP;
		set.RCAM = R_PC;
		set.LATM = lat_EMP;
		set.LONM = lng_EMP;
		set.TF = out.t_PC - out.HETLP_out.t_TLI_cut;

		return set;
	}

	void OCLTP::ExportLVDataSet(const LVTargetingObjectives& set, std::vector<std::string>& text) const
	{
		std::vector<std::string> data;
		char Buff[128];
		std::string tempstr, ID, columns[5];
		double ss;
		int hh, mm;

		//ID
		sprintf(Buff, "%03.0lf%d%02d%02d%02d", set.AZ * DEG, set.Opportunity, set.Year % 100, set.Month, set.Day);
		ID.assign(Buff);
		ID += "000";

		//Card 1
		OrbMech::SStoHHMMSS(set.LTS * 3600.0, hh, mm, ss);
		snprintf(Buff, 17, "%02d%02d", hh, mm);
		columns[0].assign(Buff);
		snprintf(Buff, 17, "%.9lf", ss);
		tempstr.assign(Buff);
		columns[0] += OrbMech::FixedWidthString(tempstr, 12U);

		snprintf(Buff, 17, "%.8E", set.TC * 3600.0);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 16U);

		snprintf(Buff, 17, "%.8E", set.C3 * ER2HR2_TO_KM2SEC2);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 16U);

		snprintf(Buff, 17, "%.8E", set.AZ * DEG);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 16U);

		tempstr = ID + "01";
		columns[4] = OrbMech::FixedWidthString(tempstr, 16U);

		data.push_back(columns[0] + columns[1] + columns[2] + columns[3] + columns[4]);

		//Card 2
		tempstr = "";
		columns[0] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = "";
		columns[1] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = "";
		columns[2] = OrbMech::FixedWidthString(tempstr, 16U);
		snprintf(Buff, 17, "%.8E", set.LONM * DEG);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = ID + "02";
		columns[4] = OrbMech::FixedWidthString(tempstr, 16U);

		data.push_back(columns[0] + columns[1] + columns[2] + columns[3] + columns[4]);

		//Card 3
		tempstr = "";
		columns[0] = OrbMech::FixedWidthString(tempstr, 16U);
		snprintf(Buff, 17, "%.8E", set.RCAM * MathConstants::EARTH_RADII_TO_M / 1000.0);
		tempstr.assign(Buff);
		columns[1] = OrbMech::FixedWidthString(tempstr, 16U);
		snprintf(Buff, 17, "%.8E", set.LATM * DEG);
		tempstr.assign(Buff);
		columns[2] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = "";
		columns[3] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = ID + "03";
		columns[4] = OrbMech::FixedWidthString(tempstr, 16U);

		data.push_back(columns[0] + columns[1] + columns[2] + columns[3] + columns[4]);

		//Card 4
		tempstr = "";
		columns[0] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = "";
		columns[1] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = "";
		columns[2] = OrbMech::FixedWidthString(tempstr, 16U);
		snprintf(Buff, 17, "%.8E", set.TF);
		tempstr.assign(Buff);
		columns[3] = OrbMech::FixedWidthString(tempstr, 16U);
		tempstr = ID + "04";
		columns[4] = OrbMech::FixedWidthString(tempstr, 16U);

		data.push_back(columns[0] + columns[1] + columns[2] + columns[3] + columns[4]);

		for (unsigned i = 0; i < data.size(); i++)
		{
			text.push_back(data[i]);
		}
	}

	void OCLTP::GenerateLVDCPresettings(const std::vector<HETLPOutputs>& data)
	{
		if (data.size() < 2)
		{
			Status.Data.push_back("Not enough data to generate LVDC presettings!");
			return;
		}

		double t_LO, r, v, C3, SMA, ECC, INC, RAN, APF, TA;
		unsigned i;

		if (inputs.Profile >= 2)
		{
			// Direct Ascent

			double TPF[15], ALFARR[15], C3ARR[15], EARR[15];
			double ALF;

			struct STRTEMP
			{
				double TPF, ALF, C3, E;
			};
			
			std::vector<STRTEMP> vec;
			STRTEMP datatemp;

			// General settings
			LVDCPresettings.Data.push_back("LVDC_Direct_Ascent 1");
			LVDCPresettings.Data.push_back("LVDC_TerminalConditions 0");

			// Calculate time of launch window opening
			t_LO = data[0].t_LO * 3600.0;
			sprintf(Buffer, "LVDC_T_LO %lf", t_LO - 17.0);
			LVDCPresettings.Data.push_back(Buffer);

			// Calculate C3, eccentricity, alpha for each case
			for (i = 0; i < data.size(); i++)
			{
				r = length(data[i].R_TLI_cut);
				v = length(data[i].V_TLI_cut);

				OrbMech::ELEMENTS(data[i].R_TLI_cut, data[i].V_TLI_cut, constants.mu_Earth, SMA, ECC, INC, RAN, APF, TA);

				C3 = v * v - 2.0 * constants.mu_Earth / r;
				ALF = PI - APF;
				if (ALF < 0.0)
				{
					ALF = ALF + PI2;
				}

				datatemp.ALF = ALF * DEG;
				datatemp.C3 = C3 * ER2HR2_TO_KM2SEC2 * pow(1000.0, 2);
				datatemp.E = ECC;
				datatemp.TPF = data[i].t_LO * 3600.0 - t_LO;
				vec.push_back(datatemp);

				if (i == 14) break;
			}

			for (i = 0; i < vec.size(); i++)
			{
				sprintf(Buffer, "LVDC_TABLE15_ALF%d %lf", i, vec[i].ALF);
				LVDCPresettings.Data.push_back(Buffer);
			}
			for (i = 0; i < vec.size(); i++)
			{
				sprintf(Buffer, "LVDC_C3A%d %lf", i, vec[i].C3);
				LVDCPresettings.Data.push_back(Buffer);
			}
			for (i = 0; i < vec.size(); i++)
			{
				sprintf(Buffer, "LVDC_ENA%d %lf", i, vec[i].E);
				LVDCPresettings.Data.push_back(Buffer);
			}
			for (i = 0; i < vec.size(); i++)
			{
				sprintf(Buffer, "LVDC_TPA%d %lf", i, vec[i].TPF);
				LVDCPresettings.Data.push_back(Buffer);
			}

			// Launch azimuth
			AnalyticalLaunchAzimuthModel(data);
		}
	}

	void OCLTP::AnalyticalLaunchAzimuthModel(const std::vector<HETLPOutputs>& data)
	{
		double az_min, az_max, daz, az, x0, x1, y0, y1, AZ[53], TD_AZ[53], TLO, h1[5], h2[5], h3[5];
		double TDS1, TDS2, TDS3, TD1, TD2, TD3, TSD1, TSD2, TSD3;
		unsigned i, j;
		const int num = 53;

		if (data.size() < 2) return;

		TLO = data[0].t_LO * 3600.0;
		az_min = data[0].ALP * DEG;
		az_max = data.back().ALP * DEG;

		daz = (az_max - az_min) / (num - 1);
		az = az_min;
		j = 0;

		// Generate linear segments
		for (i = 0; i < num; i++)
		{
			while (az > data[j+1].ALP*DEG && j < data.size() - 2)
			{
				j++;
			}

			AZ[i] = az;

			x0 = data[j].ALP * DEG;
			x1 = data[j + 1].ALP * DEG;
			y0 = data[j].t_LO * 3600.0;
			y1 = data[j + 1].t_LO * 3600.0;

			TD_AZ[i] = y0 + (az - x0) * (y1 - y0) / (x1 - x0) - TLO;

			az += daz;
		}

		// And then build the presettings
		// For now, just take specific data points in the table

		int num1 = 0;
		int num2 = 17;
		int num3 = 34;
		int num4 = 52;

		h1[0] = AZ[num1];
		h1[1] = AZ[num2] - AZ[num1];

		h2[0] = AZ[num2];
		h2[1] = AZ[num3] - AZ[num2];

		h3[0] = AZ[num3];
		h3[1] = AZ[num4] - AZ[num3];

		TDS1 = TD_AZ[num2];
		TDS2 = TD_AZ[num3];
		TDS3 = TD_AZ[num4];
		TD1 = TD_AZ[num1];
		TD2 = TD_AZ[num2];
		TD3 = TD_AZ[num3];
		TSD1 = TDS1;
		TSD2 = TDS2 - TDS1;
		TSD3 = TDS3 - TDS2;

		double xarr[17], yarr[17];

		//First segment
		for (i = 0; i < 17; i++)
		{
			xarr[i] = (TD_AZ[num1 + i] - TD1) / TSD1;
			yarr[i] = AZ[num1 + i];
		}
		OrbMech::LeastSquares(xarr, yarr, 17, 5, h1);

		//Second segment
		for (i = 0; i < 17; i++)
		{
			xarr[i] = (TD_AZ[num2 + i] - TD2) / TSD2;
			yarr[i] = AZ[num2 + i];
		}
		OrbMech::LeastSquares(xarr, yarr, 17, 5, h2);
		//Third segment
		for (i = 0; i < 17; i++)
		{
			xarr[i] = (TD_AZ[num3 + i] - TD3) / TSD3;
			yarr[i] = AZ[num3 + i];
		}
		OrbMech::LeastSquares(xarr, yarr, 17, 5, h3);

		// Write

		for (i = 0; i < 5; i++)
		{
			sprintf_s(Buffer, 128, "LVDC_hx[0][%d] %e", i, h1[i]);
			LVDCPresettings.Data.push_back(Buffer);
		}
		for (i = 0; i < 5; i++)
		{
			sprintf_s(Buffer, 128, "LVDC_hx[1][%d] %e", i, h2[i]);
			LVDCPresettings.Data.push_back(Buffer);
		}
		for (i = 0; i < 5; i++)
		{
			sprintf_s(Buffer, 128, "LVDC_hx[2][%d] %e", i, h3[i]);
			LVDCPresettings.Data.push_back(Buffer);
		}

		sprintf_s(Buffer, 128, "LVDC_t_DS1 %e", TDS1);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_DS2 %e", TDS2);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_DS3 %e", TDS3);
		LVDCPresettings.Data.push_back(Buffer);

		sprintf_s(Buffer, 128, "LVDC_t_D1 %e", TD1);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_D2 %e", TD2);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_D3 %e", TD3);
		LVDCPresettings.Data.push_back(Buffer);

		sprintf_s(Buffer, 128, "LVDC_t_SD1 %e", TSD1);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_SD2 %e", TSD2);
		LVDCPresettings.Data.push_back(Buffer);
		sprintf_s(Buffer, 128, "LVDC_t_SD3 %e", TSD3);
		LVDCPresettings.Data.push_back(Buffer);
	}
}