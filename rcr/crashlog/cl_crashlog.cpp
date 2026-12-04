#ifndef _WIN32
#include "hud.h"
#include "cl_util.h"
#include "rcr/crashlog/cl_crashlog.h"
#include <execinfo.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/ucontext.h>
#include <time.h>
#include <unistd.h>

static char s_szPath[512];

static void Put( int fd, const char *psz )
{
	if ( write( fd, psz, strlen( psz ) ) < 0 )
		return;
}

static void Hex( int fd, const char *pszName, unsigned long v )
{
	char line[96];
	snprintf( line, sizeof( line ), "%s %08lx\n", pszName, v );
	Put( fd, line );
}

static void OnCrash( int sig, siginfo_t *pInfo, void *pCtx )
{
	const int fd = open( s_szPath, O_WRONLY | O_CREAT | O_APPEND, 0644 );
	if ( fd >= 0 )
	{
		char line[128];
		snprintf( line, sizeof( line ), "==== signal %d time %ld client %.1f\n", sig, (long)time( NULL ), gEngfuncs.GetClientTime() );
		Put( fd, line );
		Hex( fd, "fault address", (unsigned long)pInfo->si_addr );
#if defined( __i386__ )
		ucontext_t *pUc = (ucontext_t *)pCtx;
		Hex( fd, "eip", (unsigned long)pUc->uc_mcontext.gregs[REG_EIP] );
		Hex( fd, "eax", (unsigned long)pUc->uc_mcontext.gregs[REG_EAX] );
		Hex( fd, "ebx", (unsigned long)pUc->uc_mcontext.gregs[REG_EBX] );
		Hex( fd, "ecx", (unsigned long)pUc->uc_mcontext.gregs[REG_ECX] );
		Hex( fd, "esp", (unsigned long)pUc->uc_mcontext.gregs[REG_ESP] );
#endif
		void *frames[48];
		const int n = backtrace( frames, 48 );
		Put( fd, "stack:\n" );
		backtrace_symbols_fd( frames, n, fd );
		Put( fd, "modules:\n" );
		const int maps = open( "/proc/self/maps", O_RDONLY );
		if ( maps >= 0 )
		{
			char buf[2048];
			ssize_t got;
			while ( ( got = read( maps, buf, sizeof( buf ) ) ) > 0 )
				if ( write( fd, buf, got ) < 0 )
					break;
			close( maps );
		}
		close( fd );
	}
	signal( sig, SIG_DFL );
	raise( sig );
}

void CrashLog_Init( void )
{
	snprintf( s_szPath, sizeof( s_szPath ), "%s/crash.log", gEngfuncs.pfnGetGameDirectory() );
	struct sigaction sa;
	memset( &sa, 0, sizeof( sa ) );
	sa.sa_sigaction = OnCrash;
	sa.sa_flags     = SA_SIGINFO | SA_RESETHAND;
	sigaction( SIGSEGV, &sa, NULL );
	sigaction( SIGBUS, &sa, NULL );
	sigaction( SIGABRT, &sa, NULL );
}
#else
#include "rcr/crashlog/cl_crashlog.h"
void CrashLog_Init( void ) {}
#endif
