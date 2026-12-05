/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   This source code contains proprietary and confidential information of
 *   Valve LLC and its suppliers.  Access to this code is restricted to
 *   persons who have executed a written SDK license with Valve.  Any access,
 *   use or distribution of this code by or to any unlicensed person is illegal.
 *
 ****/

#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "ai/schedule.h"
#include "ai/soundent.h"
#include "core/decals.h"

#include "monsters/roach.h"

LINK_ENTITY_TO_CLASS( monster_cockroach, CRoach );

int CRoach ::ISoundMask( void )
{
	return bits_SOUND_CARCASS | bits_SOUND_MEAT;
}

int CRoach ::Classify( void )
{
	return CLASS_INSECT;
}

void CRoach ::Touch( CBaseEntity *pOther )
{
	Vector vecSpot;
	TraceResult tr;

	if ( pOther->pev->velocity == g_vecZero || !pOther->IsPlayer() )
	{
		return;
	}

	vecSpot = pev->origin + Vector( 0, 0, 8 );
	UTIL_TraceLine( vecSpot, vecSpot + Vector( 0, 0, -24 ), ignore_monsters, ENT( pev ), &tr );

	UTIL_DecalTrace( &tr, DECAL_YBLOOD1 + RANDOM_LONG( 0, 5 ) );

	TakeDamage( pOther->pev, pOther->pev, pev->health, DMG_CRUSH );
}

void CRoach ::SetYawSpeed( void )
{
	int ys;

	ys = 120;

	pev->yaw_speed = ys;
}

void CRoach ::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/roach.mdl" );
	UTIL_SetSize( pev, Vector( -1, -1, 0 ), Vector( 1, 1, 2 ) );

	pev->solid      = SOLID_SLIDEBOX;
	pev->movetype   = MOVETYPE_STEP;
	m_bloodColor    = BLOOD_COLOR_YELLOW;
	pev->effects    = 0;
	pev->health     = 1;
	m_flFieldOfView = 0.5;
	m_MonsterState  = MONSTERSTATE_NONE;

	MonsterInit();
	SetActivity( ACT_IDLE );

	pev->view_ofs      = Vector( 0, 0, 1 );
	pev->takedamage    = DAMAGE_YES;
	m_fLightHacked     = FALSE;
	m_flLastLightLevel = -1;
	m_iMode            = ROACH_IDLE;
	m_flNextSmellTime  = gpGlobals->time;
}

void CRoach ::Precache()
{
	PRECACHE_MODEL( "models/roach.mdl" );

	PRECACHE_SOUND( "roach/rch_die.wav" );
	PRECACHE_SOUND( "roach/rch_walk.wav" );
	PRECACHE_SOUND( "roach/rch_smash.wav" );
}

void CRoach ::Killed( entvars_t *pevAttacker, int iGib )
{
	pev->solid = SOLID_NOT;

	if ( RANDOM_LONG( 0, 4 ) == 1 )
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "roach/rch_die.wav", 0.8, ATTN_NORM, 0, 80 + RANDOM_LONG( 0, 39 ) );
	}
	else
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_BODY, "roach/rch_smash.wav", 0.7, ATTN_NORM, 0, 80 + RANDOM_LONG( 0, 39 ) );
	}

	CSoundEnt::InsertSound( bits_SOUND_WORLD, pev->origin, 128, 1 );

	CBaseEntity *pOwner = CBaseEntity::Instance( pev->owner );
	if ( pOwner )
	{
		pOwner->DeathNotice( pev );
	}
	UTIL_Remove( this );
}

void CRoach ::MonsterThink( void )
{
	if ( FNullEnt( FIND_CLIENT_IN_PVS( edict() ) ) )
		pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 1, 1.5 );
	else
		pev->nextthink = gpGlobals->time + 0.1;

	float flInterval = StudioFrameAdvance();

	if ( !m_fLightHacked )
	{
		pev->nextthink = gpGlobals->time + 1;
		m_fLightHacked = TRUE;
		return;
	}
	else if ( m_flLastLightLevel < 0 )
	{
		m_flLastLightLevel = GETENTITYILLUM( ENT( pev ) );
	}

	switch ( m_iMode )
	{
	case ROACH_IDLE:
	case ROACH_EAT:
	{
		if ( RANDOM_LONG( 0, 3 ) == 1 )
		{
			Look( 150 );
			if ( HasConditions( bits_COND_SEE_FEAR ) )
			{
				Eat( 30 + ( RANDOM_LONG( 0, 14 ) ) );
				PickNewDest( ROACH_SCARED_BY_ENT );
				SetActivity( ACT_WALK );
			}
			else if ( RANDOM_LONG( 0, 149 ) == 1 )
			{
				PickNewDest( ROACH_BORED );
				SetActivity( ACT_WALK );

				if ( m_iMode == ROACH_EAT )
				{
					Eat( 30 + ( RANDOM_LONG( 0, 14 ) ) );
				}
			}
		}

		if ( m_iMode == ROACH_IDLE )
		{
			if ( FShouldEat() )
			{
				Listen();
			}

			if ( GETENTITYILLUM( ENT( pev ) ) > m_flLastLightLevel )
			{
				PickNewDest( ROACH_SCARED_BY_LIGHT );
				SetActivity( ACT_WALK );
			}
			else if ( HasConditions( bits_COND_SMELL_FOOD ) )
			{
				CSound *pSound;

				pSound = CSoundEnt::SoundPointerForIndex( m_iAudibleList );

				if ( pSound && abs( pSound->m_vecOrigin.z - pev->origin.z ) <= 3 )
				{
					PickNewDest( ROACH_SMELL_FOOD );
					SetActivity( ACT_WALK );
				}
			}
		}

		break;
	}
	case ROACH_SCARED_BY_LIGHT:
	{
		if ( GETENTITYILLUM( ENT( pev ) ) <= m_flLastLightLevel )
		{
			SetActivity( ACT_IDLE );
			m_flLastLightLevel = GETENTITYILLUM( ENT( pev ) );
		}
		break;
	}
	}

	if ( m_flGroundSpeed != 0 )
	{
		Move( flInterval );
	}
}

