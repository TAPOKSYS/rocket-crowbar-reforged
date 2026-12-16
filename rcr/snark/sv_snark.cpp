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
#if !defined( OEM_BUILD ) && !defined( HLDEMO_BUILD )

#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/snark/sv_snark.h"
#include "ai/nodes.h"
#include "core/player.h"
#include "ai/soundent.h"
#include "gameplay/gamerules.h"
#include "weapons/weapon_damage.h"
#include "rcr/snark/sv_killname.h"

enum w_squeak_e
{
	WSQUEAK_IDLE1 = 0,
	WSQUEAK_FIDGET,
	WSQUEAK_JUMP,
	WSQUEAK_RUN,
};

#ifndef CLIENT_DLL

float CSqueakGrenade::m_flNextBounceSoundTime = 0;


#define SNARK_LIMIT      16
#define SNARK_LAST_GEN   4
#define SWARM_START      3
#define SWARM_LIFE       10.0f
#define SWARM_BITE_PAUSE 1.0f
#define CHAIN_LIFE       10.0f
#define KAMIKAZE_LIFE    10.0f
#define KAMIKAZE_DAMAGE  95.0f
#define RUNNER_SPEED     380.0f
#define RUNNER_SIGHT     768.0f
#define HUNT_RANGE       4096.0f
#define RUNNER_PROGRESS  96.0f
#define RUNNER_DETOUR    0.8f
#define RUNNER_LEAP      200.0f
#define RUNNER_TOUCH     48.0f
#define CHAIN_ARM_DELAY  1.0f

#define LASER_LIFE       15.0f
#define LASER_FIRE_DOT   0.1f
#define LASER_DAMAGE     8
#define LASER_POP_MAX    200.0f
#define BOLT_TURN        120.0f
#define BOLT_LIFE        15.0f

static const float s_flGenScale[SNARK_LAST_GEN + 1]  = { 1.0f, 1.0f, 0.75f, 0.55f, 0.4f };
static const float s_flGenDamage[SNARK_LAST_GEN + 1] = { 80, 80, 60, 45, 32 };

static CBaseEntity *SnarkThrower( entvars_t *pev )
{
	if ( !pev->euser4 || pev->euser4->free )
		return NULL;
	return CBaseEntity::Instance( pev->euser4 );
}

static BOOL SnarkIsFoe( entvars_t *pevSelf, CBaseEntity *pTarget )
{
	CBaseEntity *pThrower = SnarkThrower( pevSelf );
	if ( !pThrower )
		return TRUE;
	if ( pTarget == pThrower )
		return FALSE;
	return !( pTarget->IsPlayer() && g_pGameRules->PlayerRelationship( pThrower, pTarget ) == GR_TEAMMATE );
}

static const char *SnarkKillName( int iType )
{
	static const char *const s_szName[] = { NULL, "snark_laser", "snark_kamikaze", "snark_swarm", "snark_chain" };
	return s_szName[iType];
}

class CSnarkBolt : public CBaseEntity
{
  public:
	void Spawn( void );
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT HomeThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );

	EHANDLE m_hTarget;
	int m_iFrom;
	float m_flWeaken;
	float m_flDie;
	float m_flLast;
};
LINK_ENTITY_TO_CLASS( snark_bolt, CSnarkBolt );

void CSnarkBolt::Spawn( void )
{
	pev->solid    = SOLID_BBOX;
	pev->movetype = MOVETYPE_FLY;
	SET_MODEL( ENT( pev ), "sprites/glow01.spr" );
	pev->rendermode  = kRenderTransAdd;
	pev->renderamt   = 255;
	pev->rendercolor = Vector( 255, 40, 40 );
	pev->scale       = 0.2f;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );
	pev->speed = RANDOM_FLOAT( 650, 750 );
	m_flDie    = gpGlobals->time + BOLT_LIFE;
	m_flLast   = gpGlobals->time;
	SetThink( &CSnarkBolt::HomeThink );
	SetTouch( &CSnarkBolt::HitTouch );
	pev->nextthink = gpGlobals->time + 0.05f;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( entindex() );
	WRITE_SHORT( MODEL_INDEX( "sprites/smoke.spr" ) );
	WRITE_BYTE( 2 );
	WRITE_BYTE( 2 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 255 );
	MESSAGE_END();
}

