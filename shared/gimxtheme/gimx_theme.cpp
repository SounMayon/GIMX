
#include "gimxtheme/gimx_theme.h"
#include "gimxtheme/gimx_themed_choice.h"
//#include "gimxtheme/gimx_themed_button.h"

#include <wx/frame.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/textctrl.h>
#include <wx/choice.h>
#include <wx/notebook.h>
#include <wx/combobox.h>
#include <wx/button.h>
#include <wx/statusbr.h>
#include <wx/config.h>
#include <wx/app.h>
#include <wx/intl.h>
#include <wx/checkbox.h>
#include <wx/radiobut.h>
#include <wx/statbox.h>
#include <wx/listbox.h>
#include <wx/listctrl.h>
#include <wx/grid.h>
#include <wx/stattext.h>
#include <wx/menu.h>

#ifdef __WXGTK__
#include <gtk/gtk.h>
#endif
#if defined(WIN32) && !wxCHECK_VERSION(3, 3, 0)
#include <windows.h>
#include <dwmapi.h>
#endif

namespace GimxTheme
{

static ThemeMode currentMode = Dark;

#ifdef __WXGTK__
static GtkCssProvider* gtkMenuThemeProvider = nullptr;
#endif

ThemeMode GetMode()
{
    return currentMode;
}

wxString TranslateUtf8(const char* text)
{
    return wxGetTranslation(wxString::FromUTF8(text));
}

ThemeMode LoadMode()
{
    bool dark = true;
    wxConfig config(wxT("GIMX-Reborn"), wxT("GIMX"));
    config.Read(wxT("/Appearance/Dark"), &dark, true);
    currentMode = dark ? Dark : Light;

#if wxCHECK_VERSION(3, 3, 0)
    if (wxTheApp)
        wxTheApp->SetAppearance(dark ? wxApp::Appearance::Dark : wxApp::Appearance::Light);
#endif
    return currentMode;
}

struct ThemePalette
{
    wxColour background;
    wxColour surface;
    wxColour input;
    wxColour text;
    wxColour accent;
};

static ThemePalette GetPalette(ThemeMode mode)
{
    if (mode == Dark)
    {
        return {
            wxColour(32, 36, 43),
            wxColour(40, 46, 54),
            wxColour(48, 56, 68),
            wxColour(230, 234, 240),
            wxColour(76, 141, 255)
        };
    }

    return {
        wxColour(243, 245, 248),
        wxColour(255, 255, 255),
        wxColour(255, 255, 255),
        wxColour(32, 40, 51),
        wxColour(39, 104, 199)
    };
}

#ifdef __WXGTK__
static void ApplyGtkMenuTheme(const ThemePalette& palette)
{
    GdkScreen* screen = gdk_screen_get_default();
    if (!screen)
        return;

    if (!gtkMenuThemeProvider)
    {
        gtkMenuThemeProvider = gtk_css_provider_new();
        gtk_style_context_add_provider_for_screen(
            screen,
            GTK_STYLE_PROVIDER(gtkMenuThemeProvider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    }

    const wxString background = palette.surface.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString text = palette.text.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString accent = palette.accent.GetAsString(wxC2S_HTML_SYNTAX);
    const wxString css =
        "menubar, menubar > menuitem { background-image: none; background-color: " + background + "; color: " + text + "; }\n"
        "menubar > menuitem:hover { background-color: " + accent + "; color: #ffffff; }\n"
        "menu { background-image: none; background-color: " + background + "; color: " + text + "; border-color: " + accent + "; }\n"
        "menuitem { background-image: none; background-color: " + background + "; color: " + text + "; }\n"
        "menuitem label { color: " + text + "; }\n"
        "menuitem:hover, menuitem:hover label { background-color: " + accent + "; color: #ffffff; }\n"
        "menuitem:disabled, menuitem:disabled label { color: #8a929e; }\n";
    const wxScopedCharBuffer utf8 = css.utf8_str();
    gtk_css_provider_load_from_data(
        gtkMenuThemeProvider,
        utf8.data(),
        -1,
        nullptr);
}
#endif

#ifdef __WXMSW__
static void ApplyMenuTheme(wxMenu* menu, const ThemePalette& palette)
{
    if (!menu)
        return;

    wxMenuItemList& items = menu->GetMenuItems();
    for (wxMenuItemList::compatibility_iterator node = items.GetFirst(); node; node = node->GetNext())
    {
        wxMenuItem* item = node->GetData();
        item->SetBackgroundColour(palette.surface);
        item->SetTextColour(palette.text);
        ApplyMenuTheme(item->GetSubMenu(), palette);
    }
}

static void ApplyMenuBarTheme(wxFrame* frame, const ThemePalette& palette)
{
    if (!frame || !frame->GetMenuBar())
        return;

    wxMenuBar* menuBar = frame->GetMenuBar();
    menuBar->SetBackgroundColour(palette.surface);
    menuBar->SetForegroundColour(palette.text);
    for (size_t i = 0; i < menuBar->GetMenuCount(); ++i)
        ApplyMenuTheme(menuBar->GetMenu(i), palette);
}
#endif

static void ApplyToWindow(
    wxWindow* window,
    const ThemePalette& palette)
{
    if (!window)
        return;

    window->SetForegroundColour(palette.text);
	if (wxDynamicCast(window, wxStatusBar))
    {
        window->SetBackgroundColour(palette.surface);
        window->SetForegroundColour(palette.text);
    }
    else if (wxDynamicCast(window, wxFrame))
    {
        window->SetBackgroundColour(palette.background);
    }
    else if (wxGrid* grid = wxDynamicCast(window, wxGrid))
    {
        grid->SetDefaultCellBackgroundColour(palette.input);
        grid->SetDefaultCellTextColour(palette.text);
        grid->SetLabelBackgroundColour(palette.surface);
        grid->SetLabelTextColour(palette.text);
        grid->SetGridLineColour(palette.surface.ChangeLightness(75));
        grid->SetSelectionBackground(palette.accent);
        grid->SetSelectionForeground(wxColour(255, 255, 255));
        for (int row = 0; row < grid->GetNumberRows(); ++row)
        {
            for (int col = 0; col < grid->GetNumberCols(); ++col)
            {
                grid->SetCellBackgroundColour(row, col, palette.input);
                grid->SetCellTextColour(row, col, palette.text);
            }
        }
    }
    else if (wxNotebook* notebook = wxDynamicCast(window, wxNotebook))
    {
#ifdef __WXMSW__
        notebook->SetThemeEnabled(false);
#endif
        notebook->SetBackgroundColour(palette.surface);
        notebook->SetForegroundColour(palette.text);
    }
    else if (wxDynamicCast(window, wxPanel) ||
             wxDynamicCast(window, wxScrolledWindow))
    {
        window->SetBackgroundColour(palette.surface);
    }
	else if (GimxThemedChoice* choice =
             wxDynamicCast(window, GimxThemedChoice))
	{
		choice->SetThemeColors(
			palette.input,
			palette.surface,
			palette.text,
			palette.accent);
	}
	else if (wxChoice* choice = wxDynamicCast(window, wxChoice))
	{
#ifdef __WXMSW__
		choice->SetThemeEnabled(false);
#endif
		choice->SetBackgroundColour(palette.input);
		choice->SetForegroundColour(palette.text);
	}
	else if (wxDynamicCast(window, wxComboBox))
    {
#ifdef __WXMSW__
        // Allow Windows dropdown controls to use the GIMX theme colors.
        window->SetThemeEnabled(false);
#endif
        window->SetBackgroundColour(palette.input);
        window->SetForegroundColour(palette.text);
    }
    else if (wxDynamicCast(window, wxTextCtrl))
    {
        window->SetBackgroundColour(palette.input);
        window->SetForegroundColour(palette.text);
    }
    else if (wxDynamicCast(window, wxCheckBox) ||
             wxDynamicCast(window, wxRadioButton) ||
             wxDynamicCast(window, wxListBox) ||
             wxDynamicCast(window, wxListCtrl))
    {
        window->SetBackgroundColour(palette.surface);
        window->SetForegroundColour(palette.text);
    }
    else if (wxStaticBox* staticBox = wxDynamicCast(window, wxStaticBox))
    {
#ifdef __WXMSW__
        staticBox->SetThemeEnabled(false);
#endif
        staticBox->SetBackgroundColour(palette.surface);
        staticBox->SetForegroundColour(palette.text);
    }
    else if (wxButton* button = wxDynamicCast(window, wxButton))
    {
#ifdef __WXMSW__
        button->SetThemeEnabled(false);
#endif
        // Preserve the red marker used for bindings whose device is missing.
        if (button->GetBackgroundColour() != wxColour(255, 0, 0))
            button->SetBackgroundColour(palette.input);
        button->SetForegroundColour(palette.text);
    }
/* 	else if (GimxThemedButton* button =
		 wxDynamicCast(window, GimxThemedButton))
    {
        const wxColour disabledText(155, 162, 172);

        button->SetThemeColors(
            palette.accent,
            palette.accent.ChangeLightness(115),
            palette.accent.ChangeLightness(80),
            palette.surface,
            wxColour(255, 255, 255),
            disabledText);
    } */
    wxWindowList::compatibility_iterator node =
        window->GetChildren().GetFirst();

    while (node)
    {
        ApplyToWindow(node->GetData(), palette);
        node = node->GetNext();
    }

    window->Refresh(true);
}

void Apply(wxWindow* window, ThemeMode mode)
{
    if (!window)
        return;

    const ThemePalette palette = GetPalette(mode);
#ifdef __WXGTK__
    ApplyGtkMenuTheme(palette);
#endif
#if wxCHECK_VERSION(3, 3, 0)
    if (wxTheApp)
        wxTheApp->SetAppearance(mode == Dark ? wxApp::Appearance::Dark : wxApp::Appearance::Light);
#endif
#if defined(WIN32) && !wxCHECK_VERSION(3, 3, 0)
    BOOL useDarkMode = mode == Dark;
    HRESULT hr = DwmSetWindowAttribute(
        window->GetHandle(), 20, &useDarkMode, sizeof(useDarkMode));
    if (FAILED(hr))
        DwmSetWindowAttribute(window->GetHandle(), 19, &useDarkMode, sizeof(useDarkMode));
#endif
    ApplyToWindow(window, palette);
#ifdef __WXMSW__
    if (wxFrame* frame = wxDynamicCast(window, wxFrame))
        ApplyMenuBarTheme(frame, palette);
#endif
    window->Layout();
    window->Update();
}

void SetMode(wxWindow* window, ThemeMode mode)
{
    currentMode = mode;
    wxConfig config(wxT("GIMX-Reborn"), wxT("GIMX"));
    config.Write(wxT("/Appearance/Dark"), mode == Dark);
    config.Flush();
    Apply(window, mode);
}

}
