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

LINK_ENTITY_TO_CLASS( shotgun_runner, CShotgunRunner );

void CShotgunRunner::Spawn( void )
{
	pev->classname = MAKE_STRING( "shotgun_runner" );
	pev->movetype  = MOVETYPE_STEP;
	pev->solid     = SOLID_SLIDEBOX;
	SET_MODEL( ENT( pev ), "models/rcr_dive_sci.mdl" );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) );
	UTIL_SetOrigin( pev, pev->origin );
	SG_RandomHead( pev );
	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_AIM;
	pev->health     = SG_RUN_HEALTH;
	pev->deadflag   = DEAD_NO;
	pev->view_ofs   = Vector( 0, 0, 64 );
	int iSequence   = LookupSequence( "fallingloop" );
	pev->sequence   = iSequence < 0 ? 0 : iSequence;
	ResetSequenceInfo();
	m_fSequenceLoops = TRUE;
	m_bDiving        = TRUE;

	m_flDieTime      = gpGlobals->time + SG_RUN_LIFE;
	m_flStuckCheck   = gpGlobals->time + 1.5;
	m_vecStuckOrigin = pev->origin;
	sprintf( m_szScream, "scientist/scream0%i.wav", (int)RANDOM_LONG( 1, 9 ) );
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, m_szScream, 1.0, ATTN_NORM );

	SetThink( &CShotgunRunner::RunThink );
	SetTouch( &CShotgunRunner::HitTouch );
	pev->nextthink = gpGlobals->time + SG_RUN_STEP;
}

void CShotgunRunner::Killed( entvars_t *pevAttacker, int iGib )
{
	pev->takedamage = DAMAGE_NO;
	SetTouch( NULL );
	SetThink( &CShotgunRunner::ShotThink );
	pev->nextthink = gpGlobals->time;
}

BOOL CShotgunRunner::IsTarget( CBaseEntity *pEntity )
{
	if ( !pEntity || pEntity == this || pEntity->edict() == pev->owner )
		return FALSE;
	if ( !( pEntity->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) || FClassnameIs( pEntity->pev, "shotgun_runner" ) )
		return FALSE;
	if ( pEntity->pev->takedamage == DAMAGE_NO || ( pEntity->pev->effects & EF_NODRAW ) || !pEntity->IsAlive() )
		return FALSE;
	CBaseEntity *pShooter = m_hShooter;
	return !( pShooter && pEntity->IsPlayer() && g_pGameRules->PlayerRelationship( pShooter, pEntity ) == GR_TEAMMATE );
}

CBaseEntity *CShotgunRunner::FindTarget( void )
{
	CBaseEntity *pBest   = NULL;
	CBaseEntity *pEntity = NULL;
	float flBest         = 8192;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 4096 ) ) != NULL )
	{
		if ( !IsTarget( pEntity ) )
			continue;
		float flDist = ( pEntity->pev->origin - pev->origin ).Length();
		if ( !pEntity->IsPlayer() )
			flDist += 4096;
		if ( flDist < flBest && FVisible( pEntity ) )
		{
			flBest = flDist;
			pBest  = pEntity;
		}
	}
	return pBest;
}

void CShotgunRunner::Jump( Vector vecForward, float flSpeed, float flUp )
{
	m_vecPush   = vecForward * flSpeed;
	m_flPushEnd = gpGlobals->time + 0.8;
	pev->flags &= ~FL_ONGROUND;
	pev->velocity = m_vecPush + Vector( 0, 0, flUp );
}

BOOL CShotgunRunner::TryStep( float flYaw, float flDist )
{
	if ( !WALK_MOVE( ENT( pev ), flYaw, flDist, WALKMOVE_NORMAL ) )
	{
		UTIL_MakeVectors( Vector( 0, flYaw, 0 ) );
		if ( !SgFlight_Through( pev, gpGlobals->v_forward * flDist ) )
			return FALSE;
	}
	pev->angles = Vector( 0, flYaw, 0 );
	return TRUE;
}