void CSnarkBolt::HomeThink( void )
{
	float flInterval = gpGlobals->time - m_flLast;
	m_flLast         = gpGlobals->time;
	pev->nextthink   = gpGlobals->time + 0.05f;

	if ( gpGlobals->time > m_flDie )
	{
		UTIL_Remove( this );
		return;
	}

	CBaseEntity *pTarget = m_hTarget;
	if ( !pTarget || !pTarget->IsAlive() )
		return;

	Vector vecHeading = pev->velocity.Normalize();
	Vector vecWant    = ( pTarget->Center() - pev->origin ).Normalize();
	float flAngle     = acos( max( -1.0f, min( 1.0f, DotProduct( vecHeading, vecWant ) ) ) ) * ( 180.0 / M_PI );
	float flStep      = BOLT_TURN * flInterval;
	if ( flAngle > flStep )
		vecWant = ( vecHeading + ( vecWant - vecHeading ) * ( flStep / flAngle ) ).Normalize();
	pev->velocity = vecWant * pev->speed;
}

void CSnarkBolt::HitTouch( CBaseEntity *pOther )
{
	SetTouch( NULL );
	SetThink( NULL );
	CBaseEntity *pThrower = SnarkThrower( pev );
	if ( pOther->pev->takedamage != DAMAGE_NO )
	{
		CSnarkKillName name( pev, SnarkKillName( m_iFrom ) );
		pOther->TakeDamage( pev, pThrower ? pThrower->pev : pev, LASER_DAMAGE * ( 1.0f - m_flWeaken ), DMG_ENERGYBEAM );
	}
	UTIL_Remove( this );
}

int CSqueakGrenade::CountAlive( edict_t *pThrower, int iType )
{
	int iCount           = 0;
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, "monster_snark" ) ) != NULL )
	{
		CSqueakGrenade *pSnark = (CSqueakGrenade *)pEntity;
		if ( pSnark->m_iType == iType && pSnark->pev->euser4 == pThrower && pSnark->pev->takedamage != DAMAGE_NO &&
		     !( pSnark->pev->flags & FL_KILLME ) )
			iCount++;
	}
	return iCount;
}

void CSqueakGrenade::Setup( edict_t *pThrower, int iType, int iGen, float flDie )
{
	pev->euser4 = pThrower;
	m_iType     = iType;
	m_iGen      = iGen;
	m_flDie     = flDie;
	pev->view_ofs = Vector( 0, 0, 8 );
	if ( iGen > 1 )
		pev->scale = s_flGenScale[iGen];
	if ( IsRunner() )
	{
		pev->dmg       = iType == SNARK_KAMIKAZE ? KAMIKAZE_DAMAGE : s_flGenDamage[iGen];
		pev->framerate = 1.5;
	}
}

BOOL Snark_Launch( CBasePlayer *pPlayer, int iType, const Vector &vecSpot, const Vector &vecForward, float flWeaken )
{
	int iNum    = 1;
	float flLife = iType == SNARK_LASER ? LASER_LIFE : KAMIKAZE_LIFE;
	if ( iType == SNARK_SWARM || iType == SNARK_CHAIN )
	{
		iNum   = min( iType == SNARK_SWARM ? SWARM_START : 1, SNARK_LIMIT - CSqueakGrenade::CountAlive( pPlayer->edict(), iType ) );
		flLife = iType == SNARK_SWARM ? SWARM_LIFE : CHAIN_LIFE;
		if ( iNum <= 0 )
			return FALSE;
	}

	const float flDie = gpGlobals->time + flLife;
	for ( int i = 0; i < iNum; i++ )
	{
		Vector vecAt = vecSpot + Vector( 0, 0, 9.0f * i );
		if ( UTIL_PointContents( vecAt ) == CONTENTS_SOLID )
			vecAt = vecSpot;
		CSqueakGrenade *pSnark = (CSqueakGrenade *)CBaseEntity::Create( "monster_snark", vecAt, pPlayer->pev->v_angle, pPlayer->edict() );
		if ( !pSnark )
			continue;
		pSnark->Setup( pPlayer->edict(), iType, 1, flDie );
		pSnark->pev->fuser2 = flWeaken;
		Vector vecSide = CrossProduct( vecForward, Vector( 0, 0, 1 ) ).Normalize();
		float flSide   = iNum > 1 ? 90.0f * ( i - 1 ) : 0.0f;
		pSnark->pev->velocity = vecForward * 200 + vecSide * flSide + pPlayer->pev->velocity;
	}
	return TRUE;
}

