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

#include "OCLTPApp.h"
#include <wx/notebook.h>
#include <wx/fileconf.h>
#include "OutputDialog.h"
#include <array>

enum
{
	ID_Button_Calculate = 1,
	ID_Button_MultiCase_Calculate,
};

bool OCLTPApp::OnInit()
{
	// Create the main application window
	OCLTPFrame* frame = new OCLTPFrame("Overlapped Conics Lunar Targeting Program");
	// Show it
	frame->Show(true);
	// Start the event loop
	return true;
}

// Event table for MyFrame
BEGIN_EVENT_TABLE(OCLTPFrame, wxFrame)
EVT_MENU(wxID_ABOUT, OCLTPFrame::OnAbout)
EVT_MENU(wxID_OPEN, OCLTPFrame::OnOpen)
EVT_MENU(wxID_SAVEAS, OCLTPFrame::OnSaveAs)
EVT_BUTTON(ID_Button_Calculate, OCLTPFrame::OnButtonCalc)
EVT_BUTTON(ID_Button_MultiCase_Calculate, OCLTPFrame::OnButtonMultiCaseCalc)
END_EVENT_TABLE()

OCLTPFrame::OCLTPFrame(const wxString& title)
	: wxFrame(NULL, wxID_ANY, title)
{
	// Create a menu bar
	wxMenu* fileMenu = new wxMenu;
	// The “About” item should be in the help menu
	wxMenu* helpMenu = new wxMenu;
	helpMenu->Append(wxID_ABOUT, wxT("&About...\tF1"),
		wxT("Show about dialog"));

	fileMenu->Append(wxID_OPEN, "Open...\tCtrl+O");
	fileMenu->AppendSeparator();
	fileMenu->Append(wxID_SAVEAS, "Save As...\tF12");
	fileMenu->AppendSeparator();
	fileMenu->Append(wxID_EXIT, "Exit",
		"Quit this program");
	// Now append the freshly created menu to the menu bar...
	wxMenuBar* menuBar = new wxMenuBar();
	menuBar->Append(fileMenu, wxT("&File"));
	menuBar->Append(helpMenu, wxT("&Help"));
	// ... and attach this menu bar to the frame
	SetMenuBar(menuBar);
	// Create a status bar just for fun
	CreateStatusBar(2);
	SetStatusText(wxT("Welcome to the Overlapped Conics Lunar Targeting Program!"));

	// Create a top-level panel to hold all the contents of the frame
	wxPanel* panel = new wxPanel(this, wxID_ANY);

	// Set up the sizer for the frame and resize the frame
	// according to its contents
	wxBoxSizer* topSizer = new wxBoxSizer(wxHORIZONTAL);
	topSizer->SetMinSize(1024, 598);
	topSizer->Add(panel, 1, wxEXPAND);
	SetSizerAndFit(topSizer);

	wxArrayString strings;
	int minX, minY, diffX, diffY, Y, difftext;

	minX = 10;
	minY = 10;
	diffX = 100;
	diffY = 32;
	difftext = 4;

	Y = minY;

	new wxStaticText(panel, wxID_ANY, "Earth Constants", wxPoint(minX, Y + difftext));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Pad Latitude", wxPoint(minX, Y + difftext));
	Add(textLaunchpadLat = new wxTextCtrl(panel, wxID_ANY, "28.608389", wxPoint(minX + diffX, Y)), "/EarthConstants/PadLatitude");
	textLaunchpadLat->SetToolTip(wxT("Geocentric launchpad latitude in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Pad Longitude", wxPoint(minX, Y + difftext));
	Add(textLaunchpadLng = new wxTextCtrl(panel, wxID_ANY, "-80.604333", wxPoint(minX + diffX, Y)), "/EarthConstants/PadLongitude");
	textLaunchpadLng->SetToolTip(wxT("Geocentric launchpad longitude in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Launch Arc", wxPoint(minX, Y + difftext));
	Add(textEPF1P = new wxTextCtrl(panel, wxID_ANY, "26.49", wxPoint(minX + diffX, Y)), "/EarthConstants/LaunchArc");
	textEPF1P->SetToolTip(wxT("Powered flight angle at launch in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Launch Time", wxPoint(minX, Y + difftext));
	Add(textTPF1P = new wxTextCtrl(panel, wxID_ANY, "0.197911", wxPoint(minX + diffX, Y)), "/EarthConstants/LaunchTime");
	textTPF1P->SetToolTip(wxT("First time of powered flight for launch in hours"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "EPO Altitude", wxPoint(minX, Y + difftext));
	Add(textEPOAltitude = new wxTextCtrl(panel, wxID_ANY, "100.0", wxPoint(minX + diffX, Y)), "/EarthConstants/EPOAltitude");
	textEPOAltitude->SetToolTip(wxT("Altitude of EPO in nautical miles"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "KC", wxPoint(minX, Y + difftext));
	Add(textKC = new wxTextCtrl(panel, wxID_ANY, "5", wxPoint(minX + diffX, Y)), "/EarthConstants/KC");
	textKC->SetToolTip(wxT("Trajectory type flag. Half revs between launch and TLI. Even = Atlantic window, odd = Pacific window"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "TLI Arc", wxPoint(minX, Y + difftext));
	Add(textEPF2P = new wxTextCtrl(panel, wxID_ANY, "25.56", wxPoint(minX + diffX, Y)), "/EarthConstants/TLIArc");
	textEPF2P->SetToolTip(wxT("Powered flight angle at injection in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "TLI Time", wxPoint(minX, Y + difftext));
	Add(textTPF2P = new wxTextCtrl(panel, wxID_ANY, "0.0894056", wxPoint(minX + diffX, Y)), "/EarthConstants/TLITime");
	textTPF2P->SetToolTip(wxT("First time of powered flight for injection in hours"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Injection Altitude", wxPoint(minX, Y + difftext));
	Add(textInjectionAltitude = new wxTextCtrl(panel, wxID_ANY, "155.08", wxPoint(minX + diffX, Y)), "/EarthConstants/InjectionAltitude");
	textInjectionAltitude->SetToolTip(wxT("Injection altitude in nautical miles"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Injection FPA", wxPoint(minX, Y + difftext));
	Add(textBETIP = new wxTextCtrl(panel, wxID_ANY, "6.5867", wxPoint(minX + diffX, Y)), "/EarthConstants/InjectionFPA");
	textBETIP->SetToolTip(wxT("Injection flight-path angle in degrees"));
	Y += diffY;

	Y += diffY;
	new wxButton(panel, ID_Button_Calculate, "Calculate",
		wxPoint(100, Y), wxDefaultSize);
	Y += diffY;
	Y += diffY;
	textMultiCase = new wxTextCtrl(panel, wxID_ANY, wxEmptyString, wxPoint(minX + diffX, Y), wxSize(192, 64), wxTE_MULTILINE);
	textMultiCase->AppendText("KC 7 5\n");
	textMultiCase->AppendText("ALP 72 81 90 99 108\n");
	textMultiCase->AppendText("DAY 16 18 21");
	textMultiCase->SetToolTip("Run multiple cases at once. Available options:\nKC = Half revs between launch and TLI\nALP = Launch azimuth\nDAY = Launch day");
	
	Y += diffY * 3;
	new wxButton(panel, ID_Button_MultiCase_Calculate, "Multi Case Calc",
		wxPoint(100, Y), wxDefaultSize);
	Y += diffY;

	minX += 300;
	Y = minY;
	new wxStaticText(panel, wxID_ANY, "Moon Constants", wxPoint(minX, Y + difftext));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "HLLS", wxPoint(minX, Y + difftext));
	Add(textHLLS = new wxTextCtrl(panel, wxID_ANY, "0.0", wxPoint(minX + diffX, Y)), "/MoonConstants/HLLS");
	textHLLS->SetToolTip(wxT("Lunar landing site altitude above mean radius in nautical miles"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "HPC", wxPoint(minX, Y + difftext));
	Add(textHPC = new wxTextCtrl(panel, wxID_ANY, "60.0", wxPoint(minX + diffX, Y)), "/MoonConstants/HPC");
	textHPC->SetToolTip(wxT("Altitude above lunar landing site of lunar flyby in nautical miles"));
	Y += diffY;

	minX += 300;
	Y = minY;
	new wxStaticText(panel, wxID_ANY, "Variables", wxPoint(minX, Y + difftext));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Profile", wxPoint(minX, Y + difftext));
	strings.clear();
	strings.Add("1: EPO, Flyby with given energy");
	strings.Add("2: EPO, Flyby, free-return");
	strings.Add("3: Direct Ascent, Flyby with given energy");
	strings.Add("4: Direct Ascent, Flyby, free-return");
	Add(choiceProfile = new wxChoice(panel, wxID_ANY, wxPoint(minX + diffX, Y + difftext), wxDefaultSize, strings), "Variables/Profile");
	choiceProfile->SetSelection(1);
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Year", wxPoint(minX, Y + difftext));
	Add(textYear = new wxTextCtrl(panel, wxID_ANY, "1969", wxPoint(minX + diffX, Y)), "Variables/Year");
	textYear->SetToolTip(wxT("Year of launch"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Month", wxPoint(minX, Y + difftext));
	Add(textMonth = new wxTextCtrl(panel, wxID_ANY, "7", wxPoint(minX + diffX, Y)), "Variables/Month");
	textMonth->SetToolTip(wxT("Month of launch"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Day", wxPoint(minX, Y + difftext));
	Add(textDay = new wxTextCtrl(panel, wxID_ANY, "16", wxPoint(minX + diffX, Y)), "Variables/Day");
	textDay->SetToolTip(wxT("Day of launch"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Launch Azimuth", wxPoint(minX, Y + difftext));
	Add(textLaunchAzimuth = new wxTextCtrl(panel, wxID_ANY, "72.0", wxPoint(minX + diffX, Y)), "Variables/LaunchAzimuth");
	textLaunchAzimuth->SetToolTip(wxT("Launch azimuth in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "EMP Azimuth", wxPoint(minX, Y + difftext));
	Add(textEMPAzimuth = new wxTextCtrl(panel, wxID_ANY, "270.0", wxPoint(minX + diffX, Y)), "Variables/EMPAzimuth");
	textEMPAzimuth->SetToolTip(wxT("Azimuth at the lunar SOI during TLC in Earth-Moon plane coordinates, in degrees"));
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "TLI Energy", wxPoint(minX, Y + difftext));
	Add(textTLIEnergy = new wxTextCtrl(panel, wxID_ANY, "-8000000.0", wxPoint(minX + diffX, Y)), "Variables/TLIEnergy");
	textTLIEnergy->SetToolTip(wxT("Energy at TLI in TBD units"));
	Y += diffY;
	Y += diffY;

	new wxStaticText(panel, wxID_ANY, "Output Options", wxPoint(minX, Y + difftext));
	Y += diffY;

	checkWriteSFP = new wxCheckBox(panel, wxID_ANY, "Write SFP", wxPoint(minX, Y + difftext));
	Y += diffY;
	checkWriteLVTargObj = new wxCheckBox(panel, wxID_ANY, "Write LV Objectives", wxPoint(minX, Y + difftext));
	Y += diffY;
	checkWriteLVDCPresettings = new wxCheckBox(panel, wxID_ANY, "Write LVDC Presettings", wxPoint(minX, Y + difftext));
	Y += diffY;
};

void SaveTextCtrl(wxFileConfig* config, wxTextCtrl* ctrl, wxString str)
{
	config->Write(str, ctrl->GetLineText(0));
}

void LoadTextCtrl(wxFileConfig* config, wxTextCtrl* ctrl, wxString str)
{
	wxString strtemp;
	if (config->Read(str, &strtemp)) ctrl->ChangeValue(strtemp);
}

void SaveChoiceBox(wxFileConfig* config, wxChoice* ctrl, wxString str)
{
	config->Write(str, ctrl->GetSelection());
}

void LoadChoiceBox(wxFileConfig* config, wxChoice* ctrl, wxString str)
{
	int inttemp;
	if (config->Read(str, &inttemp)) ctrl->SetSelection(inttemp);
}

void SaveCheckBox(wxFileConfig* config, wxCheckBox* ctrl, wxString str)
{
	config->Write(str, ctrl->GetValue());
}

void LoadCheckBox(wxFileConfig* config, wxCheckBox* ctrl, wxString str)
{
	bool bTemp;
	if (config->Read(str, &bTemp)) ctrl->SetValue(bTemp);
}

void OCLTPFrame::OnOpen(wxCommandEvent& event)
{
	wxFileDialog openFileDialog(this, "Select File", "", "", "Text files (*.txt)|*.txt", wxFD_OPEN);

	if (openFileDialog.ShowModal() == wxID_CANCEL)
		return;

	wxFileConfig config("OCLTP", wxEmptyString, openFileDialog.GetPath());

	for (unsigned i = 0; i < textCtrlData.size(); i++)
	{
		LoadTextCtrl(&config, textCtrlData[i].text, textCtrlData[i].name);
	}
	for (unsigned i = 0; i < choiceData.size(); i++)
	{
		LoadChoiceBox(&config, choiceData[i].choice, choiceData[i].name);
	}
	for (unsigned i = 0; i < checkBoxData.size(); i++)
	{
		LoadCheckBox(&config, checkBoxData[i].checkBox, checkBoxData[i].name);
	}
}

void OCLTPFrame::OnSaveAs(wxCommandEvent& event)
{
	wxFileDialog saveFileDialog(this, "Select File", "", "", "Txt files (*.txt)|*.txt", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);

	if (saveFileDialog.ShowModal() == wxID_CANCEL)
		return;

	wxFileConfig config("OCLTP", wxEmptyString, saveFileDialog.GetPath(), wxEmptyString, wxCONFIG_USE_LOCAL_FILE | wxCONFIG_USE_RELATIVE_PATH);

	for (unsigned i = 0; i < textCtrlData.size(); i++)
	{
		SaveTextCtrl(&config, textCtrlData[i].text, textCtrlData[i].name);
	}
	for (unsigned i = 0; i < choiceData.size(); i++)
	{
		SaveChoiceBox(&config, choiceData[i].choice, choiceData[i].name);
	}
	for (unsigned i = 0; i < checkBoxData.size(); i++)
	{
		SaveCheckBox(&config, checkBoxData[i].checkBox, checkBoxData[i].name);
	}
}

void OCLTPFrame::OnQuit(wxCommandEvent& event)
{
	// Destroy the frame
	Close();
}

void OCLTPFrame::OnAbout(wxCommandEvent& event)
{
	wxString msg;
	msg.Printf(wxT("Hello and welcome to %s"),
		wxVERSION_STRING);
	wxMessageBox(msg, wxT("About Minimal"),
		wxOK | wxICON_INFORMATION, this);
}

void OCLTPFrame::OnButtonCalc(wxCommandEvent& event)
{
	OCLTP::OCLTPInputs in;
	OCLTP::OCLTPConstants cnst;
	OCLTP::OCLTPOutputs out;

	if (GetGeneralInputs(in)) return;

	OCLTP::OCLTP ocltp;

	ocltp.MAIN(cnst, in, out);

	OutputDialog* dialog;

	for (unsigned i = 0; i < out.OutputData.size(); i++)
	{
		dialog = new OutputDialog(out.OutputData[i].Title, out.OutputData[i].Data);
		dialog->Show();
	}
}

void OCLTPFrame::OnButtonMultiCaseCalc(wxCommandEvent& event)
{
	unsigned int size = textMultiCase->GetNumberOfLines();

	if (size == 0U || size > 3)
	{
		SetStatusText("Number of lines invalid!");
		return;
	}

	OCLTP::OCLTPInputs in_base, in;
	std::vector< OCLTP::OCLTPInputs> inarr;
	if (GetGeneralInputs(in_base)) return;

	char Buffer[128];
	std::vector<int> type, MAX;
	std::string strTemp;
	int a, tempLength;

	const int n = size;
	std::vector<int> i;
	i.resize(n + 1);
	for (a = 0; a < n + 1; a++)
	{
		i[a] = 0;
	}

	int p = 0;
	std::vector<std::array<double, 5>> dTemp;

	MAX.resize(n + 1);
	dTemp.resize(n);
	type.resize(n);
	sprintf_s(Buffer, "");

	// Process inputs
	for (int a = 0; a < size; a++)
	{
		tempLength = sscanf_s(textMultiCase->GetLineText(a), "%s %lf %lf %lf %lf %lf", Buffer, 128, &dTemp[a][0], &dTemp[a][1], &dTemp[a][2], &dTemp[a][3], &dTemp[a][4]);
		if (tempLength < 2)
		{
			SetStatusText("Invalid data!");
			return;
		}
		// Check type
		strTemp.assign(Buffer);
		if (strTemp == "DAY")
		{
			type[a] = 1;
		}
		else if (strTemp == "ALP")
		{
			type[a] = 2;
		}
		else if (strTemp == "KC")
		{
			type[a] = 3;
		}
		else if (strTemp == "BETIP")
		{
			type[a] = 4;
		}
		else
		{
			SetStatusText("Invalid type!");
			return;
		}
		MAX[a] = tempLength - 1;
	}

	while (i[n] == 0)
	{
		// Do stuff
		in = in_base;

		for (a = 0; a < size; a++)
		{
			if (type[a] == 1)
			{
				in.Day = (int)(dTemp[a][i[a]]);
			}
			else if (type[a] == 2)
			{
				in.ALP = dTemp[a][i[a]];
			}
			else if (type[a] == 3)
			{
				in.KC = (int)(dTemp[a][i[a]]);
			}
			else if (type[a] == 4)
			{
				in.BETIP = dTemp[a][i[a]];
			}
		}

		inarr.push_back(in);

		//Now, after you've done your stuff, we need to increment all of the indicies correctly.
		i[0]++;
		// p = 0;//Commented out, because it's replaced by a more efficient alternative below.
		while (i[p] == MAX[p]) {//(or "MAX[p]" if each "for" loop is different. Note that from an English point of view, this is more like "if(i[p]==MAX". (Initially i[0]) If this is true, then i[p] is reset to 0, and i[p+1] is incremented.
			i[p] = 0;
			i[++p]++; //increase p by 1, and increase the next (p+1)th index
			if (i[p] != MAX[p])
				p = 0;//Alternatively, "p=0" can be inserted above (currently commented-out). This one's more efficient though, since it only resets p when it actually needs to be reset!
		}
	}

	OCLTP::OCLTP ocltp;

	OCLTP::OCLTPConstants cnst;
	OCLTP::OCLTPOutputs out;

	ocltp.MAIN(cnst, inarr, out);

	OutputDialog* dialog;

	for (unsigned i = 0; i < out.OutputData.size(); i++)
	{
		dialog = new OutputDialog(out.OutputData[i].Title, out.OutputData[i].Data);
		dialog->Show();
	}
}

int OCLTPFrame::GetGeneralInputs(OCLTP::OCLTPInputs& in)
{
	// Process inputs
	if (GetInteger(textYear, "Year", &in.Year)) return 1;
	if (GetInteger(textMonth, "Month", &in.Month)) return 1;
	if (GetInteger(textDay, "Day", &in.Day)) return 1;
	if (GetDouble(textLaunchpadLat, "Launchpad latitude", &in.MULP)) return 1;
	if (GetDouble(textLaunchpadLng, "Launchpad longitude", &in.LAMLP)) return 1;
	if (GetDouble(textLaunchAzimuth, "Launch azimuth", &in.ALP)) return 1;
	if (GetDouble(textEPF1P, "Launch arc", &in.EPF1P)) return 1;
	if (GetDouble(textTPF1P, "Launch time", &in.TPF1P)) return 1;
	if (GetDouble(textEPOAltitude, "EPO altitude", &in.HCOP)) return 1;
	if (GetDouble(textEPF2P, "Launch arc", &in.EPF2P)) return 1;
	if (GetDouble(textTPF2P, "Launch time", &in.TPF2P)) return 1;
	if (GetDouble(textInjectionAltitude, "Injection altitude", &in.HIP)) return 1;
	if (GetDouble(textBETIP, "Injection FPA", &in.BETIP)) return 1;
	if (GetInteger(textKC, "KC", &in.KC)) return 1;
	if (GetDouble(textEMPAzimuth, "KC", &in.EMPAZP)) return 1;
	if (GetDouble(textTLIEnergy, "TLI energy", &in.TLIENP)) return 1;
	if (GetDouble(textHLLS, "Landing site altitude", &in.HLLSP)) return 1;
	if (GetDouble(textHPC, "Flyby altitude", &in.HPCP)) return 1;

	in.Profile = choiceProfile->GetCurrentSelection();
	in.WriteSFP = checkWriteSFP->IsChecked();
	in.WriteLVObjectives = checkWriteLVTargObj->IsChecked();
	in.GeneratePresettings = checkWriteLVDCPresettings->IsChecked();

	return 0;
}

int OCLTPFrame::GetInteger(wxTextCtrl* text, const wxString& name, int* val)
{
	if (text->GetValue().ToInt(val) == false)
	{
		SetStatusText(name + " has invalid format!");
		return 1;
	}
	return 0;
}

int OCLTPFrame::GetDouble(wxTextCtrl* text, const wxString& name, double* val)
{
	if (text->GetValue().ToDouble(val) == false)
	{
		SetStatusText(name + " has invalid format!");
		return 1;
	}
	return 0;
}

void OCLTPFrame::Add(wxTextCtrl* text, const wxString& config)
{
	wxTextCtrlData data;

	data.text = text;
	data.name = config;

	textCtrlData.push_back(data);
}

void OCLTPFrame::Add(wxChoice* choice, const wxString& config)
{
	wxChoiceData data;

	data.choice = choice;
	data.name = config;

	choiceData.push_back(data);
}

void OCLTPFrame::Add(wxCheckBox* choice, const wxString& config)
{
	wxCheckBoxData data;

	data.checkBox = choice;
	data.name = config;

	checkBoxData.push_back(data);
}