void CShotgunRunner::Stand( void )
{
	m_bDiving     = FALSE;
	SgFlight_Stand( pev, "models/scientist.mdl" );
	int iSequence = LookupSequence( "run" );
	pev->sequence = iSequence < 0 ? 0 : iSequence;
	pev->frame    = 0;
	ResetSequenceInfo();
	m_fSequenceLoops = TRUE;
	pev->angles      = Vector( 0, UTIL_VecToYaw( m_vecPush ), 0 );
}

void CShotgunRunner::RunThink( void )
{
	if ( !IsInWorld() )
	{
		UTIL_Remove( this );
		return;
	}
	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + SG_RUN_STEP;

	if ( m_bDiving )
	{
		if ( pev->flags & FL_ONGROUND )
			Stand();
		else
			SgFlight_Aim( pev );
	}

	if ( gpGlobals->time >= m_flDieTime )
	{
		Burst();
		return;
	}

	if ( gpGlobals->time >= m_flNextLook )
	{
		m_flNextLook      = gpGlobals->time + 0.3;
		CBaseEntity *pNew = FindTarget();
		if ( pNew )
			m_hTarget = pNew;
	}

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget && !IsTarget( pTarget ) )
	{
		m_hTarget = NULL;
		pTarget   = NULL;
	}

	if ( pTarget && ( pTarget->Center() - Center() ).Length() < SG_RUN_REACH && FVisible( pTarget ) )
	{
		Burst();
		return;
	}

	if ( gpGlobals->time >= m_flStuckCheck )
	{
		if ( ( pev->origin - m_vecStuckOrigin ).Length2D() < 32 )
		{
			Burst();
			return;
		}
		m_flStuckCheck   = gpGlobals->time + 1.5;
		m_vecStuckOrigin = pev->origin;
	}

	if ( !( pev->flags & FL_ONGROUND ) )
	{
		if ( gpGlobals->time < m_flPushEnd )
		{
			pev->velocity.x = m_vecPush.x;
			pev->velocity.y = m_vecPush.y;
		}
		return;
	}

	float flYaw = pTarget ? UTIL_VecToYaw( pTarget->pev->origin - pev->origin ) : pev->angles.y;
	float flDist = SG_RUN_SPEED * SG_RUN_STEP;
	if ( TryStep( flYaw, flDist ) )
		return;

	UTIL_MakeVectors( Vector( 0, flYaw, 0 ) );
	Vector vecForward = gpGlobals->v_forward;
	Vector vecCenter  = pev->origin + Vector( 0, 0, 37 );
	TraceResult tr;
	UTIL_TraceHull( vecCenter, vecCenter + vecForward * 32, dont_ignore_monsters, human_hull, ENT( pev ), &tr );
	if ( tr.flFraction < 1.0 )
	{
		static const float s_flAround[] = { 35, -35, 75, -75 };
		for ( int i = 0; i < 4; i++ )
		{
			if ( TryStep( flYaw + s_flAround[i], flDist ) )
				return;
		}
	}
	if ( gpGlobals->time >= m_flNextHop )
	{
		m_flNextHop = gpGlobals->time + 0.6;
		pev->origin.z += 1;
		UTIL_SetOrigin( pev, pev->origin );
		Jump( vecForward, SG_RUN_HOP, SG_RUN_HOP_UP );
		pev->angles = Vector( 0, flYaw, 0 );
	}
}

void CShotgunRunner::HitTouch( CBaseEntity *pOther )
{
	if ( IsTarget( pOther ) )
		Burst();
}

void CShotgunRunner::Burst( void )
{
	if ( pev->solid == SOLID_NOT )
		return;
	SetTouch( NULL );
	SetThink( NULL );
	STOP_SOUND( ENT( pev ), CHAN_VOICE, m_szScream );
	pev->takedamage = DAMAGE_NO;
	pev->deadflag   = DEAD_DEAD;
	pev->flags &= ~FL_MONSTER;
	pev->movetype = MOVETYPE_NONE;

	pev->origin.z += 24;
	pev->dmg = SG_RUN_DAMAGE;
	CBaseEntity *pShooter = m_hShooter;
	pev->owner            = pShooter ? pShooter->edict() : NULL;
	TraceResult tr        = {};
	tr.flFraction         = 1.0;
	tr.vecEndPos          = pev->origin;
	tr.vecPlaneNormal     = Vector( 0, 0, 1 );
	Explode( &tr, DMG_BLAST );
}
