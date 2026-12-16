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
#include "rcr/crossbow/gas_tick.h"
#include "ai/nodes.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "systems/effects.h"
#include "rcr/crossbow/sv_killname.h"

#include <vector>

#ifndef CLIENT_DLL

#define BOLT_FUSE            0.2f
#define BOLT_RANGE           8192.0f
#define BOLT_DIRECT_DAMAGE   80.0f
#define BOLT_DIRECT_PWR      100.0f
#define BOLT_GAS_DIRECT      30.0f
#define BOLT_GAS_DIRECT_PWR  40.0f
#define BOLT_IMPACT_SPLASH   45.0f
#define BOLT_BLAST_DAMAGE    65.0f
#define BOLT_BLAST_RADIUS    160.0f
#define BOLT_SHARDS          5
#define BOLT_SHARD_DAMAGE    30.0f
#define BOLT_SHARD_RADIUS    96.0f
#define BOLT_SHARD_FUSE      1.0f
#define BOLT_GAS_TIME        4.0f
#define BOLT_GAS_TIME_PWR    7.0f
#define BOLT_GAS_RADIUS      192.0f
#define BOLT_GAS_RADIUS_PWR  288.0f
#define BOLT_GAS_DAMAGE      10.0f
#define BOLT_GAS_DAMAGE_PWR  12.0f
#define BOLT_GAS_PUFFS       8
#define BOLT_GAS_PUFFS_PWR   12

static int s_iAcidSpray;

struct GasExposure
{
	EHANDLE hTarget;
	float flLastTick;
};

static std::vector<GasExposure> s_gasExposure;

class CBoltGas : public CBaseEntity
{
  public:
	void Start( entvars_t *pevShooter, BOOL bPowerUp );
	void EXPORT GasThink( void );
	void SprayAcid( void );
	void UpdateOnRemove( void );

	EHANDLE m_hShooter;
	EHANDLE m_hPuffs[BOLT_GAS_PUFFS_PWR];
	float m_flRadius;
	float m_flDie;
	BOOL m_bPowerUp;
};

LINK_ENTITY_TO_CLASS( crossbow_gas, CBoltGas );

void CBoltGas::Start( entvars_t *pevShooter, BOOL bPowerUp )
{
	m_bPowerUp = bPowerUp;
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
		pPuff->SetTransparency( kRenderTransAdd, bPowerUp ? 170 : 90, 200, 40, bPowerUp ? 185 : 150, kRenderFxNone );
		pPuff->SetScale( m_flRadius / 90.0f * RANDOM_FLOAT( 0.8, 1.3 ) );
		pPuff->pev->framerate = RANDOM_FLOAT( 8, 13 );
		pPuff->TurnOn();
		m_hPuffs[i] = pPuff;
	}

	EMIT_SOUND( ENT( pev ), CHAN_BODY, "ambience/steamburst1.wav", 1, ATTN_NORM );
	if ( m_bPowerUp )
		SprayAcid();
	SetThink( &CBoltGas::GasThink );
	pev->nextthink = gpGlobals->time + CROSSBOW_GAS_TICK;
}

void CBoltGas::SprayAcid( void )
{
	for ( int i = 1; i < BOLT_GAS_PUFFS_PWR; i += 4 )
	{
		CBaseEntity *pPuff = m_hPuffs[i + RANDOM_LONG( 0, 2 )];
		if ( !pPuff )
			continue;

		const Vector vecOffset = pPuff->pev->origin - pev->origin;
		const Vector vecFrom = pev->origin + vecOffset * 0.8f;
		const Vector vecDir = Vector( vecOffset.x, vecOffset.y, m_flRadius * 0.45f ).Normalize();

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFrom );
		WRITE_BYTE( TE_SPRITE_SPRAY );
		WRITE_COORD( vecFrom.x );
		WRITE_COORD( vecFrom.y );
		WRITE_COORD( vecFrom.z );
		WRITE_COORD( vecDir.x );
		WRITE_COORD( vecDir.y );
		WRITE_COORD( vecDir.z );
		WRITE_SHORT( s_iAcidSpray );
		WRITE_BYTE( 7 );
		WRITE_BYTE( 32 );
		WRITE_BYTE( 45 );
		MESSAGE_END();
	}
}

