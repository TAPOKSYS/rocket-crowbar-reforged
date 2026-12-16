#ifdef RCBOT_EMBED

#ifdef _WIN32
#include <windows.h>
#define dlsym( h, n ) ( (void *)GetProcAddress( (HMODULE)( h ), ( n ) ) )
#else
#include <dlfcn.h>
#endif
#include <stdio.h>
#include <string.h>

#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "systems/rcbot_loader.h"
#include "rcr/satchel/sv_cult.h"
#include "../../external/rcbot/dlls/rcbot_host.h"

extern "C" void player( entvars_t *pev );
extern "C" int Rl_TripBeams( float ( *pOut )[7], int iMax );
extern "C" int Rl_TripAmmo( edict_t *pEdict );
extern "C" void Rl_TripCount( const edict_t *pOwner, int *piOwn, int *piAll );
bool RcrDoorEnds( edict_t *pDoor, float *pClosed, float *pOpen );
bool RcrButtonReady( edict_t *pButton );

typedef int ( *SetHostFn )( const rcbot_host_t * );
typedef void ( *GiveFn )( enginefuncs_t *, globalvars_t * );
typedef int ( *ApiFn )( DLL_FUNCTIONS *, int );

typedef int ( *RoamFn )( const float *, int, int, float *, int * );
static RoamFn s_pfnRoam = nullptr;
static ApiFn s_pfnBotGetEntityAPI = nullptr;
static const DLL_FUNCTIONS *s_pGameTable = nullptr;

static int HostGetEntityAPI( void *pOut, int interfaceVersion )
{
	if ( !pOut || !s_pGameTable || interfaceVersion != INTERFACE_VERSION )
		return FALSE;
	memcpy( pOut, s_pGameTable, sizeof( DLL_FUNCTIONS ) );
	return TRUE;
}

static const rcbot_host_t s_Host =
    {
        RCBOT_HOST_VERSION,
        sizeof( rcbot_host_t ),
        HostGetEntityAPI,
        player,
        Rl_TripBeams,
        Rl_TripAmmo,
        Rl_TripCount,
        RcrDoorEnds,
        RcrButtonReady,
        Cult_Allied,
        Cult_ServantEdict,
};

void Rcbot_Attach( enginefuncs_t *pEngineFuncs, globalvars_t *pGlobals )
{
#ifdef _WIN32
	char szPath[1024] = ".\\rcbot.dll", szMsg[1280];
	HMODULE hSelf = NULL;
	if ( GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&Rcbot_Attach, &hSelf ) )
	{
		char szSelf[1024];
		if ( GetModuleFileNameA( hSelf, szSelf, sizeof( szSelf ) ) )
		{
			char *pSlash = strrchr( szSelf, '\\' );
			if ( pSlash )
			{
				*pSlash = 0;
				snprintf( szPath, sizeof( szPath ), "%s\\rcbot.dll", szSelf );
			}
		}
	}
	void *pLib = (void *)LoadLibraryA( szPath );
	if ( !pLib )
	{
		snprintf( szMsg, sizeof( szMsg ), "RCBot: not loaded, no bots (%s, error %lu)\n", szPath, GetLastError() );
		pEngineFuncs->pfnServerPrint( szMsg );
		return;
	}
#else
	char szPath[1024] = "./rcbot.so", szMsg[1280];
	Dl_info info;
	if ( dladdr( (void *)&Rcbot_Attach, &info ) && info.dli_fname )
	{
		const char *pSlash = strrchr( info.dli_fname, '/' );
		if ( pSlash )
			snprintf( szPath, sizeof( szPath ), "%.*s/rcbot.so", (int)( pSlash - info.dli_fname ), info.dli_fname );
	}

	void *pLib = dlopen( szPath, RTLD_NOW | RTLD_LOCAL );
	if ( !pLib )
	{
		snprintf( szMsg, sizeof( szMsg ), "RCBot: not loaded, no bots (%s)\n", dlerror() );
		pEngineFuncs->pfnServerPrint( szMsg );
		return;
	}

#endif

	SetHostFn pfnSetHost = (SetHostFn)dlsym( pLib, "rcbot_embed_set_host" );
	GiveFn pfnGive       = (GiveFn)dlsym( pLib, "rcbot_embed_give" );
	ApiFn pfnApi         = (ApiFn)dlsym( pLib, "rcbot_embed_GetEntityAPI" );
	if ( !pfnSetHost || !pfnGive || !pfnApi || !pfnSetHost( &s_Host ) )
	{
		snprintf( szMsg, sizeof( szMsg ), "RCBot: %s does not match this game library, no bots\n", szPath );
		pEngineFuncs->pfnServerPrint( szMsg );
#ifdef _WIN32
		FreeLibrary( (HMODULE)pLib );
#else
		dlclose( pLib );
#endif
		return;
	}

	pfnGive( pEngineFuncs, pGlobals );
	s_pfnBotGetEntityAPI = pfnApi;
	s_pfnRoam = (RoamFn)dlsym( pLib, "rcbot_roam_point" );
	snprintf( szMsg, sizeof( szMsg ), "RCBot: loaded %s\n", szPath );
	pEngineFuncs->pfnServerPrint( szMsg );
}

int Rcbot_GetEntityAPI( DLL_FUNCTIONS *pOut, const DLL_FUNCTIONS *pGame, int interfaceVersion )
{
	s_pGameTable = pGame;
	if ( s_pfnBotGetEntityAPI )
		return s_pfnBotGetEntityAPI( pOut, interfaceVersion );
	memcpy( pOut, pGame, sizeof( DLL_FUNCTIONS ) );
	return TRUE;
}

#endif

int Rcbot_RoamPoint( const float *pos, int current, int previous, float *out, int *flags )
{
#ifdef RCBOT_EMBED
	return s_pfnRoam ? s_pfnRoam( pos, current, previous, out, flags ) : -1;
#else
	return -1;
#endif
}
