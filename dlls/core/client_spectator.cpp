/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "gameplay/spectator.h"
#include "core/client.h"
#include "gameplay/gamerules.h"

extern cvar_t allow_spectators;







void SpectatorConnect( edict_t *pEntity )
{
	entvars_t *pev          = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if ( pPlayer )
		pPlayer->SpectatorConnect();
}







void SpectatorDisconnect( edict_t *pEntity )
{
	entvars_t *pev          = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if ( pPlayer )
		pPlayer->SpectatorDisconnect();
}







void SpectatorThink( edict_t *pEntity )
{
	entvars_t *pev          = &pEntity->v;
	CBaseSpectator *pPlayer = (CBaseSpectator *)GET_PRIVATE( pEntity );

	if ( pPlayer )
		pPlayer->SpectatorThink();
}
