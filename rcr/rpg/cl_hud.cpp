#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <stdio.h>
#include <string.h>

#include "rcr/rpg/cl_hud.h"
#include "hud/weapon_hud.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

static int RpgRockets( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	if ( !pHeld || strcmp( pHeld->szName, "weapon_rpg" ) )
		return -1;
	return max( pHeld->iClip, 0 ) + gWR.CountAmmo( pHeld->iAmmoType );
}

int HUD_RpgLamps( void )
{
	const int n = RpgRockets();
	return n < 0 ? 0 : ( n > 6 ? 6 : n );
}

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

void Rpg_StudioPartLight( const char *pszPart )
{
	if ( strcmp( pszPart, "rl_rpgpwr" ) || !HUD_HasPowerUp() )
		return;
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = 255;
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

int Rpg_ViewSkin( int iPulse )
{
	return HUD_RpgLamps() + 7 * ( HUD_HasPowerUp() ? iPulse : 0 );
}

static HSPRITE s_hSci, s_hSphere;

static void Rpg_LoadBadge( const char *pszDir )
{
	s_hSci = s_hSphere = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_rpg_sci.spr", pszDir );
	s_hSci = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_rpg_sphere.spr", pszDir );
	s_hSphere = SPR_Load( szPath );
}

static int Rpg_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hSphere : s_hSci;
}

static WeaponHud s_hud( "weapon_rpg", "v_rpg", NULL, Rpg_ViewSkin, NULL, Rpg_LoadBadge, Rpg_Badge, "hud_rpg_right_0", "hud_rpg_right_1", "hud_rpg_lr" );
