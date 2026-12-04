// hornetgun: the effects of the shots on the client.
//========= Copyright ? 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: Energy weapon events (Gauss / Tau cannon, Egon / Gluon gun, Hornet gun).
//
// $NoKeywords: $
//=============================================================================

#include "hud/hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "entity_types.h"
#include "usercmd.h"
#include "pm_defs.h"
#include "pm_materials.h"

#include "eventscripts.h"
#include "ev_hldm.h"

#include "r_efx.h"
#include "event_api.h"
#include "event_args.h"
#include "in_defs.h"
#include "event_registry.h"

#include <stdio.h>
#include <string.h>
#include <memory.h>
#include <math.h>

#include "studio/studio_util.h"
#include "r_studioint.h"

extern void V_PunchAxis( int axis, float punch );
extern engine_studio_api_t IEngineStudio;
extern cvar_t *cl_lw;
extern float g_flApplyVel;


void EV_HornetGunFire( event_args_t *args )
{
	int idx, iFireMode;
	vec3_t origin, angles, vecSrc, forward, right, up;

	idx = args->entindex;
	VectorCopy( args->origin, origin );
	VectorCopy( args->angles, angles );
	iFireMode = args->iparam1;

	if ( EV_IsLocal( idx ) )
	{
		V_PunchAxis( 0, gEngfuncs.pfnRandomLong( 0, 2 ) );
		gEngfuncs.pEventAPI->EV_WeaponAnimation( HGUN_SHOOT, 1 );
	}

	switch ( gEngfuncs.pfnRandomLong( 0, 2 ) )
	{
	case 0:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "agrunt/ag_fire1.wav", 1, ATTN_NORM, 0, 100 );
		break;
	case 1:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "agrunt/ag_fire2.wav", 1, ATTN_NORM, 0, 100 );
		break;
	case 2:
		gEngfuncs.pEventAPI->EV_PlaySound( idx, origin, CHAN_WEAPON, "agrunt/ag_fire3.wav", 1, ATTN_NORM, 0, 100 );
		break;
	}
}

REGISTER_CLIENT_EVENT( "events/firehornet.sc", EV_HornetGunFire );
