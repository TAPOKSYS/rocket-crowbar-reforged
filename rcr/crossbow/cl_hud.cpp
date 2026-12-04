#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/crossbow/cl_hud.h"
#include "hud/weapon_hud.h"
#include <stdio.h>

static int CrossbowClip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	return ( pHeld && !strcmp( pHeld->szName, "weapon_crossbow" ) ) ? pHeld->iClip : -1;
}

int HUD_CrossbowLamps( void )
{
	const int n = CrossbowClip();
	return n < 0 ? 0 : ( n > 5 ? 5 : n );
}

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

int Crossbow_ViewSkin( int  )
{
	return HUD_CrossbowLamps() + ( HUD_HasPowerUp() ? 6 : 0 );
}

void Crossbow_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_xbpwr" ) )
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

static HSPRITE s_hBolt, s_hShards;

static void Crossbow_LoadBadge( const char *pszDir )
{
	s_hBolt = s_hShards = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_crossbow_bolt.spr", pszDir );
	s_hBolt = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_crossbow_shards.spr", pszDir );
	s_hShards = SPR_Load( szPath );
}

static int Crossbow_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hShards : s_hBolt;
}

static WeaponHud s_hud( "weapon_crossbow", "v_crossbow", NULL, Crossbow_ViewSkin, NULL, Crossbow_LoadBadge, Crossbow_Badge, "hud_crossbow_right_0", "hud_crossbow_right_1", "hud_crossbow_lr" );
