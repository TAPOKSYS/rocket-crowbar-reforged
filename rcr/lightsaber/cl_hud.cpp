#include "hud.h"
#include "cl_util.h"
#include <string.h>

#include "rcr/lightsaber/cl_hud.h"
#include "rcr/lightsaber/weapon_lightsaber_anim.h"
#include "rcr/satchel/numbers.h"
#include "r_efx.h"
#include "hud/weapon_hud.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

extern engine_studio_api_t IEngineStudio;
int HUD_HasPowerUp( void );

static bool Lightsaber_IsRed( cl_entity_t *pEntity )
{
	const color24 &c = pEntity->curstate.rendercolor;
	const bool bOrange = c.r == 255 && c.g == 90 && c.b == 0;
	if ( pEntity == gEngfuncs.GetViewModel() )
		return bOrange || ( !g_iUser1 && HUD_HasPowerUp() );
	return bOrange && pEntity->curstate.renderamt == 20;
}

static void Lightsaber_DrawCharge( cl_entity_t *pView )
{
	static float s_flStart, s_flSeen;
	const float flNow = gEngfuncs.GetClientTime();
	if ( flNow == s_flSeen )
		return;
	if ( flNow - s_flSeen > 0.2f || flNow < s_flSeen )
		s_flStart = flNow;
	s_flSeen = flNow;

	int iGlow = 0, iArc = 0;
	if ( !gEngfuncs.CL_LoadModel( "sprites/laserbeam.spr", &iGlow ) || !gEngfuncs.CL_LoadModel( "sprites/lgtning.spr", &iArc ) )
		return;
	float p = ( flNow - s_flStart ) / SABER_CHARGE_TIME;
	if ( p > 1.0f )
		p = 1.0f;
	float vecBase[3], vecEnd[3];
	for ( int i = 0; i < 3; i++ )
	{
		vecBase[i] = pView->attachment[1][i];
		vecEnd[i]  = vecBase[i] + ( pView->attachment[2][i] - vecBase[i] ) * p;
	}
	efx_api_t *pEfx = gEngfuncs.pEfxAPI;
	pEfx->R_BeamPoints( vecBase, vecEnd, iGlow, 0.01f, 0.5f + 0.5f * p, 0.0f, 0.45f + 0.35f * p, 0, 0, 0, 1.0f, 0.75f, 0.25f );
	pEfx->R_BeamPoints( vecBase, vecEnd, iArc, 0.01f, 0.25f + 0.25f * p, 0.1f + 0.45f * p, 0.4f + 0.6f * p, 30, 0, 0, 1.0f, 0.9f, 0.55f );
}

struct model_s *Lightsaber_PlayerModel( int iWeaponModel, const char *pszPlayerModel )
{
	if ( !iWeaponModel || !strcmp( pszPlayerModel, SLAVE_MODEL ) )
		return NULL;
	const model_t *pHeld = IEngineStudio.GetModelByIndex( iWeaponModel );
	if ( !pHeld || strcmp( pHeld->name, "models/p_saber.mdl" ) )
		return NULL;
	return IEngineStudio.Mod_ForName( "models/player/vader/vader.mdl", 0 );
}

void Lightsaber_StudioPartLight( const char *pszPart, cl_entity_t *pEntity )
{
	if ( strcmp( pszPart, "rl_blade" ) )
		return;
	pEntity->curstate.skin = Lightsaber_IsRed( pEntity ) ? 1 : 0;
	if ( pEntity == gEngfuncs.GetViewModel() && pEntity->curstate.sequence == SABER_ANIM_CHARGE && !pEntity->curstate.skin )
		Lightsaber_DrawCharge( pEntity );
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = 255;
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

static WeaponHud s_hud( "weapon_lightsaber", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "hud_lightsaber_lr" );
