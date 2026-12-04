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
#include "rcr/tripmine/sv_tripmine.h"
#include "ai/nodes.h"
#include "core/player.h"
#include "systems/effects.h"
#include "gameplay/gamerules.h"

enum tripmine_e
{
	TRIPMINE_IDLE1 = 0,
	TRIPMINE_IDLE2,
	TRIPMINE_ARM1,
	TRIPMINE_ARM2,
	TRIPMINE_FIDGET,
	TRIPMINE_HOLSTER,
	TRIPMINE_DRAW,
	TRIPMINE_WORLD,
	TRIPMINE_GROUND,
};

#ifndef CLIENT_DLL

#define TRIP_ARM_TIME        2.5f
#define TRIP_LIFE            120.0f
#define TRIP_EXPLODE_DAMAGE  30
#define TRIP_HEALTH          1
#define TRIP_BEAM_DAMAGE     5000
#define TRIP_WEAK_DAMAGE     100
#define TRIP_WEAK_PAUSE      1.0f
#define TARGET_UP_BEAM       64.0f
#define TARGET_INTERVAL      6.0f
#define TARGET_RANGE         512.0f
#define TARGET_BLIND_DOT     -0.85f
#define TARGET_DAMAGE        5000
#define TARGET_THROUGH       10

static int s_iTripBeamSprite;

LINK_ENTITY_TO_CLASS( monster_tripmine, CTripmineGrenade );

TYPEDESCRIPTION CTripmineGrenade::m_SaveData[] =
    {
        DEFINE_FIELD( CTripmineGrenade, m_flPowerUp, FIELD_TIME ),
        DEFINE_FIELD( CTripmineGrenade, m_flDie, FIELD_TIME ),
        DEFINE_FIELD( CTripmineGrenade, m_vecDir, FIELD_VECTOR ),
        DEFINE_FIELD( CTripmineGrenade, m_hOwner, FIELD_EHANDLE ),
        DEFINE_FIELD( CTripmineGrenade, m_hSurface, FIELD_EHANDLE ),
        DEFINE_FIELD( CTripmineGrenade, m_bOnWorld, FIELD_BOOLEAN ),
        DEFINE_FIELD( CTripmineGrenade, m_posSurface, FIELD_VECTOR ),
        DEFINE_FIELD( CTripmineGrenade, m_angleSurface, FIELD_VECTOR ),
};

IMPLEMENT_SAVERESTORE( CTripmineGrenade, CGrenade );

void CTripmineGrenade::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_FLY;
	pev->solid    = SOLID_NOT;

	SET_MODEL( ENT( pev ), "models/v_tripmine.mdl" );
	pev->frame    = 0;
	pev->body     = 3;
	pev->sequence = TRIPMINE_WORLD;
	ResetSequenceInfo();
	pev->framerate = 0;

	UTIL_SetSize( pev, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ) );
	UTIL_SetOrigin( pev, pev->origin );

	memset( m_pBeams, 0, sizeof( m_pBeams ) );
	m_iSegments = 0;

	m_flPowerUp = gpGlobals->time + ( ( pev->spawnflags & 1 ) ? 1.0f : TRIP_ARM_TIME );
	m_flDie     = gpGlobals->time + TRIP_LIFE;
	m_flNextHurt = 0;

	pev->takedamage = DAMAGE_YES;
	pev->dmg        = TRIP_EXPLODE_DAMAGE;
	pev->health     = TRIP_HEALTH;

	UTIL_MakeAimVectors( pev->angles );
	m_vecDir = gpGlobals->v_forward;

	if ( pev->owner != NULL )
	{
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "weapons/mine_deploy.wav", 1.0, ATTN_NORM );
		EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/mine_charge.wav", 0.2, ATTN_NORM );
		m_hOwner = CBaseEntity::Instance( pev->owner );
	}
	pev->owner = NULL;

	SetThink( &CTripmineGrenade::PowerupThink );
	pev->nextthink = gpGlobals->time + 0.1;

	TraceResult tr;
	UTIL_TraceLine( pev->origin + m_vecDir * 8, pev->origin - m_vecDir * 64, ignore_monsters, ENT( pev ), &tr );
	if ( tr.flFraction >= 1.0f )
	{
		ALERT( at_console, "WARNING:Tripmine at %.0f, %.0f, %.0f removed\n", pev->origin.x, pev->origin.y, pev->origin.z );
		SetThink( &CTripmineGrenade::SUB_Remove );
		return;
	}
	m_bOnWorld = !tr.pHit || ENTINDEX( tr.pHit ) == 0;
	if ( !m_bOnWorld )
	{
		CBaseEntity *pSurface = CBaseEntity::Instance( tr.pHit );
		m_hSurface     = pSurface;
		m_posSurface   = pSurface->pev->origin;
		m_angleSurface = pSurface->pev->angles;
		pev->owner     = tr.pHit;
	}
}

