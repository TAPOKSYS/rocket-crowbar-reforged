
#include "stdafx.h"
#include <afxpriv.h>
#include <mmsystem.h>
#include "ServerCtrl.h"
#include "ServerCtrlDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


#define ENGINE_ISSUE_COMMANDS 0x2

#define ENGINE_RETRIEVE_CONSOLE_CONTENTS 0x3

#define ENGINE_RETRIEVE_GET_CONSOLE_HEIGHT 0x4

#define ENGINE_RETRIEVE_SET_CONSOLE_HEIGHT 0x5


CServerCtrlDlg::CServerCtrlDlg( CWnd *pParent  )
    : CDialog( CServerCtrlDlg::IDD, pParent )
{
	m_hIcon = AfxGetApp()->LoadIcon( IDR_MAINFRAME );

	memset( &PI, 0, sizeof( PI ) );

	m_nPendingRequest = 0;
	m_nPendingLines   = 0;

	m_hMappedFile = (HANDLE)0;
	m_hSend       = (HANDLE)0;
	m_hReceive    = (HANDLE)0;

	m_bOnlyPumpIfMessageInQueue = FALSE;
}

void CServerCtrlDlg::DoDataExchange( CDataExchange *pDX )
{
	CDialog::DoDataExchange( pDX );
}

BEGIN_MESSAGE_MAP( CServerCtrlDlg, CDialog )
ON_WM_PAINT()
ON_WM_QUERYDRAGICON()
ON_BN_CLICKED( IDC_BTN_START, OnBtnStart )
ON_BN_CLICKED( IDC_BTN_EXECUTE, OnBtnExecute )
ON_BN_CLICKED( IDC_BTN_GET, OnBtnGet )
END_MESSAGE_MAP()

int CServerCtrlDlg::RunModalLoop( DWORD dwFlags )
{
	ASSERT( ::IsWindow( m_hWnd ) );
	ASSERT( !( m_nFlags & WF_MODALLOOP ) );

	BOOL bIdle      = TRUE;
	LONG lIdleCount = 0;
	BOOL bShowIdle  = ( dwFlags & MLF_SHOWONIDLE ) && !( GetStyle() & WS_VISIBLE );
	HWND hWndParent = ::GetParent( m_hWnd );
	m_nFlags |= ( WF_MODALLOOP | WF_CONTINUEMODAL );
	MSG *pMsg = &AfxGetThread()->m_msgCur;

	for ( ;; )
	{
		ASSERT( ContinueModal() );

		int iRet = RMLPreIdle();

		if ( iRet < 0 )
			goto ExitModal;
		else if ( iRet > 0 )
			continue;

		while ( bIdle &&
		        !::PeekMessage( pMsg, NULL, NULL, NULL, PM_NOREMOVE ) )
		{
			ASSERT( ContinueModal() );

			if ( bShowIdle )
			{
				ShowWindow( SW_SHOWNORMAL );
				UpdateWindow();
				bShowIdle = FALSE;
			}

			if ( !( dwFlags & MLF_NOIDLEMSG ) && hWndParent != NULL && lIdleCount == 0 )
			{
				::SendMessage( hWndParent, WM_ENTERIDLE, MSGF_DIALOGBOX, (LPARAM)m_hWnd );
			}
			if ( ( dwFlags & MLF_NOKICKIDLE ) ||
			     !SendMessage( WM_KICKIDLE, MSGF_DIALOGBOX, lIdleCount++ ) )
			{
				bIdle = FALSE;
			}
		}

		do
		{
			BOOL ShouldPump = TRUE;

			ASSERT( ContinueModal() );

			if ( m_bOnlyPumpIfMessageInQueue )
			{
				if ( !::PeekMessage( pMsg, NULL, NULL, NULL, PM_NOREMOVE ) )
				{
					ShouldPump = FALSE;
				}
			}

			if ( ShouldPump )
			{
				if ( !AfxGetThread()->PumpMessage() )
				{
					AfxPostQuitMessage( 0 );
					return -1;
				}

				if ( bShowIdle &&
				     ( pMsg->message == 0x118 || pMsg->message == WM_SYSKEYDOWN ) )
				{
					ShowWindow( SW_SHOWNORMAL );
					UpdateWindow();
					bShowIdle = FALSE;
				}

				if ( !ContinueModal() )
					goto ExitModal;

				if ( AfxGetThread()->IsIdleMessage( pMsg ) )
				{
					bIdle      = TRUE;
					lIdleCount = 0;
				}
			}

		} while ( ::PeekMessage( pMsg, NULL, NULL, NULL, PM_NOREMOVE ) );
	}
ExitModal:
	m_nFlags &= ~( WF_MODALLOOP | WF_CONTINUEMODAL );
	return m_nModalResult;
}

