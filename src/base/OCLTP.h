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

#include "../util/OrbMech.h"
#include <vector>
#include <string>
#include "../util/DataTables.h"

namespace OCLTP
{
	struct OCLTPConstants
	{
		OCLTPConstants()
		{
			mu_Earth = 19.9094164;
			mu_Moon = 0.244883752;
			R_Earth = 1.0;
			R_Moon = 0.27250628;
			J2_Earth = 0.00162345 / 1.5;
			J2_Moon = 207.108e-6;
			w_Earth = 0.262516142;
			w_Moon = 9.582118128e-03;
			EPST = 1.0 / 3600.0;
			EPSP = 1.0 / 6378165.0;
			r_s = 24.0;
		}

		double mu_Earth;	// Mu of Earth, Er^3/hrs^2
		double mu_Moon;		// Mu of Moon, Er^3/hrs^2
		double R_Earth;		// Radius of Earth, Er
		double R_Moon;		// Radius of Moon, Er
		double J2_Earth;	// J2 of Earth, nd
		double J2_Moon;		// J2 of Moon, nd
		double w_Earth;		// Rotational rate of the earth, rad/hrs
		double w_Moon;		// Rotational rate of the Moon, rad/hrs
		double EPST;		// Tolerance on launch time, hrs
		double EPSP;		// Tolerance on target offset position, Er
		double r_s;			// Pseudostate sphere size, Er
	};

	struct OCLTPInputs
	{
		OCLTPInputs();

		int Year;		// Year of launch
		int Month;		// Month of launch
		int Day;		// Day of launch
		double MULP;	// Launch site latitude, degrees
		double LAMLP;	// Launch site longitude, degrees
		double ALP;		// Launch azimuth, degrees
		double HCOP;	// Altitude of coast, nautical miles
		double HIP;		// Altitude of injection, nautical miles
		double BETIP;	// Flight path angle at injection, degrees
		double EPF1P;	// Powered flight angle at launch, degrees
		double EPF2P;	// Powered flight angle at injection, degrees
		double TPF1P;	// First time of powered flight for launch, hours
		double TPF2P;	// Second time of powered flight for injection, hours
		int KC;			// Trajectory type flag. Half revs between launch and TLI. Even == Atlantic window, odd = Pacific window
		double EMPAZP;	// EMP azimuth, degrees (for profile 0 and 1)
		double TLIENP;	// TLI energy, TBD (for profile 0)

		// Mission profile
		// 0 = Flight to lunar pericynthion with given TLI energy
		// 1 = lunar flyby, free-return trajectory
		int Profile;

		// Moon
		double HLLSP;	// Altitude of the landing site above the mean lunar radius, nautical miles
		double HPCP;	// Height above the landing site radius of lunar flyby, nautical miles

		// Output Options
		bool WriteSFP;
		bool WriteLVObjectives;
		bool GeneratePresettings;
	};

	struct OCLTPOutputPage
	{
		std::string Title;
		std::vector<std::string> Data;
	};

	struct OCLTPOutputs
	{
		std::vector<OCLTPOutputPage> OutputData;
	};

	struct HETLPOutputs
	{
		HETLPOutputs()
		{
			R_INS = V_INS = R_TLI_ig = V_TLI_ig = R_TLI_cut = V_TLI_cut = R_i = V_i = _V(0, 0, 0);
			ALP = t_LO = t_INS = t_TLI_ig = t_TLI_cut = t_i = dv_TLI = BETAI = 0.0;
		}

		//Launch azimuth
		double ALP;
		//Launch time
		double t_LO;
		//Insertion state vector
		VECTOR3 R_INS, V_INS;
		double t_INS;
		//TLI ignition state vector
		VECTOR3 R_TLI_ig, V_TLI_ig;
		double t_TLI_ig;
		//TLI cutoff state vector
		VECTOR3 R_TLI_cut, V_TLI_cut;
		double t_TLI_cut;
		// Flight path angle at injection, rad
		double BETAI;
		// TLI DV
		double dv_TLI;
		//Target state vector
		VECTOR3 R_i;					// Arrival position at target
		VECTOR3 V_i;					// Arrival velocity at target
		double t_i;						// Arrival time at target
	};

