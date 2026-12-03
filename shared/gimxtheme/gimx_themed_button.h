
#ifndef GIMX_THEMED_BUTTON_H
#define GIMX_THEMED_BUTTON_H

#include <wx/control.h>
#include <wx/colour.h>
#include <wx/string.h>

class GimxThemedButton : public wxControl
{
public:
    GimxThemedButton(
        wxWindow* parent,
        wxWindowID id,
        const wxString& label,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = 0,
        const wxValidator& validator = wxDefaultValidator,
        const wxString& name = wxEmptyString);

    void SetThemeColors(
        const wxColour& normal,
        const wxColour& hover,
        const wxColour& pressed,
        const wxColour& disabled,
        const wxColour& text,
        const wxColour& disabledText);

    wxSize DoGetBestSize() const override;

private:
    void OnPaint(wxPaintEvent& event);
    void OnMouseEnter(wxMouseEvent& event);
    void OnMouseLeave(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnCaptureLost(wxMouseCaptureLostEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnKeyUp(wxKeyEvent& event);
    void SendButtonEvent();

    wxColour m_normal;
    wxColour m_hover;
    wxColour m_pressedColour;
    wxColour m_disabled;
    wxColour m_text;
    wxColour m_disabledText;

    bool m_hovered;
    bool m_pressed;
    bool m_keyPressed;
};

#endif
