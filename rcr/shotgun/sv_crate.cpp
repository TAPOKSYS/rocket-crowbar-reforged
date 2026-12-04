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

LINK_ENTITY_TO_CLASS( shotgun_crate, CShotgunCrate );

void CShotgunCrate::Spawn( void )
{
	pev->classname = MAKE_STRING( "shotgun_crate" );
	pev->movetype  = MOVETYPE_TOSS;
	pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/crate.mdl" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );
	pev->angles    = Vector( RANDOM_FLOAT( -90, 90 ), RANDOM_FLOAT( 0, 360 ), RANDOM_FLOAT( -90, 90 ) );
	pev->avelocity = Vector( RANDOM_FLOAT( -500, 500 ), 500, RANDOM_FLOAT( -500, 500 ) );

	SetTouch( &CShotgunCrate::HitTouch );
	SetThink( &CShotgunCrate::DieThink );
	pev->nextthink = gpGlobals->time + SG_CRATE_LIFE;
}

void CShotgunCrate::Burst( void )
{
	SetTouch( NULL );
	SetThink( NULL );
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	Vector vecCenter = pev->origin - pev->velocity.Normalize() * 8;

	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecCenter );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z );
	WRITE_SHORT( g_sModelIndexFireball );
	WRITE_BYTE( 120 );
	WRITE_BYTE( 15 );
	WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecCenter );
	WRITE_BYTE( TE_BREAKMODEL );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z );
	WRITE_COORD( 32 );
	WRITE_COORD( 32 );
	WRITE_COORD( 32 );
	WRITE_COORD( 0 );
	WRITE_COORD( 0 );
	WRITE_COORD( 100 );
	WRITE_BYTE( 30 );
	WRITE_SHORT( g_iSgWoodGibs );
	WRITE_BYTE( 20 );
	WRITE_BYTE( 25 );
	WRITE_BYTE( 0x08 );
	MESSAGE_END();
	UTIL_EmitAmbientSound( ENT( 0 ), vecCenter, "debris/bustcrate1.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );

	entvars_t *pevAttacker = (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev;
	CBaseEntity *pEntity   = NULL;
	pev->owner             = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, SG_CRATE_RADIUS ) ) != NULL )
	{
		if ( pEntity->pev->takedamage == DAMAGE_NO || ( pEntity->pev->effects & EF_NODRAW ) )
			continue;
		Vector vecNear = vecCenter;
		for ( int i = 0; i < 3; i++ )
			vecNear[i] = vecNear[i] < pEntity->pev->absmin[i] ? pEntity->pev->absmin[i]
			             : vecNear[i] > pEntity->pev->absmax[i] ? pEntity->pev->absmax[i]
			                                                     : vecNear[i];
		TraceResult tr;
		UTIL_TraceLine( vecCenter, pEntity->Center(), ignore_monsters, NULL, &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEntity->edict() )
			continue;
		float flPart = ( vecNear - vecCenter ).Length() / SG_CRATE_RADIUS;
		if ( flPart < 1.0f )
			pEntity->TakeDamage( pev, pevAttacker, SG_CRATE_DAMAGE * ( 1.0f - pow( flPart, SG_CRATE_FALLOFF ) ) * ( 1.0f - m_flWeaken ), DMG_BLAST );
	}
	UTIL_Remove( this );
}
