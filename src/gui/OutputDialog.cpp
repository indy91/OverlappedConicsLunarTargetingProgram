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

#include "OutputDialog.h"
#include <wx/stattext.h>
#include <wx/statline.h>

BEGIN_EVENT_TABLE(OutputDialog, wxDialog)
EVT_CLOSE(OutputDialog::OnCloseWindow)
END_EVENT_TABLE()

OutputDialog::OutputDialog(const wxString& title, const std::vector<std::string>& data) : wxDialog(NULL, wxID_ANY, title,
    wxDefaultPosition, wxSize(1024, 768), wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxDIALOG_NO_PARENT)
{

    wxString arr;

    for (unsigned i = 0; i < data.size(); i++)
    {
        arr.append(data[i]);
        arr.append("\n");
    }

    wxTextCtrl* text = new wxTextCtrl(this, wxID_ANY, arr, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);

    wxFont font = text->GetFont();

    font.SetFamily(wxFONTFAMILY_TELETYPE);

    text->SetFont(font);
}

void OutputDialog::OnCloseWindow(wxCloseEvent& WXUNUSED(event))
{
    Destroy();
}