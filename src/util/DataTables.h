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

#pragma once

struct SFPDataSet
{
	int Year;
	int Day;
	int Opportunity;
	double LaunchAzimuth; // Radians
	int Window; //1 = Pacific window, 2 = Atlantic window
	double lat_PC1; //Radians
	double lng_PC1; // Radians
	double h_PC1; // Er
	double GET_TLI; // Hours
	double lat_PC2;
	double lng_PC2;
	double h_PC2;
	double dpsi_LOI;
	double gamma_LOI;
	double T_LO;
	double DT_LLS;
	double ApproachAzimuth;
	double lat_LLS;
	double lng_LLS;
	double R_LLS; // Er
	double dpsi_TEI;
	double dv_TEI;
	double T_TE;
	double I_FR;
	double GMT_PC1;
	double GMT_PC2;
	double GMT_ND;
	double lat_ND;
	double lng_ND;
	double h_ND;
};

struct LVTargetingObjectives
{
	int Year = 0;
	int Month;
	int Day;
	int Opportunity;

	double LTS; //GMT launch time (from midnight), hours
	double TC; //Delta time from launch to translunar injection, hours
	double C3; //Injection specific energy, TBD
	double AZ; //Launch azimuth, radians
	double LONM; //Selenographic longitude of pericynthion, radians
	double SLAW; //LM adapter weight
	double RCAM; //Radius of pericynthion
	double LATM; //Selenographic latitude of pericynthion

	double TF; //Delta time from TLI to LOI
};