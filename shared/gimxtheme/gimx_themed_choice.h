
#ifndef GIMX_THEMED_CHOICE_H
#define GIMX_THEMED_CHOICE_H

#include <wx/odcombo.h>
#include <wx/colour.h>

class GimxThemedChoice : public wxOwnerDrawnComboBox
{
public:
    GimxThemedChoice(
        wxWindow* parent,
        wxWindowID id,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        int n = 0,
        const wxString choices[] = nullptr,
        long style = 0,
        const wxValidator& validator = wxDefaultValidator,
        const wxString& name = wxASCII_STR(wxComboBoxNameStr));

	wxString GetStringSelection() const
	{
		return wxItemContainerImmutable::GetStringSelection();
	}

    void SetThemeColors(
        const wxColour& input,
        const wxColour& surface,
        const wxColour& text,
        const wxColour& accent);

protected:
    void OnDrawItem(
        wxDC& dc,
        const wxRect& rect,
        int item,
        int flags) const override;

    void OnDrawBackground(
        wxDC& dc,
        const wxRect& rect,
        int item,
        int flags) const override;

private:
    wxColour m_input;
    wxColour m_surface;
    wxColour m_text;
    wxColour m_accent;
};

#endif
