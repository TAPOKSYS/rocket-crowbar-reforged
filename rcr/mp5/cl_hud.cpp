#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/mp5/cl_hud.h"
#include "hud/weapon_hud.h"

static HSPRITE s_hPlain, s_hPowered;

void Mp5_LoadBadge( const char *pszDir )
{
	s_hPlain = s_hPowered = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_mp5_blaster.spr", pszDir );
	s_hPlain = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_mp5_bouncy.spr", pszDir );
	s_hPowered = SPR_Load( szPath );
}

int Mp5_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hPowered : s_hPlain;
}

static int Mp5Clip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	return ( pHeld && !strcmp( pHeld->szName, "weapon_9mmAR" ) ) ? pHeld->iClip : -1;
}

int HUD_Mp5Lamps( void )
{
	const int n = Mp5Clip();
	return n <= 0 ? 0 : ( n >= 50 ? 6 : ( n * 6 + 49 ) / 50 );
}

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

int Mp5_ViewSkin( int  )
{
	return HUD_Mp5Lamps() + ( HUD_HasPowerUp() ? 7 : 0 );
}

void Mp5_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_akpwr" ) )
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

static WeaponHud s_hud( "weapon_9mmAR", "v_9mmAR", "v_9mmar", Mp5_ViewSkin, NULL, Mp5_LoadBadge, Mp5_Badge, "hud_mp5_right_0", "hud_mp5_right_1", "hud_mp5_lr" );