	struct HEOPTOutputs
	{
		HEOPTOutputs()
		{
			R_PC = V_PC = _V(0, 0, 0);
			t_PC = 0.0;
			Offset = _V(0, 0, 0);
		}

		// State vector at pericynthion
		VECTOR3 R_PC, V_PC;
		double t_PC;
		// Offset for HETLP
		VECTOR3 Offset;

		HETLPOutputs HETLP_out;
	};

	struct FreeReturnTrajectoryOutputs
	{
		FreeReturnTrajectoryOutputs()
		{
			R_PG = V_PG = _V(0, 0, 0);
			t_PG = 0.0;
		}

		//State vector at return perigee
		VECTOR3 R_PG, V_PG;
		double t_PG;

		HEOPTOutputs HEOPT_out;
	};

	class OCLTP
	{
	public:
		OCLTP();
		// Single Run
		void MAIN(const OCLTPConstants& cnst, const OCLTPInputs& in, OCLTPOutputs &out);
		// Multiple Runs
		void MAIN(const OCLTPConstants& cnst, const std::vector<OCLTPInputs>& in, OCLTPOutputs& out);
	private:
		void JobInit(const OCLTPConstants& cnst);
		void RunInit(const OCLTPInputs& in);
		void RunCalculation(OCLTPOutputs& out);

		// MISSION PROFILE FUNCTIONS
		// Profile 1: EPO, input energy to PC
		// Profile 2: EPO, lunar flyby
		// Profile 11: Direct Ascent, input energy to PC
		// Profile 12: Direct Ascent, lunar flyby
		void Profile1();
		void Profile2();
		void Profile11();
		void Profile12();

		// ANALYTIC MISSION FUNCTIONS

		// Given an EMP azimuth at the PTS and pericynthion radius, design a free-return trajectory from launch to perigee
		int FreeReturnTrajectory(bool DA, double azimuth, double r_pc, FreeReturnTrajectoryOutputs& out) const;
		
		// PARKING ORBIT
		// Given a TLI energy, EMP azimuth at the PTS and pericynthion radius, design a trajectory from launch to pericynthion
		int HEOPT(double energy, double azimuth, double r_pc, HEOPTOutputs& out) const;
		// Given a TLI energy and position vector (Moon or pseudostate) to target, design a trajectory from launch to the position
		int HETLP(double energy, VECTOR3 offset, HETLPOutputs& out) const;

		// DIRECT ASCENT
		// TBD
		int HEOPT_DA(double energy, double beta7, double azimuth, double r_pc, HEOPTOutputs& out) const;
		// Given an insertion energy, flight path angle and position vector (Moon or pseudostate) to target, design a direct ascent trajectory from launch to the position
		int HETLP_DA(double energy, double beta7, VECTOR3 offset, HETLPOutputs& out) const;

		// OVERLAPPED CONICS MATH
		int SelenocentricToGeocentric(VECTOR3 r, VECTOR3 v, double t, VECTOR3& R, VECTOR3& V) const;
		int GeocentricToSelenocentric(VECTOR3 R, VECTOR3 V, double t, VECTOR3& r, VECTOR3& v) const;
		void LinearPropagationToSpecifiedTime(VECTOR3 r1, VECTOR3 v1, double t1, double t2, VECTOR3 &r2, VECTOR3 &v2) const;
		int LinearPropagationToSphereEntrancePoint(VECTOR3 r_i, VECTOR3 v_i, double t_i, VECTOR3& r_e, VECTOR3& v_e, double& t_e) const;

		void PostPericynthionToGeocentricPseudostate(VECTOR3 r_pc, VECTOR3 v_pc, double t_pc, VECTOR3& R_I, VECTOR3& V_I) const;
		void PericynthionToReturnPerigee(VECTOR3 r_pc, VECTOR3 v_pc, double t_pc, VECTOR3& r_pg, VECTOR3& v_pg, double& t_pg) const;
		int CalculateTargetVectorForFlyby(VECTOR3 R_i, VECTOR3 V_i, double t_i, double azimuth, double r_pc, VECTOR3& R_i2, VECTOR3& r_e, VECTOR3& v_e, double& t_e) const;