void CTripmineGrenade::Precache( void )
{
	PRECACHE_MODEL( "models/v_tripmine.mdl" );
	s_iTripBeamSprite = PRECACHE_MODEL( "sprites/zbeam2.spr" );
	PRECACHE_SOUND( "weapons/mine_deploy.wav" );
	PRECACHE_SOUND( "weapons/mine_activate.wav" );
	PRECACHE_SOUND( "weapons/mine_charge.wav" );
}

void CTripmineGrenade::TurnIntoWeapon( void )
{
	CBaseEntity *pMine = Create( "weapon_tripmine", pev->origin + m_vecDir * 24, pev->angles );
	if ( pMine )
	{
		pMine->pev->spawnflags |= SF_NORESPAWN;
		( (CBasePlayerWeapon *)pMine )->m_iDefaultAmmo = (int)( AmmoCost() * ( 1.0f - pev->fuser2 ) + 0.5f );
	}
}

BOOL CTripmineGrenade::CheckAttach( void )
{
	if ( m_bOnWorld )
		return TRUE;
	CBaseEntity *pSurface = m_hSurface;
	if ( pSurface && pSurface->pev->origin == m_posSurface && pSurface->pev->angles == m_angleSurface )
		return TRUE;

	STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/mine_deploy.wav" );
	STOP_SOUND( ENT( pev ), CHAN_BODY, "weapons/mine_charge.wav" );
	if ( pev->solid == SOLID_NOT )
	{
		TurnIntoWeapon();
		KillBeam();
		SetThink( &CTripmineGrenade::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1;
	}
	else
		Killed( pev, GIB_NORMAL );
	return FALSE;
}

void CTripmineGrenade::PowerupThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	if ( !CheckAttach() )
		return;
	if ( gpGlobals->time <= m_flPowerUp )
		return;

	pev->solid = SOLID_BBOX;
	UTIL_SetOrigin( pev, pev->origin );
	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "weapons/mine_activate.wav", 0.5, ATTN_NORM, 1.0, 75 );
	SetThink( &CTripmineGrenade::TraceThink );
	pev->nextthink = gpGlobals->time;
}

void CTripmineGrenade::TraceThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05;
	if ( gpGlobals->time > m_flDie )
	{
		Killed( pev, GIB_NORMAL );
		return;
	}
	if ( !CheckAttach() )
		return;
	BeamUpdate();
}

void CTripmineGrenade::SetSegment( int i, const Vector &vecFrom, const Vector &vecTo )
{
	m_vecFrom[i] = vecFrom;
	m_vecTo[i]   = vecTo;
	if ( !m_pBeams[i] )
	{
		m_pBeams[i] = CBeam::BeamCreate( "sprites/zbeam2.spr", 26 );
		if ( !m_pBeams[i] )
			return;
		int r, g, b;
		BeamColor( r, g, b );
		m_pBeams[i]->PointsInit( vecFrom, vecTo );
		m_pBeams[i]->SetColor( r, g, b );
		m_pBeams[i]->SetScrollRate( 32 );
		m_pBeams[i]->SetBrightness( 200 );
		m_pBeams[i]->pev->spawnflags |= SF_BEAM_TEMPORARY;
	}
	m_pBeams[i]->SetStartPos( vecFrom );
	m_pBeams[i]->SetEndPos( vecTo );
	m_pBeams[i]->RelinkBeam();
}

