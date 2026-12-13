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
#include "items/item_evolution.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/crossbow/sv_bolt.h"
#include "ai/nodes.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "systems/effects.h"
#include "rcr/crossbow/sv_killname.h"

#ifndef CLIENT_DLL

#define BOLT_FUSE            1.5f
#define BOLT_BLAST_DAMAGE    85.0f
#define BOLT_BLAST_RADIUS    160.0f
#define BOLT_SHARDS          5
#define BOLT_SHARD_DAMAGE    30.0f
#define BOLT_SHARD_RADIUS    96.0f
#define BOLT_SHARD_FUSE      1.0f
#define BOLT_GAS_TIME        4.0f
#define BOLT_GAS_TIME_PWR    7.0f
#define BOLT_GAS_RADIUS      128.0f
#define BOLT_GAS_RADIUS_PWR  192.0f
#define BOLT_GAS_TICK        0.5f
#define BOLT_GAS_DAMAGE      8.0f
#define BOLT_GAS_PUFFS       8
#define BOLT_GAS_PUFFS_PWR   12

class CBoltGas : public CBaseEntity
{
  public:
	void Start( entvars_t *pevShooter, BOOL bPowerUp );
	void EXPORT GasThink( void );
	void UpdateOnRemove( void );

	EHANDLE m_hShooter;
	EHANDLE m_hPuffs[BOLT_GAS_PUFFS_PWR];
	float m_flRadius;
	float m_flDie;
};

LINK_ENTITY_TO_CLASS( crossbow_gas, CBoltGas );

void CBoltGas::Start( entvars_t *pevShooter, BOOL bPowerUp )
{
	pev->classname = MAKE_STRING( "bolt" );
	pev->solid     = SOLID_NOT;
	pev->movetype  = MOVETYPE_NONE;
	pev->effects   = EF_NODRAW;
	m_hShooter     = pevShooter ? CBaseEntity::Instance( pevShooter ) : NULL;
	m_flRadius     = bPowerUp ? BOLT_GAS_RADIUS_PWR : BOLT_GAS_RADIUS;
	m_flDie        = gpGlobals->time + ( bPowerUp ? BOLT_GAS_TIME_PWR : BOLT_GAS_TIME );

	int iPuffs = bPowerUp ? BOLT_GAS_PUFFS_PWR : BOLT_GAS_PUFFS;
	for ( int i = 0; i < iPuffs; i++ )
	{
		Vector vecAt = pev->origin;
		if ( i > 0 )
		{
			TraceResult tr;
			Vector vecTo = pev->origin + Vector( RANDOM_FLOAT( -0.65, 0.65 ), RANDOM_FLOAT( -0.65, 0.65 ),
			                                     RANDOM_FLOAT( -0.25, 0.4 ) ) *
			                                 m_flRadius;
			UTIL_TraceLine( pev->origin, vecTo, ignore_monsters, edict(), &tr );
			vecAt = tr.vecEndPos;
		}
		CSprite *pPuff = CSprite::SpriteCreate( "sprites/steam1.spr", vecAt, FALSE );
		pPuff->pev->spawnflags |= SF_SPRITE_TEMPORARY;
		pPuff->SetTransparency( kRenderTransAdd, 90, 200, 40, 150, kRenderFxNone );
		pPuff->SetScale( m_flRadius / 90.0f * RANDOM_FLOAT( 0.8, 1.3 ) );
		pPuff->pev->framerate = RANDOM_FLOAT( 8, 13 );
		pPuff->TurnOn();
		m_hPuffs[i] = pPuff;
	}

	EMIT_SOUND( ENT( pev ), CHAN_BODY, "ambience/steamburst1.wav", 1, ATTN_NORM );
	SetThink( &CBoltGas::GasThink );
	pev->nextthink = gpGlobals->time + 0.1;
}

void CBoltGas::GasThink( void )
{
	if ( gpGlobals->time >= m_flDie )
	{
		UTIL_Remove( this );
		return;
	}
	pev->nextthink = gpGlobals->time + BOLT_GAS_TICK;

	CBaseEntity *pShooter  = m_hShooter;
	entvars_t *pevAttacker = pShooter ? pShooter->pev : pev;
	CBaseEntity *pEntity   = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flRadius ) ) != NULL )
	{
		if ( pEntity->pev->takedamage == DAMAGE_NO || ( pEntity->pev->effects & EF_NODRAW ) )
			continue;
		if ( pShooter && pEntity != pShooter && pShooter->IsPlayer() && pEntity->IsPlayer() &&
		     g_pGameRules->PlayerRelationship( (CBasePlayer *)pShooter, pEntity ) == GR_TEAMMATE )
			continue;
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pEntity->Center(), ignore_monsters, edict(), &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEntity->edict() )
			continue;
		CCrossbowKillName name( pev, m_flRadius == BOLT_GAS_RADIUS_PWR ? "crossbow_biggas" : "crossbow_gas" );
		pEntity->TakeDamage( pev, pevAttacker, BOLT_GAS_DAMAGE, DMG_GENERIC );
	}
}

