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
#include "core/player.h"
#include "core/skill.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "rcr/satchel/numbers.h"
#include "rcr/satchel/sv_satchel.h"
#include "rcr/satchel/sv_common.h"
#include "rcr/satchel/sv_cult.h"
#include "systems/rcbot_loader.h"

LINK_ENTITY_TO_CLASS( monster_satchel, CSatchelCharge );

enum
{
	LURE_MEDKIT,
	LURE_BATTERY,
	LURE_AMMO_AR,
	LURE_AMMO_357,
	LURE_AMMO_SHELLS,
	LURE_WEAPONBOX,
	LURE_KINDS
};

static const char *const s_apszLure[LURE_KINDS] = {
	"models/w_medkit.mdl", "models/w_battery.mdl", "models/w_9mmARclip.mdl",
	"models/w_357ammobox.mdl", "models/w_shotbox.mdl", "models/w_weaponbox.mdl" };

void CSatchelCharge::Precache( void )
{
	for ( const char *pszModel : s_apszLure )
		PRECACHE_MODEL( (char *)pszModel );
	PRECACHE_SOUND( "weapons/g_bounce1.wav" );
}

void CSatchelCharge::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_TOSS;
	pev->solid    = SOLID_TRIGGER;

	SET_MODEL( ENT( pev ), s_apszLure[LURE_MEDKIT] );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 16 ) );
	UTIL_SetOrigin( pev, pev->origin );

	m_flBorn    = gpGlobals->time;
	m_flWeaken  = 0;
	m_bFromStash = false;
	pev->dmg    = gSkillData.plrDmgSatchel;

	SetTouch( &CSatchelCharge::LureTouch );
	SetThink( &CSatchelCharge::LureThink );
	pev->nextthink = gpGlobals->time + 0.05;
}

void CSatchelCharge::SetKind( int iKind, float flDamage )
{
	SET_MODEL( ENT( pev ), s_apszLure[iKind] );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 16 ) );
	pev->dmg = flDamage;
}

void CSatchelCharge::LureTouch( CBaseEntity *pOther )
{
	if ( gpGlobals->time < m_flBorn + LURE_ARM_TIME )
		return;
	if ( !pOther->IsPlayer() || !pOther->IsAlive() || !pev->owner )
		return;
	if ( !Satchel_IsEnemy( CBaseEntity::Instance( pev->owner ), pOther ) )
		return;
	Explode();
}

void CSatchelCharge::LureThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05;

	CBasePlayer *pOwner = Satchel_LivingPlayer( pev->owner );
	if ( !pOwner || !IsInWorld() )
	{
		Deactivate();
		return;
	}


	if ( pev->flags & FL_ONGROUND )
	{
		pev->velocity  = g_vecZero;
		pev->avelocity = g_vecZero;
		pev->angles.x = pev->angles.z = 0;
	}
}

void CSatchelCharge::Explode( void )
{
	SetTouch( NULL );
	SetThink( NULL );
	pev->solid = SOLID_NOT;

	const Vector vecAt = pev->origin + Vector( 0, 0, 12 );
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	WRITE_SHORT( g_sModelIndexFireball );
	WRITE_BYTE( pev->dmg >= 100 ? 30 : 20 );
	WRITE_BYTE( 15 );
	WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();

	entvars_t *pevOwner = pev->owner ? VARS( pev->owner ) : pev;
	pev->origin         = vecAt;
	::RadiusDamage( vecAt, pev, pevOwner, pev->dmg * ( 1.0f - m_flWeaken ), pev->dmg * 2.5f, CLASS_NONE, DMG_BLAST );
	UTIL_Remove( this );
}

void CSatchelCharge::Deactivate( void )
{
	pev->solid = SOLID_NOT;
	SetTouch( NULL );
	SetThink( NULL );
	UTIL_Remove( this );
}

static void LimitLures( CBasePlayer *pOwner, int iNew )
{
	for ( ;; )
	{
		CSatchelCharge *pOldest = NULL;
		int count               = 0;
		CBaseEntity *pEnt       = NULL;
		while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, "monster_satchel" ) ) != NULL )
		{
			CSatchelCharge *pLure = (CSatchelCharge *)pEnt;
			if ( pLure->pev->owner != pOwner->edict() || pLure->pev->solid == SOLID_NOT )
				continue;
			count++;
			if ( !pOldest || pLure->m_flBorn < pOldest->m_flBorn )
				pOldest = pLure;
		}
		if ( !pOldest || count + iNew <= LURE_MAX )
			return;
		pOldest->Deactivate();
	}
}

static CSatchelCharge *CreateLure( entvars_t *pevOwner, const Vector &vecSrc, const Vector &vecVelocity )
{
	CSatchelCharge *pLure = (CSatchelCharge *)CBaseEntity::Create( "monster_satchel", vecSrc, g_vecZero, ENT( pevOwner ) );
	if ( pLure )
	{
		pLure->pev->velocity    = vecVelocity;
		pLure->pev->avelocity.y = 400;
	}
	return pLure;
}