		// UTILITY
		double InertialtoEarthFixedLongitude(double lng_iner, double t) const;
		double EarthFixedToInertialLongitude(double lng, double t) const;
		// Get moon ephemeris
		bool MoonEphemeris(double GMT, VECTOR3& R_Moon, VECTOR3& V_Moon) const;
		// Get Moon PNL matrix (MCT to MCI)
		int GetMoonPNLMatrix(double t, MATRIX3& PNL) const;

		// PRINT
		void UpToPericynthionDebugPrint(const HEOPTOutputs &out, bool DA);
		void FreeReturnDebugPrint(const FreeReturnTrajectoryOutputs& out, bool DA);
		void PrintStateVector(VECTOR3 R, VECTOR3 V, double T, double T_Launch, int body);
		void PrintManeuverData(VECTOR3 R, VECTOR3 V, VECTOR3 V_apo, double T, double T_Launch, int body);
		void PrintErrorCode(int err);
		void SetOutput(OCLTPOutputs &out, bool multicase);

		// OUTPUT DATA
		SFPDataSet WriteFlybySFPDataSet(const FreeReturnTrajectoryOutputs& out) const;
		void ExportSFPDataSet(const SFPDataSet& set, std::vector<std::string>& text) const;
		LVTargetingObjectives WriteLVTargetingObjectives(const HEOPTOutputs& out) const;
		void ExportLVDataSet(const LVTargetingObjectives& set, std::vector<std::string>& text) const;
		void GenerateLVDCPresettings(const std::vector<HETLPOutputs>& data);
		void AnalyticalLaunchAzimuthModel(const std::vector<HETLPOutputs>& data);

		// Constants for a run
		double OMU300;				// 300 degrees per OMGE, hrs
		double PI00M;				// PI per OMGE, hrs
		double PI200M;				// 2*PI per OMGE, hrs
		double MJD0;				// MJD at midnight preceeding the launch, days
		double GHA;					// Greenwich hour angle at midnight preceeding the launch, rad
		double MUL, SINMUL, COSMUL;	// Launch site latitude, rad
		double LAML;				// Launch site longitude, rad
		double AL;					// Launch azimuth, rad
		double IV, COSIV;			// Equatorial inclination of Earth orbit, rad
		double XCO;					// Radial distance of coast, Er
		double BETAI;				// Flight path angle at injection, rad
		double ETPF1;				// Powered flight angle at launch, rad
		double ETPF2;				// Powered flight angle at injection, rad
		double TPF1;				// First time of powered flight for launch, hrs
		double TPF2;				// First time of powered flight for injection, hrs
		double XI;					// Radial distance of injection, rad
		double THETAL;				// Angle from ascending node to launch measured in equator, rad
		double EMPAZ;				// Input EMP azimuth, rad (for profile 0 and 1)
		double TLIEN;				// Input TLI energy, TBD (for profile 0)
		double R_PC;				// Pericynthion radius on hyperbola, Er
		double RADLLS;				// Radius of the lunar landing site, Er

		int DayOfYear;				// Day of year of launch

		// Input data
		OCLTPInputs inputs;
		OCLTPConstants constants;

		// OUTPUT DATA
		OCLTPOutputPage AbbreviatedTimeline;
		OCLTPOutputPage DetailedOutput;
		OCLTPOutputPage Status;
		OCLTPOutputPage SFP;
		OCLTPOutputPage LVTargObjectives;
		OCLTPOutputPage LVDCPresettings;

		// Ephemerides
		OrbMech::SunMoonEphemerisTable EPHEMERIDES;

		// Temporary
		HETLPOutputs CommonTLIData;
		char Buffer[256];

		// Constants
		const double FT2SEC2_to_ER2HR2; // ft^2/sec^2 to Er^2/hr^2
	};
}