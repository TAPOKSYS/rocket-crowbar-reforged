#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/snark/cl_hud.h"
#include "hud/weapon_hud.h"

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

static int Snark_ViewSkin( int  )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	int n = pHeld && !strcmp( pHeld->szName, "weapon_snark" ) ? gWR.CountAmmo( pHeld->iAmmoType ) : 0;
	n = n < 0 ? 0 : ( n > 15 ? 15 : n );
	return n + ( HUD_HasPowerUp() ? 16 : 0 );
}

void Snark_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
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

static HSPRITE s_hPlain, s_hPowered;

void Snark_LoadBadge( const char *pszDir )
{
	s_hPlain = s_hPowered = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_snark_laser.spr", pszDir );
	s_hPlain = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_snark_boom.spr", pszDir );
	s_hPowered = SPR_Load( szPath );
}

int Snark_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hPowered : s_hPlain;
}

static WeaponHud s_hud( "weapon_snark", "v_squeak", NULL, Snark_ViewSkin, NULL, Snark_LoadBadge, Snark_Badge, "hud_snark_right_0", "hud_snark_right_1", "hud_snark_lr" );
