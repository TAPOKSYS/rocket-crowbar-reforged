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
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "ai/nodes.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "weapons/projectile_grenade.h"
#include "rcr/shotgun/sv_flight.h"
#include "rcr/shotgun/numbers.h"
#include "rcr/shotgun/sv_things.h"

LINK_ENTITY_TO_CLASS( shotgun_hev, CShotgunHEV );

void CShotgunHEV::Spawn( void )
{
	pev->classname = MAKE_STRING( "shotgun_hev" );
	pev->movetype  = MOVETYPE_FLY;
	pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/shotgunsuit.mdl" );
	UTIL_SetSize( pev, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ) );
	UTIL_SetOrigin( pev, pev->origin );
	pev->dmg      = SG_HEV_DAMAGE;
	pev->sequence = 0;
	ResetSequenceInfo();
	pev->avelocity.z = RANDOM_LONG( 0, 1 ) ? 800 : -800;

	m_flLastThink = gpGlobals->time;
	m_flEngineEnd = gpGlobals->time + SG_HEV_ENGINE;
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav", 0.8, ATTN_NORM );

	SetThink( &CShotgunHEV::EngineThink );
	SetTouch( &CShotgunHEV::HitTouch );
	pev->nextthink = gpGlobals->time + 0.01;
}

void CShotgunHEV::EngineThink( void )
{
	if ( !IsInWorld() )
	{
		STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
		UTIL_Remove( this );
		return;
	}
	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + 0.1;

	if ( m_flEngineEnd )
	{
		pev->velocity = pev->velocity + pev->movedir * ( SG_HEV_ACCEL * ( gpGlobals->time - m_flLastThink ) );
		m_flLastThink = gpGlobals->time;
		if ( gpGlobals->time >= m_flEngineEnd )
		{
			m_flEngineEnd = 0;
			pev->movetype = MOVETYPE_TOSS;
			pev->gravity  = SG_HEV_GRAVITY;
			pev->dmg      = SG_HEV_OFF_DAMAGE;
			STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
		}
	}

	const float flRoll = pev->angles.z;
	pev->angles        = UTIL_VecToAngles( pev->velocity );
	pev->angles.z      = flRoll;
}

void CShotgunHEV::HitTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );
	STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	pev->dmg = m_flEngineEnd ? SG_HEV_DAMAGE : SG_HEV_OFF_DAMAGE;
	ExplodeTouch( pOther );
}