void Satchel_ThrowMedkit( CBasePlayer *pOwner )
{
	const Vector vecVelocity = gpGlobals->v_forward * 320 + pOwner->pev->velocity;
	LimitLures( pOwner, 1 );
	CSatchelCharge *pLure = CreateLure( pOwner->pev, pOwner->pev->origin, vecVelocity );
	if ( pLure )
		pLure->SetKind( LURE_WEAPONBOX, gSkillData.plrDmgSatchel );
}

class CLureCrab : public CBaseAnimating
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT RunThink( void );
	void SetWeaken( float flWeaken ) { m_flWeaken = flWeaken; }
	void Launch( const Vector &vecVelocity )
	{
		m_vecFly = vecVelocity;
		m_bInAir = true;
	}
	bool Move( const Vector &goal );
	void EscapeWall( void );

  private:
	SatchelSteer m_Steer;
	Vector m_vecGoal;
	Vector m_vecLastLure;
	Vector m_vecCheck;
	float m_flEnd;
	float m_flFall;
	float m_flNextLure;
	float m_flNextGoal;
	float m_flNextCheck;
	float m_flWeaken;
	int m_iPlaced;
	int m_iPoint;
	int m_iPrevious;
	int m_iPointFlags;
	float m_flEscapeUntil;
	float m_flAvoidUntil;
	int m_iFailedPoint;
	bool m_bInAir;
	Vector m_vecFly;
};

LINK_ENTITY_TO_CLASS( monster_rcr_lurecrab, CLureCrab );

void CLureCrab::Precache( void )
{
	PRECACHE_MODEL( "models/rcr_crab.mdl" );
}

void CLureCrab::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_NOCLIP;
	pev->solid = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	SET_MODEL( ENT( pev ), "models/rcr_crab.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );
	UTIL_SetOrigin( pev, pev->origin );
	const int iRun = LookupActivity( ACT_RUN );
	if ( iRun >= 0 )
		pev->sequence = iRun;
	ResetSequenceInfo();
	m_iPoint = -1;
	m_iPrevious = -1;
	m_iFailedPoint = -1;
	m_flEnd = gpGlobals->time + LURE_CRAB_LIFE;
	m_flNextLure = gpGlobals->time + LURE_CRAB_INTERVAL;
	SetThink( &CLureCrab::RunThink );
	pev->nextthink = gpGlobals->time + 0.05f;
}

bool CLureCrab::Move( const Vector &goal )
{
	Vector groundGoal = goal;
	groundGoal.z = pev->origin.z;
	return Satchel_Crawl( this, groundGoal, CRAB_SPEED, 0.05f, &m_flFall, CRAB_LEDGE );
}

void CLureCrab::EscapeWall( void )
{
	Vector away = pev->origin - m_vecGoal;
	away.z = 0;
	const float length = away.Length2D();
	if ( length > 1 )
		away = away * ( 1.0f / length );
	else
		away = Vector( 1, 0, 0 );
	const float base = atan2( away.y, away.x );
	float best = -1.0f;
	Vector bestDir = away;
	const Vector from = pev->origin + Vector( 0, 0, 18 );
	for ( int i = 0; i < 16; ++i )
	{
		const float angle = base + i * ( 2 * M_PI / 16 );
		const Vector dir( cos( angle ), sin( angle ), 0 );
		TraceResult tr;
		UTIL_TraceHull( from, from + dir * 160, ignore_monsters, head_hull, edict(), &tr );
		if ( tr.fStartSolid || tr.fAllSolid )
			continue;
		const float score = tr.flFraction * 160 + ( dir.x * away.x + dir.y * away.y ) * 24;
		if ( score > best )
		{
			best = score;
			bestDir = dir;
		}
	}
	if ( m_iPoint >= 0 )
	{
		m_iFailedPoint = m_iPoint;
		m_flAvoidUntil = gpGlobals->time + 6.0f;
	}
	m_iPoint = -1;
	m_iPrevious = -1;
	m_iPointFlags = 0;
	m_vecGoal = pev->origin + bestDir * 200;
	m_flEscapeUntil = gpGlobals->time + 1.5f;
}