BOOL CSqueakGrenade::IsPrey( CBaseEntity *pTarget )
{
	if ( !pTarget || pTarget->pev == pev || !( pTarget->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
		return FALSE;
	if ( ( pTarget->pev->flags & FL_NOTARGET ) || !pTarget->IsAlive() || pTarget->pev->deadflag != DEAD_NO )
		return FALSE;
	if ( pTarget->pev->takedamage == DAMAGE_NO || pTarget->pev->solid == SOLID_NOT || ( pTarget->pev->effects & EF_NODRAW ) )
		return FALSE;
	if ( FClassnameIs( pTarget->pev, "monster_snark" ) )
		return FALSE;
	if ( pTarget->pev->euser4 == pev->euser4 && !strncmp( STRING( pTarget->pev->classname ), "rpg_mine_", 9 ) )
		return FALSE;
	return SnarkIsFoe( pev, pTarget );
}

CBaseEntity *CSqueakGrenade::FindPrey( float flRange, BOOL bPlayersOnly, BOOL bNeedSight )
{
	CBaseEntity *pEntity = NULL, *pBest = NULL;
	float flBest = flRange;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, flRange ) ) != NULL )
	{
		float flDist = ( pEntity->Center() - pev->origin ).Length();
		if ( flDist < flBest && ( !bPlayersOnly || pEntity->IsPlayer() ) && IsPrey( pEntity ) &&
		     ( !bNeedSight || FVisible( pEntity ) ) )
		{
			flBest = flDist;
			pBest  = pEntity;
		}
	}
	return pBest;
}

CBaseEntity *CSqueakGrenade::HuntTarget( void )
{
	CBaseEntity *pTarget = FindPrey( RUNNER_SIGHT, TRUE, TRUE );
	if ( !pTarget )
		pTarget = FindPrey( RUNNER_SIGHT, FALSE, TRUE );
	if ( !pTarget )
		pTarget = FindPrey( HUNT_RANGE, TRUE, FALSE );
	return pTarget;
}

void CSqueakGrenade::ShootBolt( void )
{
	if ( gpGlobals->time < m_flNextShot || m_hEnemy == NULL || !IsPrey( m_hEnemy ) || !FVisible( m_hEnemy ) )
		return;

	Vector vecSrc = pev->origin + Vector( 0, 0, 6 );
	Vector vecDir = ( m_hEnemy->Center() - vecSrc ).Normalize();
	UTIL_MakeVectors( pev->angles );
	if ( DotProduct( gpGlobals->v_forward, vecDir ) <= LASER_FIRE_DOT )
		return;

	m_flNextShot = gpGlobals->time + RANDOM_FLOAT( 0.6f, 0.8f );
	CSnarkBolt *pBolt = (CSnarkBolt *)CBaseEntity::Create( "snark_bolt", vecSrc, UTIL_VecToAngles( vecDir ), edict() );
	if ( !pBolt )
		return;
	pBolt->pev->euser4   = pev->euser4;
	pBolt->pev->velocity = vecDir * pBolt->pev->speed;
	pBolt->m_hTarget     = m_hEnemy;
	pBolt->m_iFrom       = m_iType;
	pBolt->m_flWeaken    = pev->fuser2;
	EMIT_SOUND_DYN( ENT( pev ), CHAN_BODY, "debris/beamstart10.wav", 0.5, 0.9, 0, RANDOM_LONG( 120, 130 ) );
}

