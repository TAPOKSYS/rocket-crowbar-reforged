#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/sniper/cl_hud.h"
#include "hud/weapon_hud.h"

static int SniperClip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	return ( pHeld && !strcmp( pHeld->szName, "weapon_sniper" ) ) ? pHeld->iClip : -1;
}

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

static int Sniper_ViewSkin( int  )
{
	const int n = SniperClip();
	return ( n < 0 ? 0 : ( n > 5 ? 5 : n ) ) + ( HUD_HasPowerUp() ? 7 : 0 );
}

void Sniper_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_snpwr" ) )
		return;
	float flLevel = 1.0f;
	if ( pEntity == gEngfuncs.GetViewModel() && HUD_HasPowerUp() )
		flLevel = 0.35f + 0.65f * ( 0.5f + 0.5f * cosf( fmodf( gEngfuncs.GetClientTime(), 2.0f ) * (float)M_PI ) );
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = (int)( 255.0f * flLevel );
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

static void Sniper_Scope( void )
{
	if ( gHUD.m_iFOV >= 90 || gHUD.m_iFOV <= 0 )
		return;
	const int W = ScreenWidth, H = ScreenHeight;
	const int cx = W / 2, cy = H / 2;
	const int R = (int)( H * 0.47f );
	const int t = max( 1, H / 540 );
	const bool bPower = HUD_HasPowerUp() != 0;
	const int r = bPower ? 255 : 255, g = bPower ? 70 : 176, b = bPower ? 30 : 0;

	for ( int y = 0; y < H; y += t )
	{
		const int dy = y + t / 2 - cy;
		if ( abs( dy ) >= R )
		{
			FillRGBA( 0, y, W, t, 0, 0, 0, 255 );
			continue;
		}
		const int half = (int)sqrtf( (float)( R * R - dy * dy ) );
		FillRGBA( 0, y, cx - half, t, 0, 0, 0, 255 );
		FillRGBA( cx + half, y, W - cx - half, t, 0, 0, 0, 255 );
	}
	for ( int y = -R; y < R; y += t )
	{
		const int half  = (int)sqrtf( (float)( R * R - y * y ) );
		const int inner = (int)sqrtf( (float)max( 0, ( R - 2 * t ) * ( R - 2 * t ) - y * y ) );
		const int dy    = abs( y );
		if ( dy >= R - 2 * t )
		{
			FillRGBA( cx - half, cy + y, 2 * half, t, r / 3, g / 3, b / 3, 255 );
			continue;
		}
		FillRGBA( cx - half, cy + y, half - inner, t, r / 3, g / 3, b / 3, 255 );
		FillRGBA( cx + inner, cy + y, half - inner, t, r / 3, g / 3, b / 3, 255 );
	}
	const int gap = max( 3 * t, R / 25 );
	const int end = R - 3 * t;
	FillRGBA( cx - end, cy - t / 2, end - gap, t, r, g, b, 230 );
	FillRGBA( cx + gap, cy - t / 2, end - gap, t, r, g, b, 230 );
	FillRGBA( cx - t / 2, cy - end, t, end - gap, r, g, b, 230 );
	FillRGBA( cx - t / 2, cy + gap, t, end - gap, r, g, b, 230 );
	for ( int k = 1; k <= 9; ++k )
	{
		const int d   = gap + k * ( end - gap ) / 10;
		const int len = ( k == 5 ? 5 : 3 ) * t;
		FillRGBA( cx + d, cy - len, t, 2 * len + t, r, g, b, 230 );
		FillRGBA( cx - d, cy - len, t, 2 * len + t, r, g, b, 230 );
		FillRGBA( cx - len, cy + d, 2 * len + t, t, r, g, b, 230 );
		FillRGBA( cx - len, cy - d, 2 * len + t, t, r, g, b, 230 );
	}
	FillRGBA( cx - t, cy - t, 2 * t + 1, 2 * t + 1, r, g, b, 255 );
}

static WeaponHud s_hud( "weapon_sniper", "v_sniper", NULL, Sniper_ViewSkin, NULL, NULL, NULL, NULL, NULL, NULL );

static struct SniperScopeInit
{
	SniperScopeInit() { s_hud.pfnOverlay = Sniper_Scope; }
} s_scopeInit;
