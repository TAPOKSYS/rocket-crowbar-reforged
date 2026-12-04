#include "hud.h"
#include "cl_util.h"
#include <stdio.h>
#include "hud/hud_ammo.h"
#include <string.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/satchel/cl_hud.h"
#include "hud/weapon_hud.h"

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

static int Satchel_ViewSkin( int  )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	int n = pHeld && !strcmp( pHeld->szName, "weapon_satchel" ) ? gWR.CountAmmo( pHeld->iAmmoType ) : 0;
	n = n < 0 ? 0 : ( n > 10 ? 10 : n );
	return n + ( HUD_HasPowerUp() ? 11 : 0 );
}

void Satchel_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_scpwr" ) )
		return;
	float flLevel = 1.0f;
	const bool bPack = pEntity->model && strstr( pEntity->model->name, "w_weaponbox" );
	if ( bPack && pEntity->curstate.skin != 1 )
		return;
	if ( bPack || ( pEntity == gEngfuncs.GetViewModel() && HUD_HasPowerUp() ) )
		flLevel = 0.35f + 0.65f * ( 0.5f + 0.5f * cosf( fmodf( gEngfuncs.GetClientTime(), 2.0f ) * (float)M_PI ) );
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = (int)( 255.0f * flLevel );
	light.shadelight   = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec                                  = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}


static HSPRITE s_hMedkit, s_hLure;

static void Satchel_LoadBadge( const char *pszDir )
{
	s_hMedkit = s_hLure = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_satchel_medkit.spr", pszDir );
	s_hMedkit = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_satchel_lure.spr", pszDir );
	s_hLure = SPR_Load( szPath );
}

static int Satchel_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hLure : s_hMedkit;
}

static WeaponHud s_hud( "weapon_satchel", "v_rcr_box", "v_rcr_crab", Satchel_ViewSkin, NULL, Satchel_LoadBadge, Satchel_Badge, "hud_satchel_right_0", "hud_satchel_right_1", "hud_satchel_lr" );