void CSqueakGrenade::Split( void )
{
	if ( m_iGen >= SNARK_LAST_GEN || !SnarkThrower( pev ) || CountAlive( pev->euser4, m_iType ) >= SNARK_LIMIT )
		return;

	m_iGen++;
	pev->scale     = s_flGenScale[m_iGen];
	m_flNextAttack = gpGlobals->time + SWARM_BITE_PAUSE;

	Vector vecTwin = pev->origin + Vector( 0, 0, 10 );
	if ( UTIL_PointContents( vecTwin ) == CONTENTS_SOLID )
		vecTwin = pev->origin;
	CSqueakGrenade *pTwin = (CSqueakGrenade *)CBaseEntity::Create( "monster_snark", vecTwin, pev->angles, pev->euser4 );
	if ( !pTwin )
		return;
	pTwin->Setup( pev->euser4, m_iType, m_iGen, m_flDie );
	pTwin->pev->fuser2    = pev->fuser2;
	pTwin->pev->owner     = NULL;
	pTwin->m_flNextAttack = m_flNextAttack;
	pTwin->pev->velocity  = Vector( RANDOM_FLOAT( -150, 150 ), RANDOM_FLOAT( -150, 150 ), 150 );
}

void CSqueakGrenade::SpawnChildren( void )
{
	if ( m_iGen >= SNARK_LAST_GEN || gpGlobals->time >= m_flDie || !SnarkThrower( pev ) )
		return;

	float flYaw = RANDOM_FLOAT( 0, 360 );
	for ( int i = 0; i < 2; i++ )
	{
		if ( CountAlive( pev->euser4, m_iType ) >= SNARK_LIMIT )
			return;
		Vector vecAt = pev->origin + Vector( 0, 0, 10.0f * ( i + 1 ) );
		if ( UTIL_PointContents( vecAt ) == CONTENTS_SOLID )
			vecAt = pev->origin;
		Vector vecAngles( 0, flYaw + 180.0f * i, 0 );
		CSqueakGrenade *pChild = (CSqueakGrenade *)CBaseEntity::Create( "monster_snark", vecAt, vecAngles, pev->euser4 );
		if ( !pChild )
			continue;
		pChild->Setup( pev->euser4, m_iType, m_iGen + 1, m_flDie );
		pChild->pev->fuser2 = pev->fuser2;
		pChild->pev->owner = NULL;
		pChild->m_flArm    = gpGlobals->time + CHAIN_ARM_DELAY;
		UTIL_MakeVectors( vecAngles );
		pChild->pev->velocity = gpGlobals->v_forward * 300 + Vector( 0, 0, 250 );
	}
}

void CSqueakGrenade::RunThink( void )
{
	if ( m_hEnemy != NULL && !IsPrey( m_hEnemy ) )
		m_hEnemy = NULL;
	if ( m_hEnemy == NULL || ( m_flLeap == 0 && !FVisible( m_hEnemy ) ) )
	{
		CBaseEntity *pNew = HuntTarget();
		if ( pNew )
			m_hEnemy = pNew;
	}

	const BOOL bArmed    = gpGlobals->time >= m_flArm;
	const BOOL bOnGround = ( pev->flags & FL_ONGROUND ) != 0;
	const BOOL bStuck    = ( pev->origin - m_posPrev ).Length() < 4.0f;
	m_posPrev            = pev->origin;
	pev->avelocity       = g_vecZero;

	if ( m_flLeap != 0 )
	{
		const BOOL bReached = m_hEnemy != NULL && ( m_hEnemy->Center() - pev->origin ).Length() < RUNNER_TOUCH;
		const BOOL bLanded  = gpGlobals->time > m_flLeap + 0.25f && ( bOnGround || bStuck );
		if ( bReached || bLanded || gpGlobals->time > m_flLeap + 1.5f )
			m_bBlow = TRUE;
		return;
	}

	Vector vecFlat;
	if ( m_hEnemy != NULL )
	{
		Vector vecTo = m_hEnemy->Center() - pev->origin;
		if ( bArmed && vecTo.Length() < RUNNER_TOUCH )
		{
			m_bBlow = TRUE;
			return;
		}
		vecFlat      = Vector( vecTo.x, vecTo.y, 0 );
		float flFlat = vecFlat.Length();
		vecFlat      = vecFlat.Normalize();
		if ( bArmed && bOnGround && flFlat < RUNNER_LEAP && vecTo.z < 120 && FVisible( m_hEnemy ) )
		{
			float flUp    = max( 150.0f, min( 400.0f, vecTo.z / 0.45f + 90.0f ) );
			pev->flags   &= ~FL_ONGROUND;
			pev->velocity = vecFlat * min( 500.0f, flFlat / 0.45f + 60.0f ) + Vector( 0, 0, flUp );
			m_flLeap      = gpGlobals->time;
			EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_die1.wav", 1, ATTN_NORM, 0, 130 );
			return;
		}
	}
	else
	{
		UTIL_MakeVectors( Vector( 0, pev->angles.y, 0 ) );
		vecFlat = gpGlobals->v_forward;
	}

	BOOL bBlocked = FALSE;
	if ( gpGlobals->time >= m_flCheck )
	{
		bBlocked   = m_flCheck != 0 && ( pev->origin - m_posCheck ).Length2D() < RUNNER_PROGRESS;
		m_flCheck  = gpGlobals->time + 1.0f;
		m_posCheck = pev->origin;
	}
	if ( bBlocked )
	{
		const float flTurn = RANDOM_FLOAT( 60, 150 ) * ( RANDOM_LONG( 0, 1 ) ? 1 : -1 );
		m_flDetourYaw      = UTIL_VecToYaw( vecFlat ) + flTurn;
		m_flDetour         = gpGlobals->time + RUNNER_DETOUR;
	}
	if ( gpGlobals->time < m_flDetour )
	{
		UTIL_MakeVectors( Vector( 0, m_flDetourYaw, 0 ) );
		vecFlat = gpGlobals->v_forward;
	}

	if ( bOnGround )
	{
		float flUp = 90;
		if ( bStuck || bBlocked )
			flUp = 300;
		if ( bStuck && gpGlobals->time >= m_flDetour )
		{
			m_flDetourYaw = UTIL_VecToYaw( vecFlat ) + RANDOM_FLOAT( -120, 120 );
			UTIL_MakeVectors( Vector( 0, m_flDetourYaw, 0 ) );
			vecFlat    = gpGlobals->v_forward;
			m_flDetour = gpGlobals->time + RUNNER_DETOUR;
		}
		pev->flags   &= ~FL_ONGROUND;
		pev->velocity = vecFlat * RUNNER_SPEED + Vector( 0, 0, flUp );
	}
	pev->angles = Vector( 0, UTIL_VecToYaw( pev->velocity ), 0 );
}

