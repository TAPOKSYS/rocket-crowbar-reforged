
#ifdef _WIN32
#include "winsani_in.h"
#include <windows.h>
#include "winsani_out.h"
#else
#include "port.h"
#include <dlfcn.h>
#endif

typedef struct
{
	char server[256];

	int *p_nresults;
	int *p_ndone;

	DWORD hThreadId;
	HANDLE hThread;
	HANDLE hEventDone;
} trace_params_t;

static trace_params_t tp;

struct trace_options_s
{
	unsigned char ucTTL;
	unsigned char a[7];
};

struct
{
	DWORD dwAddress;
	unsigned long ulStatus, ulRoundTripTime;
	unsigned char a[8];
	struct trace_options_s Options;
} traceReturn;







int Trace_GetHopCount( char *pServer, int nMaxHops )
{
#ifdef _WIN32
	HMODULE hICMP;
	HANDLE hIP;
	DWORD *dwIPAddr;
	struct hostent *pHostEnt;
	struct trace_options_s traceOptions;
	int c;

	HANDLE( WINAPI * pfnICMPCreateFile )
	( VOID );
	BOOL( WINAPI * pfnICMPCloseFile )
	( HANDLE );
	DWORD( WINAPI * pfnICMPSendEcho )
	( HANDLE, DWORD, LPVOID, WORD, LPVOID, LPVOID, DWORD, DWORD );

	hICMP = ::LoadLibrary( "ICMP.DLL" );

	pfnICMPCreateFile = ( HANDLE( WINAPI * )( VOID ) )::GetProcAddress( hICMP, "IcmpCreateFile" );
	pfnICMPCloseFile  = ( BOOL( WINAPI  *)( HANDLE ) )::GetProcAddress( hICMP, "IcmpCloseHandle" );
	pfnICMPSendEcho   = ( DWORD( WINAPI   *)( HANDLE, DWORD, LPVOID, WORD, LPVOID, LPVOID, DWORD, DWORD ) )::GetProcAddress( hICMP, "IcmpSendEcho" );

	if ( !pfnICMPCreateFile ||
	     !pfnICMPCloseFile ||
	     !pfnICMPSendEcho )
	{
		return -1;
	}

	hIP = pfnICMPCreateFile();
	if ( !hIP )
	{
		return -1;
	}

	pHostEnt = gethostbyname( pServer );
	if ( !pHostEnt )
	{
		return -1;
	}

	dwIPAddr = (DWORD *)( *pHostEnt->h_addr_list );

	for ( c = 1; c <= nMaxHops; c++ )
	{
		traceOptions.ucTTL = (unsigned char)c;

		memset( &traceReturn, 0, sizeof( traceReturn ) );

		pfnICMPSendEcho( hIP, *dwIPAddr, 0, 0, &traceOptions, &traceReturn, sizeof( traceReturn ), 2000 );

		if ( traceReturn.dwAddress == *dwIPAddr )
			break;
	}







	pfnICMPCloseFile( hIP );

	::FreeLibrary( hICMP );

	if ( c > nMaxHops )
	{
		return -1;
	}

	return c;
#else
	return -1;
#endif
}







void Trace_Cleanup( void )
{
#ifdef _WIN32
	if ( tp.hThread )
	{
		TerminateThread( tp.hThread, 0 );
		CloseHandle( tp.hThread );
		tp.hThread = (HANDLE)0;
	}

	if ( tp.hEventDone )
	{
		CloseHandle( tp.hEventDone );
		tp.hEventDone = (HANDLE)0;
	}
#endif
}

#ifdef _WIN32







DWORD WINAPI Trace_ThreadFunction( LPVOID p )
{
	int *results;

	results = (int *)p;

	*results = Trace_GetHopCount( tp.server, 30 );
	SetEvent( tp.hEventDone );

	return 0;
}
#endif







void Trace_StartTrace( int *results, int *finished, const char *server )
{
#ifdef _WIN32
	tp.p_nresults = results;
	strncpy( tp.server, server, sizeof( tp.server ) - 1 );
	tp.server[sizeof( tp.server ) - 1] = '\0';

	*results = -1;

	Trace_Cleanup();

	tp.hEventDone = CreateEvent( NULL, TRUE, FALSE, NULL );
	if ( !tp.hEventDone )
	{
		return;
	}

	tp.p_ndone  = finished;
	*tp.p_ndone = 0;

	tp.hThread = CreateThread( NULL, 0, Trace_ThreadFunction, results, 0, &tp.hThreadId );
#endif
}







void Trace_Think( void )
{
#ifdef _WIN32
	if ( !tp.hEventDone )
		return;

	if ( WaitForSingleObject( tp.hEventDone, 0 ) == WAIT_OBJECT_0 )
	{
		Trace_Cleanup();
		*tp.p_ndone = 1;
	}
#endif
}