void CLureCrab::RunThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05f;
	StudioFrameAdvance();
	CBasePlayer *pOwner = Satchel_LivingPlayer( pev->owner );
	if ( !pOwner || gpGlobals->time >= m_flEnd || !IsInWorld() )
	{
		UTIL_Remove( this );
		return;
	}

	if ( m_bInAir )
	{
		if ( !Satchel_Fly( this, m_vecFly, 0.05f ) )
		{
			m_bInAir      = false;
			m_flFall      = 0;
			m_flNextCheck = 0;
		}
		return;
	}

	const bool bReached = m_iPoint >= 0 && ( m_vecGoal - pev->origin ).Length2D() < 36 &&
	                      fabs( m_vecGoal.z - pev->origin.z ) < 60;
	const bool bEscaping = gpGlobals->time < m_flEscapeUntil;
	if ( !bEscaping && ( m_iPoint < 0 || bReached ) )
	{
		float out[3];
		const int iAvoid = m_iPoint < 0 && gpGlobals->time < m_flAvoidUntil ? m_iFailedPoint : m_iPrevious;
		const int iNext = Rcbot_RoamPoint( &pev->origin.x, m_iPoint, iAvoid, out, &m_iPointFlags );
		if ( iNext >= 0 )
		{
			m_iPrevious = m_iPoint;
			m_iPoint = iNext;
			m_vecGoal = Vector( out[0], out[1], out[2] - 36 );
		}
		else
		{
			m_iPoint = -1;
			m_iPointFlags = 0;
			if ( gpGlobals->time >= m_flNextGoal )
			{
				const float angle = RANDOM_FLOAT( 0, 2 * M_PI );
				m_vecGoal = pev->origin + Vector( cos( angle ) * 700, sin( angle ) * 700, 0 );
				m_flNextGoal = gpGlobals->time + 2.5f;
			}
		}
	}
	const Vector vecRun = ( m_iPoint >= 0 || bEscaping ) ? m_vecGoal : Satchel_Round( this, m_vecGoal, &m_Steer );
	Move( vecRun );
	if ( gpGlobals->time >= m_flNextCheck )
	{
		if ( m_flNextCheck != 0 && ( pev->origin - m_vecCheck ).Length2D() < 40 )
			EscapeWall();
		m_vecCheck = pev->origin;
		m_flNextCheck = gpGlobals->time + 1.5f;
	}

	bool bFarFromLures = true;
	CBaseEntity *pExisting = NULL;
	while ( ( pExisting = UTIL_FindEntityByClassname( pExisting, "monster_satchel" ) ) != NULL )
	{
		CSatchelCharge *pLure = (CSatchelCharge *)pExisting;
		if ( pLure->pev->owner == pOwner->edict() && pLure->m_bFromStash &&
		     pLure->pev->solid != SOLID_NOT &&
		     ( pLure->pev->origin - pev->origin ).Length2D() < LURE_CRAB_SPACING )
		{
			bFarFromLures = false;
			break;
		}
	}
	if ( m_iPlaced < LURE_CRAB_COUNT && gpGlobals->time >= m_flNextLure && m_flFall == 0 &&
	     bFarFromLures && ( m_iPlaced == 0 || ( pev->origin - m_vecLastLure ).Length2D() >= LURE_CRAB_SPACING ) )
	{
		CSatchelCharge *pLure = CreateLure( pOwner->pev, pev->origin + Vector( 0, 0, 4 ), g_vecZero );
		if ( pLure )
		{
			LimitLures( pOwner, 0 );
			pLure->SetKind( LURE_WEAPONBOX, LURE_DMG_STASH );
			pLure->m_flWeaken = m_flWeaken;
			pLure->m_bFromStash = true;
			pLure->pev->avelocity = g_vecZero;
			m_vecLastLure = pev->origin;
			m_iPlaced++;
			m_flNextLure = gpGlobals->time + LURE_CRAB_INTERVAL;
		}
	}
}

int Satchel_ThrowStash( CBasePlayer *pOwner, float flWeaken )
{
	UTIL_MakeVectors( pOwner->pev->v_angle );
	TraceResult tr;
	UTIL_TraceHull( pOwner->pev->origin, pOwner->pev->origin + gpGlobals->v_forward * 48,
	                ignore_monsters, head_hull, pOwner->edict(), &tr );
	const Vector vecSrc = tr.vecEndPos - Vector( 0, 0, 12 );
	CLureCrab *pCrab = (CLureCrab *)CBaseEntity::Create( "monster_rcr_lurecrab", vecSrc,
	                                                    Vector( 0, pOwner->pev->v_angle.y, 0 ), pOwner->edict() );
	if ( !pCrab )
		return FALSE;
	pCrab->SetWeaken( flWeaken );
	pCrab->Launch( Satchel_CrabThrow( pOwner ) );
	return TRUE;
}

bool Satchel_IsOwnLure( edict_t *pEnt, edict_t *pHost )
{
	return pEnt->v.owner == pHost && FClassnameIs( &pEnt->v, "monster_satchel" );
}

const char *Satchel_KillName( entvars_t *pevInflictor )
{
	if ( !pevInflictor || !FClassnameIs( pevInflictor, "monster_satchel" ) )
		return NULL;
	CSatchelCharge *pLure = (CSatchelCharge *)CBaseEntity::Instance( pevInflictor );
	return pLure && pLure->m_bFromStash ? "satchel_lure" : "satchel_medkit";
}

void DeactivateSatchels( CBasePlayer *pOwner )
{
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, "monster_satchel" ) ) != NULL )
	{
		if ( pEnt->pev->owner == pOwner->edict() )
			( (CSatchelCharge *)pEnt )->Deactivate();
	}
}

#endif
