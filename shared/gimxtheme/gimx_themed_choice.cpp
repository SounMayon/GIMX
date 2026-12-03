
#include "gimxtheme/gimx_themed_choice.h"

#include <wx/dc.h>
#include <wx/dcmemory.h>
#include <wx/bmpbndl.h>



static wxBitmapBundle CreateDropButtonBitmap(
    wxWindow* window,
    const wxColour& background,
    const wxColour& arrow)
{
    wxSize size = window->FromDIP(wxSize(18, 18));

    if (GimxThemedChoice* choice =
            wxDynamicCast(window, GimxThemedChoice))
    {
        const wxSize actualSize = choice->GetButtonSize();

        if (actualSize.x > 0 && actualSize.y > 0)
            size = actualSize;
    }

    wxBitmap bitmap(size.x, size.y, 32);

    wxMemoryDC dc;
    dc.SelectObject(bitmap);

    dc.SetBackground(wxBrush(background));
    dc.Clear();

    dc.SetPen(wxPen(arrow));
    dc.SetBrush(wxBrush(arrow));

    const wxPoint points[3] = {
        wxPoint(size.x / 2 - 4, size.y / 2 - 2),
        wxPoint(size.x / 2 + 4, size.y / 2 - 2),
        wxPoint(size.x / 2,     size.y / 2 + 3)
    };

    dc.DrawPolygon(3, points);
    dc.SelectObject(wxNullBitmap);

    return wxBitmapBundle::FromBitmap(bitmap);
}


GimxThemedChoice::GimxThemedChoice(
    wxWindow* parent,
    wxWindowID id,
    const wxPoint& pos,
    const wxSize& size,
    int n,
    const wxString choices[],
    long style,
    const wxValidator& validator,
    const wxString& name)
    : wxOwnerDrawnComboBox(
        parent,
        id,
        wxEmptyString,
        pos,
        size,
        n,
        choices,
        style | wxCB_READONLY | wxBORDER_SIMPLE,
        validator,
        name),
      m_input(48, 56, 68),
      m_surface(40, 46, 54),
      m_text(230, 234, 240),
      m_accent(76, 141, 255)
{
    Bind(wxEVT_COMBOBOX, [this](wxCommandEvent& event)
    {
        wxCommandEvent choiceEvent(wxEVT_CHOICE, GetId());
        choiceEvent.SetEventObject(this);
        choiceEvent.SetInt(GetSelection());
        GetEventHandler()->ProcessEvent(choiceEvent);
        event.Skip(false);
    });
}


void GimxThemedChoice::SetThemeColors(
    const wxColour& input,
    const wxColour& surface,
    const wxColour& text,
    const wxColour& accent)
{
    m_input = input;
    m_surface = surface;
    m_text = text;
    m_accent = accent;

#ifdef __WXMSW__
	SetThemeEnabled(false);
#endif

    wxVListBoxComboPopup* popup = GetVListBoxComboPopup();

    if (popup)
    {
        popup->SetBackgroundColour(m_surface);
        popup->SetForegroundColour(m_text);
        popup->Refresh();
    }

    SetBackgroundColour(m_input);
    SetForegroundColour(m_text);

    const wxBitmapBundle normal =
        CreateDropButtonBitmap(this, m_input, m_text);

    const wxBitmapBundle pressed =
        CreateDropButtonBitmap(this, m_accent, wxColour(255, 255, 255));

    const wxBitmapBundle hover =
        CreateDropButtonBitmap(this, m_surface, m_text);

    const wxBitmapBundle disabled =
        CreateDropButtonBitmap(this, m_input, wxColour(130, 138, 150));

    SetButtonBitmaps(normal, false, pressed, hover, disabled);

    Refresh();
}



void GimxThemedChoice::OnDrawBackground(
    wxDC& dc,
    const wxRect& rect,
    int /*item*/,
    int flags) const
{
    wxColour background = m_surface;

    if (flags & wxODCB_PAINTING_CONTROL)
    {
        background = m_input;
    }
    else if (flags & wxODCB_PAINTING_SELECTED)
    {
        background = m_accent;
    }

    dc.SetPen(wxPen(background));
    dc.SetBrush(wxBrush(background));
    dc.DrawRectangle(rect);
}

void GimxThemedChoice::OnDrawItem(
    wxDC& dc,
    const wxRect& rect,
    int item,
    int flags) const
{
    if (item == wxNOT_FOUND || item < 0 ||
        static_cast<unsigned int>(item) >= GetCount())
    {
        return;
    }

    const bool selected =
        !(flags & wxODCB_PAINTING_CONTROL) &&
        (flags & wxODCB_PAINTING_SELECTED);

    dc.SetTextForeground(selected ? *wxWHITE : m_text);

    const wxString label = GetString(
        static_cast<unsigned int>(item));

    const wxCoord textHeight = dc.GetCharHeight();

    dc.DrawText(
        label,
        rect.x + 6,
        rect.y + (rect.height - textHeight) / 2);
}