int CServerCtrlDlg::DoModal()
{
	ASSERT( m_lpszTemplateName != NULL || m_hDialogTemplate != NULL ||
	        m_lpDialogTemplate != NULL );

	LPCDLGTEMPLATE lpDialogTemplate = m_lpDialogTemplate;
	HGLOBAL hDialogTemplate         = m_hDialogTemplate;
	HINSTANCE hInst                 = AfxGetResourceHandle();
	if ( m_lpszTemplateName != NULL )
	{
		hInst           = AfxFindResourceHandle( m_lpszTemplateName, RT_DIALOG );
		HRSRC hResource = ::FindResource( hInst, m_lpszTemplateName, RT_DIALOG );
		hDialogTemplate = LoadResource( hInst, hResource );
	}
	if ( hDialogTemplate != NULL )
		lpDialogTemplate = (LPCDLGTEMPLATE)LockResource( hDialogTemplate );

	if ( lpDialogTemplate == NULL )
		return -1;

	HWND hWndParent = PreModal();
	AfxUnhookWindowCreate();
	BOOL bEnableParent = FALSE;
	if ( hWndParent != NULL && ::IsWindowEnabled( hWndParent ) )
	{
		::EnableWindow( hWndParent, FALSE );
		bEnableParent = TRUE;
	}

	TRY
	{
		AfxHookWindowCreate( this );
		if ( CreateDlgIndirect( lpDialogTemplate,
		                        CWnd::FromHandle( hWndParent ),
		                        hInst ) )
		{
			if ( m_nFlags & WF_CONTINUEMODAL )
			{
				DWORD dwFlags = MLF_SHOWONIDLE;
				if ( GetStyle() & DS_NOIDLEMSG )
					dwFlags |= MLF_NOIDLEMSG;
				VERIFY( RunModalLoop( dwFlags ) == m_nModalResult );
			}

			if ( m_hWnd != NULL )
				SetWindowPos( NULL, 0, 0, 0, 0, SWP_HIDEWINDOW | SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER );
		}
	}
	CATCH_ALL( e )
	{
		m_nModalResult = -1;
	}
	END_CATCH_ALL

	if ( bEnableParent )
		::EnableWindow( hWndParent, TRUE );
	if ( hWndParent != NULL && ::GetActiveWindow() == m_hWnd )
		::SetActiveWindow( hWndParent );

	DestroyWindow();
	PostModal();

	if ( m_lpszTemplateName != NULL || m_hDialogTemplate != NULL )
		UnlockResource( hDialogTemplate );
	if ( m_lpszTemplateName != NULL )
		FreeResource( hDialogTemplate );

	return m_nModalResult;
}

void CServerCtrlDlg::SetPumpIfQueued( BOOL bValue )
{
	m_bOnlyPumpIfMessageInQueue = bValue;
}


BOOL CServerCtrlDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	SetIcon( m_hIcon, TRUE );
	SetIcon( m_hIcon, FALSE );

	SetPumpIfQueued( TRUE );

	return TRUE;
}


void CServerCtrlDlg::OnPaint()
{
	if ( IsIconic() )
	{
		CPaintDC dc( this );

		SendMessage( WM_ICONERASEBKGND, (WPARAM)dc.GetSafeHdc(), 0 );

		int cxIcon = GetSystemMetrics( SM_CXICON );
		int cyIcon = GetSystemMetrics( SM_CYICON );
		CRect rect;
		GetClientRect( &rect );
		int x = ( rect.Width() - cxIcon + 1 ) / 2;
		int y = ( rect.Height() - cyIcon + 1 ) / 2;

		dc.DrawIcon( x, y, m_hIcon );
	}
	else
	{
		CDialog::OnPaint();
	}
}

HCURSOR CServerCtrlDlg::OnQueryDragIcon()
{
	return (HCURSOR)m_hIcon;
}








int CServerCtrlDlg::ProcessMappedResponse( void )
{
	char *psz;
	int *pBuffer;
	int i;
	char line[1024];
	char szwindow[4096];
	CEdit *pEdit;

	pBuffer = (int *)GetMappedBuffer( m_hMappedFile );

	if ( !pBuffer )
	{
		return 0;
	}

	if ( pBuffer[0] )
	{
		switch ( m_nPendingRequest )
		{
		case ENGINE_RETRIEVE_CONSOLE_CONTENTS:
			pEdit = (CEdit *)GetDlgItem( IDC_EDIT_CONSOLE );
			if ( pEdit )
			{
				szwindow[0] = '\0';

				for ( i = 0; i < m_nPendingLines; i++ )
				{
					psz = (char *)( pBuffer + 1 ) + 80 * i;
					strncpy( line, psz, 80 );
					line[79] = '\0';

					strcat( szwindow, line );
					if ( i != (m_nPendingLines)-1 )
					{
						strcat( szwindow, "\r\n" );
					}
				}

				pEdit->SetWindowText( szwindow );
			}
			break;

		default:
			break;
		}
	}

	m_nPendingRequest = 0;
	m_nPendingLines   = 0;

	ReleaseMappedBuffer( pBuffer );

	return 1;
}






LPVOID CServerCtrlDlg::GetMappedBuffer( HANDLE hfileBuffer )
{
	LPVOID pBuffer;
	pBuffer = MapViewOfFile( hfileBuffer, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, 0 );
	return pBuffer;
}






