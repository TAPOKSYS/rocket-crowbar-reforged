#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <stdio.h>

#include "rcr/glock/cl_hud.h"
#include "hud/weapon_hud.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

static HSPRITE s_hPlain, s_hPowered;

void Pistol_LoadBadge( const char *pszDir )
{
	s_hPlain = s_hPowered = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_pistol_blood.spr", pszDir );
	s_hPlain = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_pistol_acid.spr", pszDir );
	s_hPowered = SPR_Load( szPath );
}

int Pistol_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hPowered : s_hPlain;
}

static int PistolClip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	return ( pHeld && !strcmp( pHeld->szName, "weapon_9mmhandgun" ) ) ? pHeld->iClip : -1;
}

int HUD_PistolLamps( void )
{
	const int n = PistolClip();
	return n <= 0 ? 0 : ( n >= 17 ? 6 : ( n * 6 + 16 ) / 17 );
}

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

int Pistol_ViewSkin( int )
{
	return HUD_PistolLamps() + ( HUD_HasPowerUp() ? 7 : 0 );
}

void Pistol_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_pspwr" ) )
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

static WeaponHud s_hud( "weapon_9mmhandgun", "v_9mmhandgun", NULL, Pistol_ViewSkin, NULL, Pistol_LoadBadge, Pistol_Badge, "hud_glock_right_0", "hud_glock_right_1", "hud_glock_lr" );
