// tripmine: the effects of the shots on the client.
//========= Copyright ? 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: Explosive, projectile, and melee weapon events (Crowbar, Crossbow, RPG, Tripmine, Snark).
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


void EV_TripmineFire( event_args_t *args )
{
	int idx;
	vec3_t vecSrc, angles, view_ofs, forward;
	pmtrace_t tr;

	idx = args->entindex;
	VectorCopy( args->origin, vecSrc );
	VectorCopy( args->angles, angles );

	AngleVectors( angles, forward, NULL, NULL );

	if ( !EV_IsLocal( idx ) )
		return;

	gEngfuncs.pEventAPI->EV_LocalPlayerViewheight( view_ofs );

	vecSrc = vecSrc + view_ofs;

	gEngfuncs.pEventAPI->EV_PushPMStates();

	gEngfuncs.pEventAPI->EV_SetSolidPlayers( idx - 1 );
	gEngfuncs.pEventAPI->EV_SetTraceHull( 2 );
	gEngfuncs.pEventAPI->EV_PlayerTrace( vecSrc, vecSrc + forward * 128, PM_NORMAL, -1, &tr );

	if ( tr.fraction < 1.0 )
		gEngfuncs.pEventAPI->EV_WeaponAnimation( TRIPMINE_DRAW, 0 );

	gEngfuncs.pEventAPI->EV_PopPMStates();
}

REGISTER_CLIENT_EVENT( "events/tripfire.sc", EV_TripmineFire );
