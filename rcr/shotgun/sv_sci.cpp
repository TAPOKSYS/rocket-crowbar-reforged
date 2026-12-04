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

LINK_ENTITY_TO_CLASS( shotgun_sci, CShotgunSci );

void CShotgunSci::Spawn( void )
{
	pev->classname = MAKE_STRING( "shotgun_sci" );
	pev->movetype  = MOVETYPE_TOSS;
	pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/scientist.mdl" );
	UTIL_SetSize( pev, Vector( -16, -16, -SG_DIVE_BODY - 16 ), Vector( 16, 16, -SG_DIVE_BODY + 16 ) );
	UTIL_SetOrigin( pev, pev->origin );
	SG_RandomHead( pev );
	pev->gravity  = SG_SCI_GRAVITY;
	pev->dmg      = SG_SCI_DAMAGE;
	int iSequence = LookupSequence( "fallingloop" );
	pev->sequence = iSequence < 0 ? 0 : iSequence;
	ResetSequenceInfo();
	m_fSequenceLoops = TRUE;

	sprintf( m_szScream, "scientist/scream0%i.wav", (int)RANDOM_LONG( 1, 9 ) );
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, m_szScream, 1.0, ATTN_NORM );

	SetThink( &CShotgunSci::FlyThink );
	SetTouch( &CShotgunSci::HitTouch );
	pev->nextthink = gpGlobals->time + 0.1;
}

void CShotgunSci::Aim( void )
{
	pev->angles = UTIL_VecToAngles( pev->velocity );
	pev->angles.y -= 180;
	pev->angles.z -= 180;
	pev->angles.x = -pev->angles.x;
}

void CShotgunSci::FlyThink( void )
{
	if ( !IsInWorld() )
	{
		UTIL_Remove( this );
		return;
	}
	StudioFrameAdvance();
	Aim();
	pev->nextthink = gpGlobals->time + 0.1;
}

void CShotgunSci::HitTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );
	STOP_SOUND( ENT( pev ), CHAN_VOICE, m_szScream );
	pev->origin.z -= SG_DIVE_BODY;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	pev->dmg = SG_SCI_DAMAGE;
	ExplodeTouch( pOther );
}
