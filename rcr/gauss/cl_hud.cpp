#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"
#include <stdio.h>
#include <string.h>

#include "hud/weapon_hud.h"
#include "cl_hud.h"

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

static int Gauss_ViewSkin( int iPulse )
{
	return HUD_HasPowerUp() ? iPulse : 0;
}

void Gauss_StudioPartLight( const char *pszPart, int iSkin )
{
	if ( strcmp( pszPart, "rl_pwr" ) )
		return;
	static float s_flNextLog = 0.0f;
	const float flNow = gEngfuncs.GetClientTime();
	if ( flNow >= s_flNextLog || s_flNextLog > flNow + 2.0f )
	{
		s_flNextLog = flNow + 2.0f;
		gEngfuncs.Con_Printf( "[pwr] skin %d powerup %d light %d\n", iSkin, HUD_HasPowerUp(), iSkin > 0 );
	}
	if ( iSkin <= 0 )
		return;
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = 255;
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

static HSPRITE s_hBolt, s_hChain;

static void Gauss_LoadBadge( const char *pszDir )
{
	s_hBolt = s_hChain = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_gauss_bolt.spr", pszDir );
	s_hBolt = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_gauss_chain.spr", pszDir );
	s_hChain = SPR_Load( szPath );
}

static int Gauss_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hChain : s_hBolt;
}

static WeaponHud s_hud( "weapon_gauss", "v_gauss", NULL, Gauss_ViewSkin, NULL, Gauss_LoadBadge, Gauss_Badge, "hud_gauss_right_0", "hud_gauss_right_1", "hud_gauss_lr" );
