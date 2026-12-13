#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

#include "rcr/blaster/cl_hud.h"
#include "hud/weapon_hud.h"

static int BlasterClip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	if ( !pHeld || strcmp( pHeld->szName, "weapon_blaster" ) )
		return -1;
	const int iHave = gWR.CountAmmo( pHeld->iAmmoType );
	return iHave <= 0 ? 0 : ( iHave * 6 + 99 ) / 100;
}

int HUD_HasPowerUp( void );
int Blaster_ChargeSteps( void );

extern engine_studio_api_t IEngineStudio;

static int Blaster_ViewSkin( int  )
{
	const int iCharge = Blaster_ChargeSteps();
	const int n       = iCharge > 0 ? iCharge : BlasterClip();
	return ( n < 0 ? 0 : ( n > 6 ? 6 : n ) ) + ( HUD_HasPowerUp() ? 7 : 0 );
}

void Blaster_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_blpwr" ) )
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

static WeaponHud s_hud( "weapon_blaster", "v_blaster", NULL, Blaster_ViewSkin, NULL, NULL, NULL, NULL, NULL, "hud_blaster_lr" );