void CTripmineGrenade::EndSegments( int iUsed )
{
	m_iSegments = iUsed;
	for ( int i = iUsed; i < TRIP_SEGMENTS; i++ )
	{
		if ( m_pBeams[i] )
		{
			UTIL_Remove( m_pBeams[i] );
			m_pBeams[i] = NULL;
		}
	}
}

BOOL CTripmineGrenade::Hurts( CBaseEntity *pHit )
{
	return pHit && pHit->pev->takedamage != DAMAGE_NO && !FClassnameIs( pHit->pev, "monster_tripmine" ) &&
	       !FClassnameIs( pHit->pev, "bouncy_tripmine" ) && !FClassnameIs( pHit->pev, "punch_tripmine" ) &&
	       !FClassnameIs( pHit->pev, "target_tripmine" );
}

void CTripmineGrenade::BeamHurt( CBaseEntity *pHit, TraceResult &tr, const Vector &vecDir )
{
	CBaseEntity *pOwner    = m_hOwner;
	entvars_t *pevAttacker = pOwner ? pOwner->pev : pev;
	float flDamage         = TRIP_BEAM_DAMAGE;
	if ( pev->fuser2 > 0 )
	{
		if ( gpGlobals->time < m_flNextHurt )
			return;
		m_flNextHurt = gpGlobals->time + TRIP_WEAK_PAUSE;
		flDamage     = TRIP_WEAK_DAMAGE * ( 1.0f - pev->fuser2 );
	}
	ClearMultiDamage();
	pHit->TraceAttack( pevAttacker, flDamage, vecDir, &tr, DMG_ENERGYBEAM );
	ApplyMultiDamage( pev, pevAttacker );
}

void CTripmineGrenade::BeamUpdate( void )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + m_vecDir * 8192, dont_ignore_monsters, ENT( pev ), &tr );
	SetSegment( 0, pev->origin, tr.vecEndPos );
	EndSegments( 1 );
	if ( tr.flFraction < 1.0f && tr.pHit )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if ( Hurts( pHit ) )
			BeamHurt( pHit, tr, m_vecDir );
	}
}

void CTripmineGrenade::KillBeam( void )
{
	EndSegments( 0 );
}

void CTripmineGrenade::UpdateOnRemove( void )
{
	KillBeam();
	CGrenade::UpdateOnRemove();
}

int CTripmineGrenade::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( gpGlobals->time < m_flPowerUp && flDamage < pev->health )
	{
		SetThink( &CTripmineGrenade::SUB_Remove );
		pev->nextthink = gpGlobals->time + 0.1;
		KillBeam();
		return FALSE;
	}
	return CGrenade::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CTripmineGrenade::Killed( entvars_t *pevAttacker, int iGib )
{
	pev->takedamage = DAMAGE_NO;
	KillBeam();

	CBaseEntity *pOwner = m_hOwner;
	if ( pevAttacker && ( pevAttacker->flags & FL_CLIENT ) )
		pev->owner = ENT( pevAttacker );
	else
		pev->owner = pOwner ? pOwner->edict() : NULL;

	SetThink( &CTripmineGrenade::ExplodeThink );
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.1, 0.3 );

	EMIT_SOUND( ENT( pev ), CHAN_BODY, "common/null.wav", 0.5, ATTN_NORM );
}

void CTripmineGrenade::ExplodeThink( void )
{
	KillBeam();
	TraceResult tr;
	UTIL_TraceLine( pev->origin + m_vecDir * 8, pev->origin - m_vecDir * 64, ignore_monsters, ENT( pev ), &tr );
	Explode( &tr, DMG_BLAST );
}

