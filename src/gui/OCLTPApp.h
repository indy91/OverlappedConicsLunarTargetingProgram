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

#include <wx/wx.h>
#include "../base/OCLTP.h"

// Declare the application class
class OCLTPApp : public wxApp
{
public:
	// Called on application startup
	bool OnInit() override;
};

// This defines the equivalent of main() for the current platform.
wxIMPLEMENT_APP(OCLTPApp);

// Declare our main frame class
class OCLTPFrame : public wxFrame
{
public:
	// Constructor
	OCLTPFrame(const wxString& title);
	// Event handlers
	void OnOpen(wxCommandEvent& event);
	void OnSaveAs(wxCommandEvent& event);
	void OnQuit(wxCommandEvent& event);
	void OnAbout(wxCommandEvent& event);
	void OnButtonCalc(wxCommandEvent& event);
	void OnButtonMultiCaseCalc(wxCommandEvent& event);
private:

	struct wxTextCtrlData
	{
		wxTextCtrl* text;
		wxString name;
	};

	struct wxChoiceData
	{
		wxChoice* choice;
		wxString name;
	};

	struct wxCheckBoxData
	{
		wxCheckBox* checkBox;
		wxString name;
	};

	int GetGeneralInputs(OCLTP::OCLTPInputs &in);

	int GetInteger(wxTextCtrl* text, const wxString& name, int *val);
	int GetDouble(wxTextCtrl* text, const wxString& name, double *val);

	// For save/loading
	void Add(wxTextCtrl* text, const wxString& config);
	void Add(wxChoice* choice, const wxString& config);
	void Add(wxCheckBox* choice, const wxString& config);

	wxTextCtrl* textYear;
	wxTextCtrl* textMonth;
	wxTextCtrl* textDay;
	wxTextCtrl* textLaunchpadLat;
	wxTextCtrl* textLaunchpadLng;
	wxTextCtrl* textLaunchAzimuth;
	wxTextCtrl* textEPF1P;
	wxTextCtrl* textTPF1P;
	wxTextCtrl* textEPOAltitude;
	wxTextCtrl* textEPF2P;
	wxTextCtrl* textTPF2P;
	wxTextCtrl* textInjectionAltitude;
	wxTextCtrl* textBETIP;
	wxTextCtrl* textKC;
	wxTextCtrl* textEMPAzimuth;
	wxTextCtrl* textTLIEnergy;
	wxTextCtrl* textHLLS;
	wxTextCtrl* textHPC;
	wxChoice* choiceProfile;
	wxTextCtrl* textMultiCase;
	wxCheckBox* checkWriteSFP;
	wxCheckBox* checkWriteLVTargObj;
	wxCheckBox* checkWriteLVDCPresettings;

	// Save data
	std::vector<wxTextCtrlData> textCtrlData;
	std::vector<wxChoiceData> choiceData;
	std::vector<wxCheckBoxData> checkBoxData;

	// This class handles events
	DECLARE_EVENT_TABLE()
};