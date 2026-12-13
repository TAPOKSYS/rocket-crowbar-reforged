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

static void Lightsaber_DrawCharge( cl_entity_t * )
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
	cl_entity_t *pPlayer = gEngfuncs.GetLocalPlayer();
	if ( !pPlayer )
		return;
	float p = ( flNow - s_flStart ) / SABER_CHARGE_TIME;
	if ( p > 1.0f )
		p = 1.0f;
	const int iHilt = pPlayer->index | 0x2000, iTip = pPlayer->index | 0x3000;
	efx_api_t *pEfx = gEngfuncs.pEfxAPI;
	pEfx->R_BeamEnts( iHilt, iTip, iGlow, 0.01f, 0.08f + 0.08f * p, 0.0f, 0.2f + 0.4f * p, 0, 0, 0, 1.0f, 0.75f, 0.25f );
	pEfx->R_BeamEnts( iHilt, iTip, iArc, 0.03f, 0.086f, 0.13f + 0.3f * p, 0.3f + 0.7f * p, 25, 0, 0, 1.0f, 0.9f, 0.55f );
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