void CRoach ::PickNewDest( int iCondition )
{
	Vector vecNewDir;
	Vector vecDest;
	float flDist;

	m_iMode = iCondition;

	if ( m_iMode == ROACH_SMELL_FOOD )
	{
		CSound *pSound;

		pSound = CSoundEnt::SoundPointerForIndex( m_iAudibleList );

		if ( pSound )
		{
			m_Route[0].vecLocation.x = pSound->m_vecOrigin.x + ( 3 - RANDOM_LONG( 0, 5 ) );
			m_Route[0].vecLocation.y = pSound->m_vecOrigin.y + ( 3 - RANDOM_LONG( 0, 5 ) );
			m_Route[0].vecLocation.z = pSound->m_vecOrigin.z;
			m_Route[0].iType         = bits_MF_TO_LOCATION;
			m_movementGoal           = RouteClassify( m_Route[0].iType );
			return;
		}
	}

	do
	{
		vecNewDir.x = RANDOM_FLOAT( -1, 1 );
		vecNewDir.y = RANDOM_FLOAT( -1, 1 );
		flDist      = 256 + ( RANDOM_LONG( 0, 255 ) );
		vecDest     = pev->origin + vecNewDir * flDist;

	} while ( ( vecDest - pev->origin ).Length2D() < 128 );

	m_Route[0].vecLocation.x = vecDest.x;
	m_Route[0].vecLocation.y = vecDest.y;
	m_Route[0].vecLocation.z = pev->origin.z;
	m_Route[0].iType         = bits_MF_TO_LOCATION;
	m_movementGoal           = RouteClassify( m_Route[0].iType );

	if ( RANDOM_LONG( 0, 9 ) == 1 )
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_BODY, "roach/rch_walk.wav", 1, ATTN_NORM, 0, 80 + RANDOM_LONG( 0, 39 ) );
	}
}

void CRoach ::Move( float flInterval )
{
	float flWaypointDist;
	Vector vecApex;

	flWaypointDist = ( m_Route[m_iRouteIndex].vecLocation - pev->origin ).Length2D();
	MakeIdealYaw( m_Route[m_iRouteIndex].vecLocation );

	ChangeYaw( pev->yaw_speed );
	UTIL_MakeVectors( pev->angles );

	if ( RANDOM_LONG( 0, 7 ) == 1 )
	{
		if ( !WALK_MOVE( ENT( pev ), pev->ideal_yaw, 4, WALKMOVE_NORMAL ) )
		{
			PickNewDest( m_iMode );
		}
	}

	WALK_MOVE( ENT( pev ), pev->ideal_yaw, m_flGroundSpeed * flInterval, WALKMOVE_NORMAL );

	if ( flWaypointDist <= m_flGroundSpeed * flInterval )
	{

		SetActivity( ACT_IDLE );
		m_flLastLightLevel = GETENTITYILLUM( ENT( pev ) );

		if ( m_iMode == ROACH_SMELL_FOOD )
		{
			m_iMode = ROACH_EAT;
		}
		else
		{
			m_iMode = ROACH_IDLE;
		}
	}

	if ( RANDOM_LONG( 0, 149 ) == 1 && m_iMode != ROACH_SCARED_BY_LIGHT && m_iMode != ROACH_SMELL_FOOD )
	{
		PickNewDest( FALSE );
	}
}

void CRoach ::Look( int iDistance )
{
	CBaseEntity *pSightEnt = NULL;
	CBaseEntity *pPreviousEnt;
	int iSighted = 0;

	ClearConditions( bits_COND_SEE_HATE | bits_COND_SEE_DISLIKE | bits_COND_SEE_ENEMY | bits_COND_SEE_FEAR );

	if ( FNullEnt( FIND_CLIENT_IN_PVS( edict() ) ) )
	{
		return;
	}

	m_pLink      = NULL;
	pPreviousEnt = this;

	while ( ( pSightEnt = UTIL_FindEntityInSphere( pSightEnt, pev->origin, iDistance ) ) != NULL )
	{
		if ( pSightEnt->IsPlayer() || FBitSet( pSightEnt->pev->flags, FL_MONSTER ) )
		{
			if (  !FBitSet( pSightEnt->pev->flags, FL_NOTARGET ) && pSightEnt->pev->health > 0 )
			{
				pPreviousEnt->m_pLink = pSightEnt;
				pSightEnt->m_pLink    = NULL;
				pPreviousEnt          = pSightEnt;

				switch ( IRelationship( pSightEnt ) )
				{
				case R_FR:
					iSighted |= bits_COND_SEE_FEAR;
					break;
				case R_NO:
					break;
				default:
					ALERT( at_console, "%s can't asses %s\n", STRING( pev->classname ), STRING( pSightEnt->pev->classname ) );
					break;
				}
			}
		}
	}
	SetConditions( iSighted );
}