int CSqueakGrenade::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( pev->euser4 && pevInflictor && pevInflictor != pev && pevInflictor->euser4 == pev->euser4 &&
	     ( FClassnameIs( pevInflictor, "monster_snark" ) || FClassnameIs( pevInflictor, "snark_bolt" ) ) )
		return 0;
	return CGrenade::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

LINK_ENTITY_TO_CLASS( monster_snark, CSqueakGrenade );

TYPEDESCRIPTION CSqueakGrenade::m_SaveData[] =
    {
        DEFINE_FIELD( CSqueakGrenade, m_flDie, FIELD_TIME ),
        DEFINE_FIELD( CSqueakGrenade, m_vecTarget, FIELD_VECTOR ),
        DEFINE_FIELD( CSqueakGrenade, m_flNextHunt, FIELD_TIME ),
        DEFINE_FIELD( CSqueakGrenade, m_flNextHit, FIELD_TIME ),
        DEFINE_FIELD( CSqueakGrenade, m_posPrev, FIELD_POSITION_VECTOR ),
        DEFINE_FIELD( CSqueakGrenade, m_hOwner, FIELD_EHANDLE ),
        DEFINE_FIELD( CSqueakGrenade, m_iType, FIELD_INTEGER ),
        DEFINE_FIELD( CSqueakGrenade, m_iGen, FIELD_INTEGER ),
        DEFINE_FIELD( CSqueakGrenade, m_bSplit, FIELD_BOOLEAN ),
        DEFINE_FIELD( CSqueakGrenade, m_bBlow, FIELD_BOOLEAN ),
        DEFINE_FIELD( CSqueakGrenade, m_flArm, FIELD_TIME ),
        DEFINE_FIELD( CSqueakGrenade, m_flLeap, FIELD_TIME ),
        DEFINE_FIELD( CSqueakGrenade, m_flNextShot, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CSqueakGrenade, CGrenade );

int CSqueakGrenade::Classify( void )
{
	if ( m_iMyClass != 0 )
		return m_iMyClass;

	if ( m_hEnemy != NULL )
	{
		m_iMyClass = CLASS_INSECT;
		switch ( m_hEnemy->Classify() )
		{
		case CLASS_PLAYER:
		case CLASS_HUMAN_PASSIVE:
		case CLASS_HUMAN_MILITARY:
			m_iMyClass = 0;
			return CLASS_ALIEN_MILITARY;
		}
		m_iMyClass = 0;
	}

	return CLASS_ALIEN_BIOWEAPON;
}

void CSqueakGrenade::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid    = SOLID_BBOX;

	SET_MODEL( ENT( pev ), "models/w_squeak.mdl" );
	UTIL_SetSize( pev, Vector( -4, -4, 0 ), Vector( 4, 4, 8 ) );
	UTIL_SetOrigin( pev, pev->origin );

	SetTouch( &CSqueakGrenade::SuperBounceTouch );
	SetThink( &CSqueakGrenade::HuntThink );
	pev->nextthink = gpGlobals->time + 0.1;
	m_flNextHunt   = gpGlobals->time + 1E6;

	pev->flags |= FL_MONSTER;
	pev->takedamage = DAMAGE_AIM;
	pev->health     = gSkillData.snarkHealth;
	pev->gravity    = 0.5;
	pev->friction   = 0.5;

	pev->dmg = gSkillData.snarkDmgPop;

	m_flDie = gpGlobals->time + SQUEEK_DETONATE_DELAY;

	m_flFieldOfView = 0;

	if ( pev->owner )
		m_hOwner = Instance( pev->owner );

	m_flNextBounceSoundTime = gpGlobals->time;

	pev->sequence = WSQUEAK_RUN;
	ResetSequenceInfo();

	m_iType      = SNARK_PLAIN;
	m_iGen       = 1;
	m_bSplit     = FALSE;
	m_bBlow      = FALSE;
	m_flArm      = 0;
	m_flLeap     = 0;
	m_flNextShot = gpGlobals->time + 0.5f;
	m_flCheck    = 0;
	m_flDetour   = 0;
}