void CBoltGas::UpdateOnRemove( void )
{
	for ( int i = 0; i < BOLT_GAS_PUFFS_PWR; i++ )
	{
		CBaseEntity *pPuff = m_hPuffs[i];
		if ( pPuff )
			UTIL_Remove( pPuff );
	}
	CBaseEntity::UpdateOnRemove();
}

LINK_ENTITY_TO_CLASS( crossbow_bolt, CCrossbowBolt );

CCrossbowBolt *CCrossbowBolt::BoltCreate( void )
{
	CCrossbowBolt *pBolt  = GetClassPtr( (CCrossbowBolt *)NULL );
	PowerUp_TrackAttack( pBolt );
	pBolt->pev->classname = MAKE_STRING( "bolt" );
	pBolt->Spawn();

	return pBolt;
}

void CCrossbowBolt::Spawn()
{
	Precache();
	pev->movetype = MOVETYPE_FLY;
	pev->solid    = SOLID_BBOX;

	pev->gravity = 0.5;
	m_iType      = BOLT_EXPLOSIVE;

	SET_MODEL( ENT( pev ), "models/crossbow_bolt.mdl" );

	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );

	SetTouch( &CCrossbowBolt::BoltTouch );
	SetThink( &CCrossbowBolt::BubbleThink );
	pev->nextthink = gpGlobals->time + 0.2;
}

void CCrossbowBolt::Precache()
{
	PRECACHE_MODEL( "models/crossbow_bolt.mdl" );
	PRECACHE_SOUND( "weapons/xbow_hitbod1.wav" );
	PRECACHE_SOUND( "weapons/xbow_hitbod2.wav" );
	PRECACHE_SOUND( "weapons/xbow_fly1.wav" );
	PRECACHE_SOUND( "weapons/xbow_hit1.wav" );
	PRECACHE_SOUND( "fvox/beep.wav" );
	PRECACHE_SOUND( "ambience/steamburst1.wav" );
	PRECACHE_MODEL( "sprites/steam1.spr" );
	m_iTrail = PRECACHE_MODEL( "sprites/streak.spr" );
}

int CCrossbowBolt::Classify( void )
{
	return CLASS_NONE;
}

void CCrossbowBolt::BoltTouch( CBaseEntity *pOther )
{
	if ( FClassnameIs( pOther->pev, "bolt" ) )
		return;

	m_vecDir = pev->velocity.Normalize();

	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		SetTouch( NULL );
		UTIL_Remove( this );
		return;
	}

	if ( m_iType == BOLT_SHARD )
	{
		SetTouch( NULL );
		pev->origin = pev->origin - m_vecDir * 8;
		ExplodeThink();
		return;
	}
	if ( m_iType == BOLT_GAS )
	{
		SetTouch( NULL );
		ReleaseGas();
		return;
	}

	SetTouch( NULL );

	if ( pOther->pev->takedamage )
	{
		TraceResult tr = UTIL_GetGlobalTrace();
		entvars_t *pevOwner;

		pevOwner = VARS( pev->owner );

		ClearMultiDamage();

		if ( pOther->IsPlayer() )
		{
			pOther->TraceAttack( pevOwner, gSkillData.plrDmgCrossbowClient, m_vecDir, &tr, DMG_NEVERGIB );
		}
		else
		{
			pOther->TraceAttack( pevOwner, gSkillData.plrDmgCrossbowMonster, m_vecDir, &tr, DMG_BULLET | DMG_NEVERGIB );
		}

		{
			CCrossbowKillName name( pev, "crossbow_blast" );
			ApplyMultiDamage( pev, pevOwner );
		}

		switch ( RANDOM_LONG( 0, 1 ) )
		{
		case 0:
			EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/xbow_hitbod1.wav", 1, ATTN_NORM );
			break;
		case 1:
			EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/xbow_hitbod2.wav", 1, ATTN_NORM );
			break;
		}
	}
	else
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_BODY, "weapons/xbow_hit1.wav", RANDOM_FLOAT( 0.95, 1.0 ), ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 7 ) );

		if ( UTIL_PointContents( pev->origin ) != CONTENTS_WATER )
		{
			UTIL_Sparks( pev->origin );
		}
	}

	Stick( pOther );
}

void CCrossbowBolt::Stick( CBaseEntity *pOther )
{
	Vector vecAt = pev->origin;
	if ( !pOther->pev->takedamage || !pOther->IsPlayer() )
		vecAt = vecAt - m_vecDir * 8;

	pev->angles    = UTIL_VecToAngles( m_vecDir );
	pev->angles.z  = RANDOM_LONG( 0, 360 );
	pev->solid     = SOLID_NOT;
	pev->movetype  = MOVETYPE_NONE;
	pev->velocity  = Vector( 0, 0, 0 );
	pev->avelocity = Vector( 0, 0, 0 );
	UTIL_SetOrigin( pev, vecAt );

	if ( !FClassnameIs( pOther->pev, "worldspawn" ) )
	{
		m_hStuck      = pOther;
		m_bStuckAlive = ( pOther->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) != 0;
		m_vecStuck    = vecAt - pOther->pev->origin;
	}

	m_flBlast = gpGlobals->time + BOLT_FUSE;
	m_flBeep  = gpGlobals->time;
	SetThink( &CCrossbowBolt::FuseThink );
	pev->nextthink = gpGlobals->time;
}

