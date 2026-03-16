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
#include <string>
#include <vector>

class OutputDialog : public wxDialog
{
public:
    OutputDialog(const wxString& title, const std::vector<std::string>& data);

    void OnCloseWindow(wxCloseEvent& event);

private:
    // This class handles events
    DECLARE_EVENT_TABLE()
};