#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include <stdlib.h>
#include <string.h>

#include "rcr/glock/cl_drips.h"

#define SPLATS      6
#define SPLAT_FRAMES 10
#define SPLAT_FPS   14.0f
#define DRIP_HOLD   0.7f

struct Splat
{
	bool bLive;
	float x, y, flBorn, flNext;
};

static Splat s_splats[SPLATS];
static int s_iMode;
static int s_iColor = 1;
static float s_flLastTold = -100;
static float s_flLast;
static HSPRITE s_hSpray;

static int MsgFunc_GlkDrip( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	s_iMode      = READ_BYTE();
	if ( !s_iMode )
		memset( s_splats, 0, sizeof( s_splats ) );
	s_flLastTold = gEngfuncs.GetClientTime();
	return 1;
}

void Glock_DripsInit( void )
{
	gEngfuncs.pfnHookUserMsg( "GlkDrip", MsgFunc_GlkDrip );
}

static float Rand( float lo, float hi )
{
	return lo + ( hi - lo ) * ( rand() & 0x7fff ) / 32767.0f;
}

void Glock_DripsDraw( float flTime )
{
	const float flDt = flTime - s_flLast;
	s_flLast         = flTime;
	if ( flDt <= 0 || flDt > 0.5f )
		return;

	const bool bOn = s_iMode && gEngfuncs.GetClientTime() - s_flLastTold < DRIP_HOLD;
	if ( !bOn )
		s_iMode = 0;
	else
		s_iColor = s_iMode;

	bool bAny = false;
	for ( int i = 0; i < SPLATS; i++ )
		bAny = bAny || s_splats[i].bLive;
	if ( !bOn && !bAny )
		return;

	if ( !s_hSpray )
		s_hSpray = SPR_Load( "sprites/bloodspray.spr" );
	if ( !s_hSpray )
		return;

	const int r = s_iColor == 2 ? 110 : 255, g = s_iColor == 2 ? 255 : 30, b = s_iColor == 2 ? 30 : 30;

	for ( int i = 0; i < SPLATS; i++ )
	{
		Splat &s = s_splats[i];
		if ( !s.bLive )
		{
			if ( !bOn || flTime < s.flNext )
				continue;
			s.bLive  = true;
			s.x      = Rand( 0.05f, 0.95f ) * ScreenWidth;
			s.y      = Rand( 0.05f, 0.7f ) * ScreenHeight;
			s.flBorn = flTime;
		}

		const float flAge = flTime - s.flBorn;

		const int iFrame = (int)( flAge * SPLAT_FPS );
		if ( iFrame < SPLAT_FRAMES )
		{
			wrect_t rc = { 0, 64, 0, 64 };
			gEngfuncs.pfnSPR_Set( s_hSpray, r, g, b );
			gEngfuncs.pfnSPR_DrawHoles( iFrame, (int)s.x - 32, (int)s.y - 32, &rc );
		}

		if ( iFrame >= SPLAT_FRAMES )
		{
			s.bLive  = false;
			s.flNext = flTime + Rand( 0.2f, 1.0f );
		}
	}
}