void CCrossbowBolt::FuseThink( void )
{
	CBaseEntity *pStuck = m_hStuck;
	if ( pStuck )
	{
		if ( m_bStuckAlive && !pStuck->IsAlive() )
			m_hStuck = NULL;
		else
			UTIL_SetOrigin( pev, pStuck->pev->origin + m_vecStuck );
	}

	if ( gpGlobals->time >= m_flBlast )
	{
		if ( m_bPowerUp )
			Shatter();
		ExplodeThink();
		return;
	}

	if ( gpGlobals->time >= m_flBeep )
	{
		float flLeft = m_flBlast - gpGlobals->time;
		EMIT_SOUND_DYN( ENT( pev ), CHAN_ITEM, "fvox/beep.wav", 0.8, ATTN_NORM, 0, 100 + (int)( ( BOLT_FUSE - flLeft ) * 40 ) );
		m_flBeep = gpGlobals->time + ( flLeft > 0.6f ? 0.4f : 0.18f );
	}
	pev->nextthink = gpGlobals->time + 0.02;
}

void CCrossbowBolt::Shatter( void )
{
	if ( !pev->owner )
		return;

	Vector vecBack = -m_vecDir;
	Vector vecFrom = pev->origin + vecBack * 4;
	for ( int i = 0; i < BOLT_SHARDS; i++ )
	{
		Vector vecDir( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ) );
		vecDir = vecDir.Normalize();
		if ( DotProduct( vecDir, vecBack ) < 0 )
			vecDir = -vecDir;

		CCrossbowBolt *pShard = BoltCreate();
		pShard->m_iType       = BOLT_SHARD;
		pShard->pev->owner    = pev->owner;
		pShard->pev->movetype = MOVETYPE_TOSS;
		pShard->pev->gravity  = 0.8;
		pShard->pev->origin   = vecFrom;
		pShard->pev->velocity = vecDir * RANDOM_FLOAT( 350, 550 ) + Vector( 0, 0, 120 );
		pShard->pev->angles   = UTIL_VecToAngles( pShard->pev->velocity );
		UTIL_SetOrigin( pShard->pev, vecFrom );
		pShard->SetThink( &CCrossbowBolt::ExplodeThink );
		pShard->pev->nextthink = gpGlobals->time + BOLT_SHARD_FUSE;

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFrom );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT( pShard->entindex() );
		WRITE_SHORT( m_iTrail );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 2 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 140 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( 200 );
		MESSAGE_END();
	}
}

void CCrossbowBolt::ReleaseGas( void )
{
	Vector vecCenter    = pev->origin - m_vecDir * 16;
	CBoltGas *pGas      = GetClassPtr( (CBoltGas *)NULL );
	PowerUp_TrackAttack( pGas );
	pGas->pev->origin   = vecCenter;
	UTIL_SetOrigin( pGas->pev, vecCenter );
	pGas->Start( pev->owner ? VARS( pev->owner ) : NULL, m_bPowerUp );
	UTIL_Remove( this );
}

void CCrossbowBolt::BubbleThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if ( pev->waterlevel == 0 )
		return;

	UTIL_BubbleTrail( pev->origin - pev->velocity * 0.1, pev->origin, 1 );
}

void CCrossbowBolt::ExplodeThink( void )
{
	int iContents = UTIL_PointContents( pev->origin );
	int iScale;

	float flRadius = BOLT_BLAST_RADIUS;
	pev->dmg       = BOLT_BLAST_DAMAGE;
	iScale         = 20;
	if ( m_iType == BOLT_SHARD )
	{
		flRadius = BOLT_SHARD_RADIUS;
		pev->dmg = BOLT_SHARD_DAMAGE;
		iScale   = 10;
	}
	SetTouch( NULL );
	SetThink( NULL );

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	if ( iContents != CONTENTS_WATER )
	{
		WRITE_SHORT( g_sModelIndexFireball );
	}
	else
	{
		WRITE_SHORT( g_sModelIndexWExplosion );
	}
	WRITE_BYTE( iScale );
	WRITE_BYTE( 15 );
	WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	entvars_t *pevOwner;

	if ( pev->owner )
		pevOwner = VARS( pev->owner );
	else
		pevOwner = NULL;

	pev->owner = NULL;

	CCrossbowKillName name( pev, m_iType == BOLT_SHARD ? "crossbow_shards" : "crossbow_blast" );
	::RadiusDamage( pev->origin, pev, pevOwner, pev->dmg, flRadius, CLASS_NONE, DMG_BLAST | DMG_ALWAYSGIB );

	UTIL_Remove( this );
}

#endif

#endif