static void TripGlow( CSprite *&pGlow, const Vector &vecAt, int r, int g, int b )
{
	if ( !pGlow )
	{
		pGlow = CSprite::SpriteCreate( "sprites/glow03.spr", vecAt, FALSE );
		if ( !pGlow )
			return;
		pGlow->SetTransparency( kRenderGlow, r, g, b, 250, kRenderFxNoDissipation );
		pGlow->SetScale( 0.333f );
		pGlow->pev->spawnflags |= SF_SPRITE_TEMPORARY;
	}
	UTIL_SetOrigin( pGlow->pev, vecAt );
}

static void TripNoGlow( CSprite *&pGlow )
{
	if ( pGlow )
	{
		UTIL_Remove( pGlow );
		pGlow = NULL;
	}
}

class CBouncyTripmine : public CTripmineGrenade
{
  public:
	void Spawn( void );
	void Precache( void );
	void BeamUpdate( void );
	void UpdateOnRemove( void );
	void BeamColor( int &r, int &g, int &b ) { r = 0; g = 255; b = 0; }
	int AmmoCost( void ) { return 4; }
	void Glows( int iUsed );

	CSprite *m_pGlows[TRIP_BOUNCES];
};
LINK_ENTITY_TO_CLASS( bouncy_tripmine, CBouncyTripmine );

void CBouncyTripmine::Spawn( void )
{
	memset( m_pGlows, 0, sizeof( m_pGlows ) );
	CTripmineGrenade::Spawn();
}

void CBouncyTripmine::Precache( void )
{
	CTripmineGrenade::Precache();
	PRECACHE_MODEL( "sprites/glow03.spr" );
}

void CBouncyTripmine::Glows( int iUsed )
{
	for ( int i = 0; i < TRIP_BOUNCES; i++ )
	{
		if ( i < iUsed )
			TripGlow( m_pGlows[i], m_vecTo[i], 0, 255, 0 );
		else
			TripNoGlow( m_pGlows[i] );
	}
}

void CBouncyTripmine::BeamUpdate( void )
{
	Vector vecStart = pev->origin;
	Vector vecDir   = m_vecDir;
	TraceResult tr;
	CBaseEntity *pHit = NULL;
	int iUsed         = 0;
	for ( int i = 0; i <= TRIP_BOUNCES; i++ )
	{
		UTIL_TraceLine( vecStart, vecStart + vecDir * 8192, dont_ignore_monsters, ENT( pev ), &tr );
		SetSegment( i, vecStart, tr.vecEndPos );
		iUsed = i + 1;
		if ( tr.flFraction >= 1.0f || UTIL_PointContents( tr.vecEndPos ) == CONTENTS_SKY )
			break;
		CBaseEntity *pEntity = tr.pHit ? CBaseEntity::Instance( tr.pHit ) : NULL;
		if ( Hurts( pEntity ) )
		{
			pHit = pEntity;
			break;
		}
		const Vector vecNew = ( vecDir - tr.vecPlaneNormal * ( 2.0f * DotProduct( vecDir, tr.vecPlaneNormal ) ) ).Normalize();
		if ( DotProduct( vecNew, vecDir ) < -0.999f )
			break;
		vecDir   = vecNew;
		vecStart = tr.vecEndPos + tr.vecPlaneNormal;
	}
	EndSegments( iUsed );
	Glows( iUsed - 1 );
	if ( pHit )
		BeamHurt( pHit, tr, vecDir );
}

void CBouncyTripmine::UpdateOnRemove( void )
{
	Glows( 0 );
	CTripmineGrenade::UpdateOnRemove();
}

class CPunchTripmine : public CTripmineGrenade
{
  public:
	void Spawn( void );
	void Precache( void );
	void BeamUpdate( void );
	void UpdateOnRemove( void );
	void BeamColor( int &r, int &g, int &b ) { r = 0; g = 0; b = 255; }
	int AmmoCost( void ) { return 2; }
	void Glows( const Vector *pvecAt, int iUsed );

	CSprite *m_pGlows[TRIP_GLOWS];
};
LINK_ENTITY_TO_CLASS( punch_tripmine, CPunchTripmine );

