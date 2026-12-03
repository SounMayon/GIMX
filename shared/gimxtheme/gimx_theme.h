
#ifndef GIMX_THEME_H
#define GIMX_THEME_H

#include <wx/window.h>
#include <wx/string.h>

namespace GimxTheme
{
    enum ThemeMode
    {
        Light,
        Dark
    };

    ThemeMode LoadMode();
    ThemeMode GetMode();
    wxString TranslateUtf8(const char* text);
    void Apply(wxWindow* window, ThemeMode mode);
    void SetMode(wxWindow* window, ThemeMode mode);
}

#endif