void CBoltGas::GasThink( void )
{
	if ( gpGlobals->time > m_flDie )
	{
		UTIL_Remove( this );
		return;
	}
	pev->nextthink = gpGlobals->time + CROSSBOW_GAS_TICK;
	if ( m_bPowerUp )
		SprayAcid();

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
		const unsigned int iTarget = pEntity->entindex();
		if ( s_gasExposure.size() <= iTarget )
			s_gasExposure.resize( iTarget + 1 );

		GasExposure &exposure = s_gasExposure[iTarget];
		if ( exposure.hTarget.Get() == pEntity->edict() &&
		     !Crossbow_GasTickReady( gpGlobals->time, exposure.flLastTick ) )
			continue;

		exposure.hTarget = pEntity;
		exposure.flLastTick = gpGlobals->time;
		CCrossbowKillName name( pev, m_bPowerUp ? "crossbow_biggas" : "crossbow_gas" );
		pEntity->TakeDamage( pev, pevAttacker, m_bPowerUp ? BOLT_GAS_DAMAGE_PWR : BOLT_GAS_DAMAGE, DMG_GENERIC );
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
	s_iAcidSpray = PRECACHE_MODEL( "sprites/tinyspit.spr" );
	m_iTrail = PRECACHE_MODEL( "sprites/streak.spr" );
}

int CCrossbowBolt::Classify( void )
{
	return CLASS_NONE;
}

static void BoltTrail( const Vector &vecFrom, const Vector &vecTo, int iSprite, int iWidth,
                       int iRed, int iGreen, int iBlue )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecFrom.x );
	WRITE_COORD( vecFrom.y );
	WRITE_COORD( vecFrom.z );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	WRITE_SHORT( iSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( 0 );
	WRITE_BYTE( iRed );
	WRITE_BYTE( iGreen );
	WRITE_BYTE( iBlue );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

void CCrossbowBolt::Fire( const Vector &vecSrc, const Vector &vecDir )
{
	const Vector vecMuzzle = vecSrc + gpGlobals->v_right * 4 - gpGlobals->v_up * 5;
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecDir * BOLT_RANGE, dont_ignore_monsters, pev->owner, &tr );
	const bool bGas = m_iType == BOLT_GAS;
	const int iRed = bGas ? ( m_bPowerUp ? 205 : 75 ) : 255;
	const int iGreen = bGas ? 255 : ( m_bPowerUp ? 45 : 165 );
	BoltTrail( vecMuzzle, tr.vecEndPos, m_iTrail, m_bPowerUp ? 6 : 4, iRed, iGreen, bGas ? 40 : 25 );
	if ( !bGas )
		BoltTrail( vecMuzzle, tr.vecEndPos, m_iTrail, 1, 255, 255, 255 );

	if ( tr.flFraction >= 1.0 )
	{
		UTIL_Remove( this );
		return;
	}

	m_vecDir = vecDir;
	pev->solid = SOLID_NOT;
	pev->movetype = MOVETYPE_NONE;
	pev->angles = UTIL_VecToAngles( vecDir );
	UTIL_SetOrigin( pev, tr.vecEndPos );
	Impact( CBaseEntity::Instance( tr.pHit ), tr );
}

void CCrossbowBolt::BoltTouch( CBaseEntity *pOther )
{
	if ( FClassnameIs( pOther->pev, "bolt" ) )
		return;

	m_vecDir = pev->velocity.Normalize();
	TraceResult tr = UTIL_GetGlobalTrace();
	Impact( pOther, tr );
}