void CSqueakGrenade::Precache( void )
{
	PRECACHE_MODEL( "models/w_squeak.mdl" );
	PRECACHE_SOUND( "squeek/sqk_blast1.wav" );
	PRECACHE_SOUND( "common/bodysplat.wav" );
	PRECACHE_SOUND( "squeek/sqk_die1.wav" );
	PRECACHE_SOUND( "squeek/sqk_hunt1.wav" );
	PRECACHE_SOUND( "squeek/sqk_hunt2.wav" );
	PRECACHE_SOUND( "squeek/sqk_hunt3.wav" );
	PRECACHE_SOUND( "squeek/sqk_deploy1.wav" );
	PRECACHE_SOUND( "debris/beamstart10.wav" );
	PRECACHE_MODEL( "sprites/glow01.spr" );
	PRECACHE_MODEL( "sprites/smoke.spr" );
}

void CSqueakGrenade::Killed( entvars_t *pevAttacker, int iGib )
{
	pev->model = iStringNull;
	SetThink( &CSqueakGrenade::SUB_Remove );
	SetTouch( NULL );
	pev->nextthink = gpGlobals->time + 0.1;

	pev->takedamage = DAMAGE_NO;

	EMIT_SOUND_DYN( ENT( pev ), CHAN_ITEM, "squeek/sqk_blast1.wav", 1, 0.5, 0, PITCH_NORM );

	CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, SMALL_EXPLOSION_VOLUME, 3.0 );

	UTIL_BloodDrips( pev->origin, g_vecZero, BloodColor(), 80 );

	if ( IsRunner() )
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
		WRITE_BYTE( TE_EXPLOSION );
		WRITE_COORD( pev->origin.x );
		WRITE_COORD( pev->origin.y );
		WRITE_COORD( pev->origin.z + 8 );
		WRITE_SHORT( g_sModelIndexFireball );
		WRITE_BYTE( (int)( pev->dmg * 0.25f ) );
		WRITE_BYTE( 20 );
		WRITE_BYTE( TE_EXPLFLAG_NONE );
		MESSAGE_END();
	}

	{
		CSnarkKillName name( pev, SnarkKillName( m_iType ) );
		::RadiusDamage( pev->origin, pev, m_hOwner != NULL ? m_hOwner->pev : pev, pev->dmg * ( 1.0f - pev->fuser2 ), pev->dmg * 2.5f,
		                CLASS_NONE, DMG_BLAST );
	}

	if ( m_iType == SNARK_CHAIN && m_bSplit )
	{
		m_bSplit = FALSE;
		SpawnChildren();
	}

	if ( m_hOwner != NULL )
		pev->owner = m_hOwner->edict();

	CBaseMonster::Killed( pevAttacker, GIB_ALWAYS );
}