void CPunchTripmine::Spawn( void )
{
	memset( m_pGlows, 0, sizeof( m_pGlows ) );
	CTripmineGrenade::Spawn();
}

void CPunchTripmine::Precache( void )
{
	CTripmineGrenade::Precache();
	PRECACHE_MODEL( "sprites/glow03.spr" );
}

void CPunchTripmine::Glows( const Vector *pvecAt, int iUsed )
{
	for ( int i = 0; i < TRIP_GLOWS; i++ )
	{
		if ( i < iUsed )
			TripGlow( m_pGlows[i], pvecAt[i], 0, 0, 255 );
		else
			TripNoGlow( m_pGlows[i] );
	}
}

void CPunchTripmine::BeamUpdate( void )
{
	const Vector vecEnd = pev->origin + m_vecDir * 8192;
	Vector vecStart     = pev->origin;
	edict_t *pentSkip   = edict();
	float flLeft        = TRIP_PUNCH_DIST;
	int iWalls          = 0;
	int iGlows          = 0;
	Vector vecGlows[TRIP_GLOWS];
	TraceResult tr;
	CBaseEntity *pHit = NULL;
	Vector vecStop    = vecEnd;

	for ( int i = 0; i < 32; i++ )
	{
		if ( DotProduct( vecEnd - vecStart, m_vecDir ) <= 1.0f )
			break;
		UTIL_TraceLine( vecStart, vecEnd, dont_ignore_monsters, pentSkip, &tr );
		if ( tr.flFraction >= 1.0f && !tr.fStartSolid )
			break;
		vecStop = tr.vecEndPos;
		CBaseEntity *pEntity = tr.pHit ? CBaseEntity::Instance( tr.pHit ) : NULL;
		if ( Hurts( pEntity ) )
		{
			pHit = pEntity;
			break;
		}
		if ( pEntity && !pEntity->IsBSPModel() )
		{
			pentSkip = pEntity->edict();
			vecStart = tr.vecEndPos + m_vecDir;
			continue;
		}
		if ( iWalls >= TRIP_WALLS )
			break;

		const Vector vecWayIn = tr.vecEndPos - m_vecDir;
		Vector vecAt          = tr.vecEndPos + m_vecDir;
		BOOL bOut             = FALSE;
		while ( flLeft > 0 && DotProduct( vecEnd - vecAt, m_vecDir ) > 0 )
		{
			const float flStep = ( flLeft < 8.0f ? flLeft : 8.0f );
			vecAt              = vecAt + m_vecDir * flStep;
			flLeft -= flStep;
			if ( UTIL_PointContents( vecAt ) != CONTENTS_SOLID )
			{
				bOut = TRUE;
				break;
			}
		}
		if ( !bOut )
			break;
		TraceResult trBack;
		UTIL_TraceLine( vecAt, tr.vecEndPos, ignore_monsters, ENT( pev ), &trBack );
		const Vector vecWayOut = trBack.flFraction < 1.0f ? Vector( trBack.vecEndPos ) + m_vecDir : vecAt;
		vecGlows[iGlows++]     = vecWayIn;
		vecGlows[iGlows++]     = vecWayOut;
		iWalls++;
		vecStart = vecWayOut;
		vecStop  = vecEnd;
		pentSkip = edict();
	}

	SetSegment( 0, pev->origin, vecStop );
	EndSegments( 1 );
	Glows( vecGlows, iGlows );
	if ( pHit )
		BeamHurt( pHit, tr, m_vecDir );
}

void CPunchTripmine::UpdateOnRemove( void )
{
	Glows( NULL, 0 );
	CTripmineGrenade::UpdateOnRemove();
}

class CTargetTripmine : public CTripmineGrenade
{
  public:
	void Spawn( void );
	void Precache( void );
	void BeamUpdate( void );
	void UpdateOnRemove( void );
	int AmmoCost( void ) { return 6; }