void CCrossbowBolt::Impact( CBaseEntity *pOther, TraceResult &tr )
{
	SetTouch( NULL );
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY ||
	     UTIL_PointContents( pev->origin + m_vecDir ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	if ( m_iType == BOLT_SHARD )
	{
		UTIL_SetOrigin( pev, pev->origin - m_vecDir * 4 );
		ExplodeThink();
		return;
	}

	const bool bGas = m_iType == BOLT_GAS;
	if ( pOther && pOther->pev->takedamage != DAMAGE_NO && pev->owner )
	{
		m_hDirectHit = pOther;
		const float flBoltDamage = pOther->IsPlayer() && g_pGameRules->IsMultiplayer()
		                               ? gSkillData.plrDmgCrossbowClient
		                               : BOLT_DIRECT_DAMAGE;
		const float flDamage = bGas ? ( m_bPowerUp ? BOLT_GAS_DIRECT_PWR : BOLT_GAS_DIRECT )
		                            : ( m_bPowerUp ? BOLT_DIRECT_PWR : flBoltDamage );
		const char *pszName = bGas ? ( m_bPowerUp ? "crossbow_biggas" : "crossbow_gas" ) : "crossbow_blast";
		entvars_t *pevOwner = VARS( pev->owner );
		CCrossbowKillName name( pev, pszName );
		ClearMultiDamage();
		pOther->TraceAttack( pevOwner, flDamage, m_vecDir, &tr, DMG_NEVERGIB );
		ApplyMultiDamage( pev, pevOwner );
		EMIT_SOUND( ENT( pev ), CHAN_BODY, RANDOM_LONG( 0, 1 ) ? "weapons/xbow_hitbod1.wav" : "weapons/xbow_hitbod2.wav",
		            1, ATTN_NORM );
	}
	else
	{
		EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/xbow_hit1.wav", 1, ATTN_NORM );
		if ( UTIL_PointContents( pev->origin ) != CONTENTS_WATER )
			UTIL_Sparks( pev->origin );
	}

	if ( bGas )
	{
		ReleaseGas();
		return;
	}

	UTIL_SetOrigin( pev, pev->origin - m_vecDir * 4 );
	if ( m_hDirectHit.Get() || m_bPowerUp )
		FuseThink();
	else
		Stick();
}

void CCrossbowBolt::Stick( void )
{
	EMIT_SOUND( ENT( pev ), CHAN_ITEM, "fvox/beep.wav", 0.8, ATTN_NORM );
	SetThink( &CCrossbowBolt::FuseThink );
	pev->nextthink = gpGlobals->time + BOLT_FUSE;
}

void CCrossbowBolt::FuseThink( void )
{
	if ( m_bPowerUp )
		Shatter();
	ExplodeThink();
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
		pShard->m_hDirectHit  = static_cast<CBaseEntity *>( m_hDirectHit );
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
		WRITE_BYTE( 65 );
		WRITE_BYTE( 45 );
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
	pev->nextthink = gpGlobals->time + CROSSBOW_GAS_TICK;

	if ( pev->waterlevel == 0 )
		return;

	UTIL_BubbleTrail( pev->origin - pev->velocity * 0.1, pev->origin, 1 );
}

void CCrossbowBolt::ExplodeThink( void )
{
	int iContents = UTIL_PointContents( pev->origin );
	int iScale;

	float flRadius = BOLT_BLAST_RADIUS;
	pev->dmg       = m_hDirectHit.Get() ? BOLT_IMPACT_SPLASH : BOLT_BLAST_DAMAGE;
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
	CBaseEntity *pDirectHit = m_hDirectHit;
	if ( !pDirectHit )
	{
		::RadiusDamage( pev->origin, pev, pevOwner, pev->dmg, flRadius, CLASS_NONE, DMG_BLAST | DMG_ALWAYSGIB );
	}
	else
	{
		const Vector vecOrigin = pev->origin + Vector( 0, 0, 1 );
		const bool bInWater = iContents == CONTENTS_WATER;
		CBaseEntity *pTarget = NULL;
		while ( ( pTarget = UTIL_FindEntityInSphere( pTarget, vecOrigin, flRadius ) ) != NULL )
		{
			if ( pTarget == pDirectHit || pTarget->pev->takedamage == DAMAGE_NO ||
			     ( bInWater && pTarget->pev->waterlevel == 0 ) || ( !bInWater && pTarget->pev->waterlevel == 3 ) )
				continue;

			TraceResult tr;
			UTIL_TraceLine( vecOrigin, pTarget->BodyTarget( vecOrigin ), dont_ignore_monsters, edict(), &tr );
			if ( tr.flFraction < 1.0f && tr.pHit != pTarget->edict() )
				continue;

			const float flDistance = tr.fStartSolid ? 0.0f : ( tr.vecEndPos - vecOrigin ).Length();
			if ( flDistance < flRadius )
				pTarget->TakeDamage( pev, pevOwner ? pevOwner : pev,
				                     pev->dmg * ( 1.0f - flDistance / flRadius ), DMG_BLAST | DMG_ALWAYSGIB );
		}
	}

	UTIL_Remove( this );
}

#endif

#endif