void CSqueakGrenade::GibMonster( void )
{
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "common/bodysplat.wav", 0.75, ATTN_NORM, 0, 200 );
}

void CSqueakGrenade::HuntThink( void )
{
	if ( !IsInWorld() )
	{
		SetTouch( NULL );
		UTIL_Remove( this );
		return;
	}

	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + 0.1;

	if ( m_bBlow )
	{
		m_bSplit    = m_iType == SNARK_CHAIN;
		pev->health = -1;
		Killed( pev, 0 );
		return;
	}

	if ( gpGlobals->time >= m_flDie )
	{
		g_vecAttackDir = pev->velocity.Normalize();
		pev->health    = -1;
		Killed( pev, 0 );
		return;
	}

	if ( pev->waterlevel != 0 )
	{
		if ( pev->movetype == MOVETYPE_BOUNCE )
		{
			pev->movetype = MOVETYPE_FLY;
		}
		pev->velocity = pev->velocity * 0.9;
		pev->velocity.z += 8.0;
	}
	else if ( pev->movetype == MOVETYPE_FLY )
	{
		pev->movetype = MOVETYPE_BOUNCE;
	}

	if ( IsRunner() )
	{
		RunThink();
		return;
	}
	if ( m_iType == SNARK_SWARM && m_bSplit )
	{
		m_bSplit = FALSE;
		Split();
	}
	if ( m_iType == SNARK_LASER || m_iType == SNARK_SWARM )
		ShootBolt();

	if ( m_flNextHunt > gpGlobals->time )
		return;

	m_flNextHunt = gpGlobals->time + ( m_iType == SNARK_PLAIN ? 2.0f : 0.5f );

	CBaseEntity *pOther = NULL;
	Vector vecDir;
	TraceResult tr;

	Vector vecFlat = pev->velocity;
	vecFlat.z      = 0;
	vecFlat        = vecFlat.Normalize();

	UTIL_MakeVectors( pev->angles );

	if ( m_iType != SNARK_PLAIN )
	{
		if ( m_hEnemy == NULL || !IsPrey( m_hEnemy ) || !FVisible( m_hEnemy ) )
			m_hEnemy = HuntTarget();
	}
	else if ( m_hEnemy == NULL || !m_hEnemy->IsAlive() )
	{
		Look( 512 );
		m_hEnemy = BestVisibleEnemy();
	}

	if ( ( m_flDie - gpGlobals->time <= 0.5 ) && ( m_flDie - gpGlobals->time >= 0.3 ) )
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_die1.wav", 1, ATTN_NORM, 0, 100 + RANDOM_LONG( 0, 0x3F ) );
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 256, 0.25 );
	}

	float flpitch = 155.0 - 60.0 * ( ( m_flDie - gpGlobals->time ) / SQUEEK_DETONATE_DELAY );
	if ( flpitch < 80 )
		flpitch = 80;

	if ( m_hEnemy != NULL )
	{
		if ( FVisible( m_hEnemy ) )
		{
			vecDir      = m_hEnemy->EyePosition() - pev->origin;
			m_vecTarget = vecDir.Normalize();
		}
		else if ( m_iType != SNARK_PLAIN )
		{
			vecDir      = m_hEnemy->pev->origin - pev->origin;
			vecDir.z    = 0;
			m_vecTarget = vecDir.Normalize();
		}

		float flVel = pev->velocity.Length();
		float flAdj = 50.0 / ( flVel + 10.0 );

		if ( flAdj > 1.2 )
			flAdj = 1.2;

		pev->velocity = pev->velocity * flAdj + m_vecTarget * 300;
	}

	if ( pev->flags & FL_ONGROUND )
	{
		pev->avelocity = Vector( 0, 0, 0 );
	}
	else
	{
		if ( pev->avelocity == Vector( 0, 0, 0 ) )
		{
			pev->avelocity.x = RANDOM_FLOAT( -100, 100 );
			pev->avelocity.z = RANDOM_FLOAT( -100, 100 );
		}
	}

	if ( ( pev->origin - m_posPrev ).Length() < 1.0 )
	{
		pev->velocity.x = RANDOM_FLOAT( -100, 100 );
		pev->velocity.y = RANDOM_FLOAT( -100, 100 );
	}
	m_posPrev = pev->origin;

	pev->angles   = UTIL_VecToAngles( pev->velocity );
	pev->angles.z = 0;
	pev->angles.x = 0;
}