	CSprite *m_pTip;
	float m_flNextZap;
};
LINK_ENTITY_TO_CLASS( target_tripmine, CTargetTripmine );

void CTargetTripmine::Spawn( void )
{
	m_pTip      = NULL;
	m_flNextZap = 0;
	CTripmineGrenade::Spawn();
}

void CTargetTripmine::Precache( void )
{
	CTripmineGrenade::Precache();
	PRECACHE_MODEL( "sprites/glow03.spr" );
}

void CTargetTripmine::BeamUpdate( void )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + m_vecDir * TARGET_UP_BEAM, dont_ignore_monsters, ENT( pev ), &tr );
	const Vector vecTip = tr.flFraction >= 1.0f ? Vector( tr.vecEndPos ) : Vector( tr.vecEndPos ) - m_vecDir * 8;
	SetSegment( 0, pev->origin, vecTip );
	EndSegments( 1 );
	TripGlow( m_pTip, vecTip, 255, 0, 0 );
	if ( tr.flFraction < 1.0f && tr.pHit )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if ( Hurts( pHit ) )
			BeamHurt( pHit, tr, m_vecDir );
	}

	if ( m_flNextZap == 0 )
		m_flNextZap = gpGlobals->time + TARGET_INTERVAL;
	if ( gpGlobals->time < m_flNextZap )
		return;
	m_flNextZap = gpGlobals->time + 0.2f;

	float flBestScore     = -9999.0f;
	CBaseEntity *pBest    = NULL;
	Vector vecBestAim;
	for ( CBaseEntity *pEnt = UTIL_FindEntityInSphere( NULL, vecTip, TARGET_RANGE ); pEnt; pEnt = UTIL_FindEntityInSphere( pEnt, vecTip, TARGET_RANGE ) )
	{
		if ( !( pEnt->pev->flags & ( FL_CLIENT | FL_FAKECLIENT | FL_MONSTER ) ) || !Hurts( pEnt ) || !pEnt->IsAlive() )
			continue;
		const Vector vecDelta = pEnt->Center() - vecTip;
		const float flDist    = ( vecDelta.Length() > 1.0f ? vecDelta.Length() : 1.0f );
		const float flDot     = DotProduct( vecDelta / flDist, m_vecDir );
		if ( flDot < TARGET_BLIND_DOT )
			continue;
		const float flScore = ( flDist < TARGET_RANGE ? 1.0f - flDist / TARGET_RANGE : 0.0f ) * 3.0f + 2.0f;
		if ( flScore < flBestScore )
			continue;
		const Vector vecAims[3] = { pEnt->Center(), pEnt->pev->origin + pEnt->pev->view_ofs - Vector( 0, 0, 8 ),
			Vector( pEnt->pev->origin.x, pEnt->pev->origin.y, pEnt->pev->origin.z + pEnt->pev->mins.z + 8 ) };
		for ( int i = 0; i < 3; i++ )
		{
			UTIL_TraceLine( vecTip, vecAims[i], ignore_monsters, pEnt->edict(), &tr );
			if ( tr.flFraction >= 1.0f || tr.pHit == pEnt->edict() )
			{
				flBestScore = flScore;
				pBest       = pEnt;
				vecBestAim  = vecAims[i];
				break;
			}
		}
	}
	if ( !pBest )
		return;
	m_flNextZap = gpGlobals->time + TARGET_INTERVAL;

	const Vector vecDir   = ( vecBestAim - vecTip ).Normalize();
	CBaseEntity *pOwner   = m_hOwner;
	entvars_t *pevAttacker = pOwner ? pOwner->pev : pev;
	CBaseEntity *pZap     = pBest;
	Vector vecPoint       = vecBestAim;
	for ( int i = 0; i < TARGET_THROUGH && pZap; i++ )
	{
		EHANDLE hZapped;
		hZapped            = pZap;
		edict_t *pentZapped = pZap->edict();
		UTIL_TraceLine( vecPoint - vecDir * 32, vecPoint, dont_ignore_monsters, ENT( pev ), &tr );
		ClearMultiDamage();
		pZap->TraceAttack( pevAttacker, pev->fuser2 > 0 ? TRIP_WEAK_DAMAGE * ( 1.0f - pev->fuser2 ) : TARGET_DAMAGE, vecDir, &tr,
		                   DMG_ENERGYBEAM );
		ApplyMultiDamage( pev, pevAttacker );
		UTIL_TraceLine( vecPoint, vecPoint + vecDir * 8192, dont_ignore_monsters, pentZapped, &tr );
		vecPoint = Vector( tr.vecEndPos ) + vecDir * 4;
		if ( tr.flFraction >= 1.0f || !tr.pHit )
			break;
		pZap = CBaseEntity::Instance( tr.pHit );
		if ( !Hurts( pZap ) )
			break;
	}

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecTip.x );
	WRITE_COORD( vecTip.y );
	WRITE_COORD( vecTip.z );
	WRITE_COORD( vecPoint.x );
	WRITE_COORD( vecPoint.y );
	WRITE_COORD( vecPoint.z );
	WRITE_SHORT( s_iTripBeamSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 10 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 30 );
	WRITE_BYTE( 10 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 220 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

void CTargetTripmine::UpdateOnRemove( void )
{
	TripNoGlow( m_pTip );
	CTripmineGrenade::UpdateOnRemove();
}

extern "C" int Rl_TripAmmo( edict_t *pEdict )
{
	CBaseEntity *pPlayer = CBaseEntity::Instance( pEdict );
	const int iAmmo      = CBasePlayer::GetAmmoIndex( "Trip Mine" );
	return pPlayer && pPlayer->IsPlayer() && iAmmo > 0 ? ( (CBasePlayer *)pPlayer )->m_rgAmmo[iAmmo] : 0;
}

extern "C" void Rl_TripCount( const edict_t *pOwner, int *piOwn, int *piAll )
{
	static const char *const s_szClass[] = { "monster_tripmine", "bouncy_tripmine", "punch_tripmine", "target_tripmine" };
	*piOwn = *piAll = 0;
	for ( int k = 0; k < 4; k++ )
	{
		CBaseEntity *pEnt = NULL;
		while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, s_szClass[k] ) ) != NULL )
		{
			CBaseEntity *pPlanter = ( (CTripmineGrenade *)pEnt )->m_hOwner;
			( *piAll )++;
			if ( pPlanter && pPlanter->edict() == pOwner )
				( *piOwn )++;
		}
	}
}

