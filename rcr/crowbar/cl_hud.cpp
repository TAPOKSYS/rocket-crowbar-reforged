#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <stdio.h>

#include "rcr/crowbar/cl_hud.h"
#include "hud/weapon_hud.h"
#include "parsemsg.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

static int Crowbar_ViewSkin( int )
{
	if ( !HUD_HasPowerUp() )
		return 0;
	const float flLevel = 0.5f - 0.5f * cosf( fmodf( gEngfuncs.GetClientTime(), 2.0f ) * (float)M_PI );
	return 1 + (int)( flLevel * 15.0f + 0.5f );
}

void Crowbar_StudioPartLight( const char *pszPart, int  )
{
	if ( strcmp( pszPart, "rl_cbpwr" ) )
		return;
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = 255;
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

static HSPRITE s_hEvo;

void Crowbar_LoadBadge( const char *pszDir )
{
	s_hEvo = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_crowbar_evo.spr", pszDir );
	s_hEvo = SPR_Load( szPath );
}

int Crowbar_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hEvo : 0;
}

static WeaponHud s_hud( "weapon_crowbar", "v_crowbar", NULL, Crowbar_ViewSkin, NULL, Crowbar_LoadBadge, Crowbar_Badge, "hud_crowbar_right_0", "hud_crowbar_right_1", "hud_crowbar_lr" );
