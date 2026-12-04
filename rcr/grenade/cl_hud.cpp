#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/grenade/cl_hud.h"
#include "hud/weapon_hud.h"
#include <stdio.h>

static int Grenades( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	if ( !pHeld || strcmp( pHeld->szName, "weapon_handgrenade" ) )
		return -1;
	return gWR.CountAmmo( pHeld->iAmmoType );
}

int HUD_GrenadeLamps( void )
{
	const int n = Grenades();
	return n < 0 ? 0 : ( n > 6 ? 6 : n );
}

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

int Grenade_ViewSkin( int  )
{
	return HUD_GrenadeLamps() + ( HUD_HasPowerUp() ? 7 : 0 );
}

void Grenade_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_grpwr" ) )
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

static HSPRITE s_hFlash, s_hSticky;

static void Grenade_LoadBadge( const char *pszDir )
{
	s_hFlash = s_hSticky = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_grenade_flash.spr", pszDir );
	s_hFlash = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_grenade_sticky.spr", pszDir );
	s_hSticky = SPR_Load( szPath );
}

static int Grenade_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hSticky : s_hFlash;
}

static WeaponHud s_hud( "weapon_handgrenade", "v_grenade", NULL, Grenade_ViewSkin, NULL, Grenade_LoadBadge, Grenade_Badge, "hud_grenade_right_0", "hud_grenade_right_1", "hud_grenade_lr" );