void CSqueakGrenade::SuperBounceTouch( CBaseEntity *pOther )
{
	float flpitch;

	TraceResult tr = UTIL_GetGlobalTrace();

	if ( pev->owner && pOther->edict() == pev->owner )
		return;

	pev->owner = NULL;

	pev->angles.x = 0;
	pev->angles.z = 0;

	if ( IsRunner() )
	{
		if ( gpGlobals->time >= m_flArm && IsPrey( pOther ) )
		{
			m_bBlow        = TRUE;
			pev->nextthink = gpGlobals->time;
		}
		return;
	}

	if ( m_flNextHit > gpGlobals->time )
		return;

	flpitch = 155.0 - 60.0 * ( ( m_flDie - gpGlobals->time ) / SQUEEK_DETONATE_DELAY );

	if ( pOther->pev->takedamage && m_flNextAttack < gpGlobals->time && ( pOther->pev->flags & FL_WORLDBRUSH ) == 0 &&
	     ( m_iType == SNARK_PLAIN || SnarkIsFoe( pev, pOther ) ) )
	{

		if ( tr.pHit == pOther->edict() )
		{
			if ( tr.pHit->v.modelindex != pev->modelindex )
			{
				const BOOL bSplitBite = m_iType == SNARK_SWARM && pOther->IsPlayer() && pOther->IsAlive();
				CSnarkKillName name( pev, SnarkKillName( m_iType ) );
				ClearMultiDamage();
				pOther->TraceAttack( pev, gSkillData.snarkDmgBite * ( 1.0f - pev->fuser2 ), gpGlobals->v_forward, &tr, DMG_SLASH );
				if ( m_hOwner != NULL )
					ApplyMultiDamage( pev, m_hOwner->pev );
				else
					ApplyMultiDamage( pev, pev );

				pev->dmg += gSkillData.snarkDmgPop;
				if ( m_iType != SNARK_PLAIN && pev->dmg > LASER_POP_MAX )
					pev->dmg = LASER_POP_MAX;

				EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "squeek/sqk_deploy1.wav", 1.0, ATTN_NORM, 0, (int)flpitch );
				m_flNextAttack = gpGlobals->time + 0.5;
				if ( bSplitBite )
					m_bSplit = TRUE;
			}
		}
	}

	m_flNextHit  = gpGlobals->time + 0.1;
	m_flNextHunt = gpGlobals->time;

	if ( g_pGameRules->IsMultiplayer() )
	{
		if ( gpGlobals->time < m_flNextBounceSoundTime )
		{
			return;
		}
	}

	if ( !( pev->flags & FL_ONGROUND ) )
	{
		float flRndSound = RANDOM_FLOAT( 0, 1 );

		if ( flRndSound <= 0.33 )
			EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt1.wav", 1, ATTN_NORM, 0, (int)flpitch );
		else if ( flRndSound <= 0.66 )
			EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt2.wav", 1, ATTN_NORM, 0, (int)flpitch );
		else
			EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt3.wav", 1, ATTN_NORM, 0, (int)flpitch );
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 256, 0.25 );
	}
	else
	{
		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 100, 0.1 );
	}

	m_flNextBounceSoundTime = gpGlobals->time + 0.5;
}

#endif

#endif

void Snark_RemoveAll( edict_t *pThrower )
{
	static const char *const s_szThrown[] = { "monster_snark", "snark_bolt" };
	for ( int i = 0; i < ARRAYSIZE( s_szThrown ); i++ )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, s_szThrown[i] ) ) != NULL )
		{
			if ( pEntity->pev->euser4 == pThrower )
			{
				STOP_SOUND( pEntity->edict(), CHAN_VOICE, "weapons/rocket1.wav" );
				UTIL_Remove( pEntity );
			}
		}
	}
}
