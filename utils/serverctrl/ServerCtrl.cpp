
#include "stdafx.h"
#include "ServerCtrl.h"
#include "ServerCtrlDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


BEGIN_MESSAGE_MAP( CServerCtrlApp, CWinApp )
ON_COMMAND( ID_HELP, CWinApp::OnHelp )
END_MESSAGE_MAP()


CServerCtrlApp::CServerCtrlApp()
{
}


CServerCtrlApp theApp;


BOOL CServerCtrlApp::InitInstance()
{

#ifdef _AFXDLL
	Enable3dControls();
#else
	Enable3dControlsStatic();
#endif

	CServerCtrlDlg dlg;
	m_pMainWnd    = &dlg;
	int nResponse = dlg.DoModal();
	if ( nResponse == IDOK )
	{
	}
	else if ( nResponse == IDCANCEL )
	{
	}

	return FALSE;
}