void CServerCtrlDlg::ReleaseMappedBuffer( LPVOID pBuffer )
{
	UnmapViewOfFile( pBuffer );
}






void CServerCtrlDlg::OnBtnStart( void )
{
	STARTUPINFO SI;

	if ( PI.hProcess )
	{
		DWORD dwEC;
		if ( GetExitCodeProcess( PI.hProcess, &dwEC ) )
		{
			if ( dwEC == STILL_ACTIVE )
			{
				return;
			}
			else
			{
				memset( &PI, 0, sizeof( PI ) );
				CloseHandles();
			}
		}
	}

	if ( PI.hProcess || m_hMappedFile || m_hSend || m_hReceive )
		return;

	SECURITY_ATTRIBUTES SA;
	memset( &SA, 0, sizeof( SA ) );
	SA.nLength = sizeof( SA );

	SA.bInheritHandle       = TRUE;
	SA.lpSecurityDescriptor = NULL;

	m_hMappedFile = CreateFileMapping( (HANDLE)0xFFFFFFFF, &SA, PAGE_READWRITE, 0, 16384, NULL );
	if ( !m_hMappedFile )
	{
		AfxMessageBox( "Couldn't create mapped file", MB_OK );
		return;
	}

	m_hSend    = CreateEvent( &SA, FALSE, FALSE, NULL );
	m_hReceive = CreateEvent( &SA, FALSE, FALSE, NULL );

	memset( &SI, 0, sizeof( SI ) );
	SI.cb = sizeof( SI );

	memset( &PI, 0, sizeof( PI ) );

	char sz[256];
	char szdir[256];

	sprintf( szdir, "d:\\quiver" );
	sprintf( sz, "%s\\hlds.exe +sv_lan 1 -HFILE %i -HPARENT %i -HCHILD %i", szdir, (int)m_hMappedFile, (int)m_hSend, (int)m_hReceive );

	if ( !CreateProcess( NULL, sz, &SA, NULL, TRUE, 0, NULL, szdir, &SI, &PI ) )
	{
		AfxMessageBox( "Couldn't create dedicated server process?  Correct path", MB_OK );
	}
}






CServerCtrlDlg::~CServerCtrlDlg( void )
{
	if ( PI.hProcess )
	{
		TerminateProcess( PI.hProcess, 0 );
		memset( &PI, 0, sizeof( PI ) );
	}

	CloseHandles();
}







void CServerCtrlDlg::OnBtnExecute( void )
{
	if ( !m_hSend || !m_hMappedFile )
		return;

	CEdit *pEdit = (CEdit *)GetDlgItem( IDC_EDIT_COMMANDS );
	if ( pEdit )
	{
		CString cmds;
		pEdit->GetWindowText( cmds );

		char *sz = (char *)GetMappedBuffer( m_hMappedFile );
		if ( sz )
		{
			*(int *)&sz[0] = ENGINE_ISSUE_COMMANDS;

			sprintf( sz + sizeof( int ), "%s\n", (char *)(LPCSTR)cmds );

			ReleaseMappedBuffer( sz );

			m_nPendingRequest = ENGINE_ISSUE_COMMANDS;

			SetEvent( m_hSend );
		}
	}
}






void CServerCtrlDlg::OnBtnGet( void )
{
	RefreshText();
}






void CServerCtrlDlg::CloseHandles( void )
{
	if ( m_hMappedFile )
	{
		CloseHandle( m_hMappedFile );
		m_hMappedFile = (HANDLE)0;
	}

	if ( m_hSend )
	{
		CloseHandle( m_hSend );
		m_hSend = (HANDLE)0;
	}

	if ( m_hReceive )
	{
		CloseHandle( m_hReceive );
		m_hReceive = (HANDLE)0;
	}
}






void CServerCtrlDlg::RefreshText( void )
{
	if ( !m_hSend || !m_hMappedFile )
		return;

	int i    = 0;
	char *sz = (char *)GetMappedBuffer( m_hMappedFile );
	if ( sz )
	{
		*(int *)&sz[i] = ENGINE_RETRIEVE_CONSOLE_CONTENTS;
		i += sizeof( int );

		*(int *)&sz[i] = 0;
		i += sizeof( int );

		*(int *)&sz[i] = 23;
		i += sizeof( int );

		ReleaseMappedBuffer( sz );

		m_nPendingRequest = ENGINE_RETRIEVE_CONSOLE_CONTENTS;
		m_nPendingLines   = 23 - 0 + 1;

		SetEvent( m_hSend );
	}
}







int CServerCtrlDlg::RMLPreIdle( void )
{
	static DWORD lastupdate;
	DWORD currenttime;

	if ( !m_hReceive || !m_hSend || !m_hMappedFile )
		return 0;

	currenttime = timeGetTime();
	if ( ( currenttime - lastupdate ) > 500 )
	{
		lastupdate = currenttime;

		RefreshText();
	}

	if ( WaitForSingleObject( m_hReceive, 0 ) == WAIT_OBJECT_0 )
	{
		ProcessMappedResponse();
	}

	return 0;
}