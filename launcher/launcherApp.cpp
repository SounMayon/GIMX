/*
 Copyright (c) 2011 Mathieu Laurendeau <mat.lau@laposte.net>
 License: GPLv3
 */

#include "wx_pch.h"
#include "launcherApp.h"
#include <gimxtheme/gimx_theme.h>

//(*AppHeaders
#include "gimx-launcher.h"
#include <wx/image.h>
#include <wx/icon.h>
//*)

#if defined(WIN32) && !wxCHECK_VERSION(3, 3, 0)
#include <windows.h>
#include <dwmapi.h>
#endif

#ifndef WIN32
void gtk_init_hack(void) __attribute__((constructor));
void gtk_init_hack(void)  // This will always run before main()
{
  if(setregid(getegid(), -1) == -1)
  {
    fprintf(stderr, "setregid failed\n");
  }
}
#endif

IMPLEMENT_APP(launcherApp);

bool launcherApp::OnInit()
{
    GimxTheme::LoadMode();

    //(*AppInitialize
    bool wxsOK = true;
    wxInitAllImageHandlers();
    if ( wxsOK )
    {
	launcherFrame* Frame = new launcherFrame(0);
	GimxTheme::Apply(Frame, GimxTheme::GetMode());

#ifdef WIN32
	wxIcon appIcon(wxT("A_GIMX_LAUNCHER"), wxBITMAP_TYPE_ICO_RESOURCE);
	if (appIcon.IsOk())
		Frame->SetIcon(appIcon);
#endif

        Frame->Show();
        SetTopWindow(Frame);
    }
    //*)
    return wxsOK;

}

int launcherApp::OnExit()
{
    return 0;
}