extern "C" int Rl_TripBeams( float ( *pOut )[7], int iMax )
{
	static const char *const s_szClass[] = { "monster_tripmine", "bouncy_tripmine", "punch_tripmine", "target_tripmine" };
	int n = 0;
	for ( int k = 0; k < 4; k++ )
	{
		CBaseEntity *pEnt = NULL;
		while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, s_szClass[k] ) ) != NULL )
		{
			CTripmineGrenade *pMine = (CTripmineGrenade *)pEnt;
			if ( pMine->pev->takedamage == DAMAGE_NO )
				continue;
			const int iSegments = pMine->m_iSegments ? pMine->m_iSegments : 1;
			for ( int i = 0; i < iSegments && n < iMax; i++, n++ )
			{
				Vector vecFrom = pMine->pev->origin;
				Vector vecTo;
				if ( pMine->m_iSegments )
				{
					vecFrom = pMine->m_vecFrom[i];
					vecTo   = pMine->m_vecTo[i];
				}
				else
				{
					TraceResult tr;
					UTIL_TraceLine( vecFrom, vecFrom + pMine->m_vecDir * ( k == 3 ? TARGET_UP_BEAM : 8192.0f ), ignore_monsters, pMine->edict(), &tr );
					vecTo = tr.vecEndPos;
				}
				vecFrom.CopyToArray( pOut[n] );
				vecTo.CopyToArray( pOut[n] + 3 );
				pOut[n][6] = k == 3 ? TARGET_RANGE : 0.0f;
			}
		}
	}
	return n;
}

#endif
