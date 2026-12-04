#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "vgui/vgui_TeamFortressViewport.h"
#include <stdio.h>
#include <string.h>

#include "rcr/version/version.h"
#include "rcr/version/cl_version.h"

#define VERSION_SHOW_TIME 5.0f
#define VERSION_FADE_TIME 1.0f

static char s_szServer[32];
static bool s_bWaiting;
static float s_flStart = -1;

static int MsgFunc_RcrVer( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	snprintf( s_szServer, sizeof( s_szServer ), "%s", READ_STRING() );
	s_bWaiting = true;
	s_flStart = -1;
	return 1;
}

static void VersionCommand()
{
	gEngfuncs.Con_Printf( "Rocket Crowbar Reforged: client %s, server %s\n", RCR_VERSION, s_szServer[0] ? s_szServer : "unknown" );
}

void Version_Init()
{
	gEngfuncs.pfnHookUserMsg( "RcrVer", MsgFunc_RcrVer );
	gEngfuncs.pfnAddCommand( "rcr_version", VersionCommand );
}

void Version_NewMap()
{
	s_szServer[0] = 0;
	s_bWaiting = false;
}

void Version_Draw( float flTime, int intermission )
{
	if ( !s_bWaiting || intermission || ( gViewPort && gViewPort->m_pCurrentMenu ) )
		return;
	if ( s_flStart < 0 || flTime < s_flStart )
		s_flStart = flTime;
	const float flLeft = s_flStart + VERSION_SHOW_TIME - flTime;
	if ( flLeft <= 0 )
	{
		s_bWaiting = false;
		return;
	}
	char text[128];
	if ( !strcmp( s_szServer, RCR_VERSION ) )
		snprintf( text, sizeof( text ), "Rocket Crowbar Reforged %s", RCR_VERSION );
	else
		snprintf( text, sizeof( text ), "Rocket Crowbar Reforged: client %s, server %s", RCR_VERSION, s_szServer );
	int width = 0;
	for ( const char *p = text; *p; ++p )
		width += gHUD.m_scrinfo.charWidths[(unsigned char)*p];
	const float flShade = flLeft < VERSION_FADE_TIME ? flLeft / VERSION_FADE_TIME : 1.0f;
	const int grey = (int)( 150 * flShade );
	gHUD.DrawHudString( ( ScreenWidth - width ) / 2, gHUD.m_scrinfo.iCharHeight * 2, ScreenWidth, text, grey, grey, grey );
}
