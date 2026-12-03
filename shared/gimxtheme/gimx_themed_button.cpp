
#include "gimxtheme/gimx_themed_button.h"

#include <wx/dcbuffer.h>
#include <wx/dc.h>
#include <wx/settings.h>
#include <wx/dcclient.h>

GimxThemedButton::GimxThemedButton(
    wxWindow* parent,
    wxWindowID id,
    const wxString& label,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxValidator& validator,
    const wxString& name)
    : wxControl(
        parent,
        id,
        pos,
        size,
        style | wxBORDER_NONE | wxWANTS_CHARS,
        validator,
        name),
      m_normal(76, 141, 255),
      m_hover(96, 156, 255),
      m_pressedColour(48, 105, 205),
      m_disabled(65, 72, 82),
      m_text(255, 255, 255),
      m_disabledText(155, 162, 172),
      m_hovered(false),
      m_pressed(false),
      m_keyPressed(false)
{
    SetLabel(label);
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetMinSize(wxSize(80, 30));

    Bind(wxEVT_PAINT, &GimxThemedButton::OnPaint, this);
    Bind(wxEVT_ENTER_WINDOW, &GimxThemedButton::OnMouseEnter, this);
    Bind(wxEVT_LEAVE_WINDOW, &GimxThemedButton::OnMouseLeave, this);
    Bind(wxEVT_LEFT_DOWN, &GimxThemedButton::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &GimxThemedButton::OnLeftUp, this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &GimxThemedButton::OnCaptureLost, this);
    Bind(wxEVT_KEY_DOWN, &GimxThemedButton::OnKeyDown, this);
    Bind(wxEVT_KEY_UP, &GimxThemedButton::OnKeyUp, this);
}

void GimxThemedButton::SetThemeColors(
    const wxColour& normal,
    const wxColour& hover,
    const wxColour& pressed,
    const wxColour& disabled,
    const wxColour& text,
    const wxColour& disabledText)
{
    m_normal = normal;
    m_hover = hover;
    m_pressedColour = pressed;
    m_disabled = disabled;
    m_text = text;
    m_disabledText = disabledText;

    Refresh();
}

wxSize GimxThemedButton::DoGetBestSize() const
{
    wxClientDC dc(const_cast<GimxThemedButton*>(this));
    dc.SetFont(GetFont());

    wxCoord width = 0;
    wxCoord height = 0;
    dc.GetTextExtent(GetLabel(), &width, &height);

    return wxSize(
        width + FromDIP(28),
        wxMax(height + FromDIP(14), FromDIP(30)));
}

void GimxThemedButton::OnPaint(wxPaintEvent& event)
{
    wxAutoBufferedPaintDC dc(this);

    const wxSize size = GetClientSize();

    const wxColour background = GetBackgroundColour();
    dc.SetBackground(wxBrush(background));
    dc.Clear();

    wxColour fill = m_normal;
    wxColour text = m_text;

    if (!IsEnabled())
    {
        fill = m_disabled;
        text = m_disabledText;
    }
    else if (m_pressed || m_keyPressed)
    {
        fill = m_pressedColour;
    }
    else if (m_hovered)
    {
        fill = m_hover;
    }

    dc.SetPen(wxPen(fill));
    dc.SetBrush(wxBrush(fill));
    dc.DrawRectangle(0, 0, size.x, size.y);

    dc.SetFont(GetFont());
    dc.SetTextForeground(text);

    wxCoord textWidth = 0;
    wxCoord textHeight = 0;
    dc.GetTextExtent(GetLabel(), &textWidth, &textHeight);

    dc.DrawText(
        GetLabel(),
        (size.x - textWidth) / 2,
        (size.y - textHeight) / 2);

    if (HasFocus() && IsEnabled())
    {
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.SetPen(wxPen(text, 1, wxPENSTYLE_DOT));
        dc.DrawRectangle(3, 3, wxMax(0, size.x - 7), wxMax(0, size.y - 7));
    }

    event.Skip(false);
}

void GimxThemedButton::OnMouseEnter(wxMouseEvent& event)
{
    m_hovered = true;
    Refresh();
    event.Skip();
}

void GimxThemedButton::OnMouseLeave(wxMouseEvent& event)
{
    m_hovered = false;

    if (!HasCapture())
        m_pressed = false;

    Refresh();
    event.Skip();
}

void GimxThemedButton::OnLeftDown(wxMouseEvent& event __attribute__((unused)))
{
    if (!IsEnabled())
        return;

    SetFocus();
    m_pressed = true;

    if (!HasCapture())
        CaptureMouse();

    Refresh();
}

void GimxThemedButton::OnLeftUp(wxMouseEvent& event)
{
    if (!m_pressed)
    {
        event.Skip();
        return;
    }

    const bool activate =
        IsEnabled() && GetClientRect().Contains(event.GetPosition());

    m_pressed = false;

    if (HasCapture())
        ReleaseMouse();

    Refresh();

    if (activate)
        SendButtonEvent();
}

void GimxThemedButton::OnCaptureLost(wxMouseCaptureLostEvent& event)
{
    m_pressed = false;
    Refresh();
    event.Skip();
}

void GimxThemedButton::OnKeyDown(wxKeyEvent& event)
{
    const int key = event.GetKeyCode();

    if (IsEnabled() &&
        (key == WXK_SPACE || key == WXK_RETURN ||
         key == WXK_NUMPAD_ENTER))
    {
        if (!m_keyPressed)
        {
            m_keyPressed = true;
            Refresh();
        }
        return;
    }

    event.Skip();
}

void GimxThemedButton::OnKeyUp(wxKeyEvent& event)
{
    const int key = event.GetKeyCode();

    if (key == WXK_SPACE || key == WXK_RETURN ||
        key == WXK_NUMPAD_ENTER)
    {
        const bool activate = m_keyPressed && IsEnabled();

        m_keyPressed = false;
        Refresh();

        if (activate)
            SendButtonEvent();

        return;
    }

    event.Skip();
}

void GimxThemedButton::SendButtonEvent()
{
    wxCommandEvent event(wxEVT_BUTTON, GetId());
    event.SetEventObject(this);
    GetEventHandler()->ProcessEvent(event);
}
