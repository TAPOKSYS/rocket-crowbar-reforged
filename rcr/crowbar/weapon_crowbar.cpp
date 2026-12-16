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

#include "rcr/testmode/sv_testmode.h"
#include "rcr/difficulty/ammo.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/crowbar/weapon_crowbar.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#else
int HUD_HasPowerUp( void );
#endif
#include "gameplay/gamerules.h"
#ifndef CLIENT_DLL
#include "weapons/projectile_grenade.h"
#include "rcr/crowbar/crowbar_homing.h"

extern int gmsgCbarTrail;
#endif

#define CROWBAR_BODYHIT_VOLUME 128
#define CROWBAR_WALLHIT_VOLUME 512

#define CROWBAR_ROCKET_REFIRE         0.75f
#define CROWBAR_ROCKET_PRIMARY_REFIRE 0.25f
#define CROWBAR_POWER_REFIRE          0.25f
#define CROWBAR_ROCKET_ENERGY         8
#define CROWBAR_WAVE_ENERGY           10
#define CROWBAR_ROCKET_MAXLIFE        60.0f
#define CROWBAR_ROCKET_DAMAGE         90.0f
#define CROWBAR_ROCKET_MINSPEED       400.0f
#define CROWBAR_ROCKET_MAXSPEED       600.0f
#define CROWBAR_ROCKET_MINDIRTIME     0.1f
#define CROWBAR_ROCKET_MAXDIRTIME     0.2f
#define CROWBAR_ROCKET_SPREAD         0.6f
#define CROWBAR_ROCKET_SPEEDVARIANCE  50.0f

#define CROWBAR_HOMING_CONE     0.8f
#define CROWBAR_HOMING_TURNRATE 120.0f
#define CROWBAR_HOMING_THINK    0.05f

#define CROWBAR_WAVE_REFIRE 0.25f
#define CROWBAR_WAVE_RADIUS 250.0f
#define CROWBAR_WAVE_DAMAGE 40.0f
#define CROWBAR_WAVE_PUSH   500.0f
#define CROWBAR_WAVE_LIFT   300.0f

#ifndef CLIENT_DLL
static int s_iWaveSprite;
static BOOL s_bWaveHurts;

class CCrowbarRocket : public CGrenade
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT FlyThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );

	EHANDLE m_hTarget;
	float m_flSpeed;
	float m_flDieTime;
	BOOL m_bPowered;
};

LINK_ENTITY_TO_CLASS( crowbar_rocket, CCrowbarRocket );

void CCrowbarRocket::Precache( void )
{
	PRECACHE_MODEL( "models/rpgrocket.mdl" );
	PRECACHE_MODEL( "sprites/smoke.spr" );
	PRECACHE_SOUND( "weapons/rocket1.wav" );
}

void CCrowbarRocket::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_FLY;
	pev->solid    = SOLID_BBOX;

	SET_MODEL( ENT( pev ), "models/rpgrocket.mdl" );
	UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
	UTIL_SetOrigin( pev, pev->origin );

	pev->classname = MAKE_STRING( "crowbar_rocket" );
	pev->effects |= EF_LIGHT;
	pev->dmg    = CROWBAR_ROCKET_DAMAGE;
	m_flSpeed   = RANDOM_FLOAT( CROWBAR_ROCKET_MINSPEED, CROWBAR_ROCKET_MAXSPEED );
	m_flDieTime = gpGlobals->time + CROWBAR_ROCKET_MAXLIFE;

	SetThink( &CCrowbarRocket::FlyThink );
	SetTouch( &CCrowbarRocket::HitTouch );
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( CROWBAR_ROCKET_MINDIRTIME, CROWBAR_ROCKET_MAXDIRTIME );

	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav", 0.7, ATTN_NORM );

	MESSAGE_BEGIN( MSG_BROADCAST, gmsgCbarTrail );
	WRITE_SHORT( entindex() );
	MESSAGE_END();
}

void CCrowbarRocket::FlyThink( void )
{
	if ( m_flDieTime < gpGlobals->time || !IsInWorld() )
	{
		SetTouch( NULL );
		HitTouch( CBaseEntity::Instance( INDEXENT( 0 ) ) );
		return;
	}

	Vector vecDir = pev->velocity.Normalize();
	CBaseEntity *pTarget = m_hTarget;

	if ( pTarget && !pTarget->IsAlive() )
	{
		m_hTarget = NULL;
		pTarget   = NULL;
	}

	if ( pTarget )
	{
		pev->nextthink = gpGlobals->time + CROWBAR_HOMING_THINK;

		if ( !FVisible( pTarget ) )
			return;

		Vector vecWant = ( pTarget->Center() - pev->origin ).Normalize();
		float cur[3]   = { vecDir.x, vecDir.y, vecDir.z };
		float want[3]  = { vecWant.x, vecWant.y, vecWant.z };
		float out[3];
		CrowbarHomingTurn( cur, want, CROWBAR_HOMING_TURNRATE * CROWBAR_HOMING_THINK * ( M_PI / 180.0f ), out );

		pev->velocity = Vector( out[0], out[1], out[2] ) * m_flSpeed;
		pev->angles   = UTIL_VecToAngles( pev->velocity );
		return;
	}

	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( CROWBAR_ROCKET_MINDIRTIME, CROWBAR_ROCKET_MAXDIRTIME );

	UTIL_MakeAimVectors( UTIL_VecToAngles( vecDir ) );
	float x, y;
	do
	{
		x = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
		y = RANDOM_FLOAT( -0.5, 0.5 ) + RANDOM_FLOAT( -0.5, 0.5 );
	} while ( x * x + y * y > 1 );

	Vector vecNew = ( gpGlobals->v_forward + gpGlobals->v_right * ( x * CROWBAR_ROCKET_SPREAD ) +
	                  gpGlobals->v_up * ( y * CROWBAR_ROCKET_SPREAD ) )
	                    .Normalize();

	pev->velocity = vecNew * ( m_flSpeed + RANDOM_FLOAT( -CROWBAR_ROCKET_SPEEDVARIANCE, CROWBAR_ROCKET_SPEEDVARIANCE ) );
	pev->angles   = UTIL_VecToAngles( pev->velocity );
}

void CCrowbarRocket::HitTouch( CBaseEntity *pOther )
{
	STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
	ExplodeTouch( pOther );
}

const char *Crowbar_KillName( entvars_t *pevInflictor, entvars_t *pevKiller )
{
	if ( !pevInflictor )
		return NULL;
	if ( FClassnameIs( pevInflictor, "crowbar_rocket" ) )
	{
		CCrowbarRocket *pRocket = (CCrowbarRocket *)CBaseEntity::Instance( pevInflictor );
		return ( pRocket && pRocket->m_bPowered ) ? "crowbar_rocket" : "crowbar";
	}
	if ( s_bWaveHurts && pevInflictor == pevKiller )
		return "crowbar_wave";
	return NULL;
}

static CBaseEntity *CrowbarPickTarget( CBasePlayer *pShooter, const Vector &vecSrc, const Vector &vecAim )
{
	CBaseEntity *pBest = NULL;
	float flBestDot    = CROWBAR_HOMING_CONE;
	edict_t *pEdict    = INDEXENT( 1 );

	for ( int i = 1; i < gpGlobals->maxEntities; i++, pEdict++ )
	{
		if ( pEdict->free || !( pEdict->v.flags & ( FL_CLIENT | FL_MONSTER ) ) )
			continue;

		CBaseEntity *pEntity = CBaseEntity::Instance( pEdict );
		if ( !pEntity || pEntity == pShooter || !pEntity->IsAlive() || pEntity->pev->takedamage == DAMAGE_NO )
			continue;
		if ( pEntity->pev->effects & EF_NODRAW )
			continue;
		if ( g_pGameRules->PlayerRelationship( pShooter, pEntity ) == GR_TEAMMATE )
			continue;

		float flDot = DotProduct( ( pEntity->Center() - vecSrc ).Normalize(), vecAim );
		if ( flDot > flBestDot && pShooter->FVisible( pEntity ) )
		{
			flBestDot = flDot;
			pBest     = pEntity;
		}
	}
	return pBest;
}
#endif

LINK_ENTITY_TO_CLASS( weapon_crowbar, CCrowbar );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_crowbar, 200 );
#endif

#define CROWBAR_NO_IDLE 600.0f

enum gauss_e
{
	CROWBAR_IDLE = 0,
	CROWBAR_DRAW,
	CROWBAR_HOLSTER,
	CROWBAR_ATTACK1HIT,
	CROWBAR_ATTACK1MISS,
	CROWBAR_ATTACK2MISS,
	CROWBAR_ATTACK2HIT,
	CROWBAR_ATTACK3MISS,
	CROWBAR_ATTACK3HIT
};

void CCrowbar::Spawn()
{
	Precache();
	m_iId      = WEAPON_CROWBAR;
	m_flNextWave = 0;
	SET_MODEL( ENT( pev ), "models/w_crowbar.mdl" );
	m_iClip = -1;

	FallInit();
}

void CCrowbar::Precache( void )
{
	PRECACHE_MODEL( "models/v_crowbar.mdl" );
	PRECACHE_MODEL( "models/w_crowbar.mdl" );
	PRECACHE_MODEL( "models/p_crowbar.mdl" );
	PRECACHE_SOUND( "weapons/cbar_hit1.wav" );
	PRECACHE_SOUND( "weapons/cbar_hit2.wav" );
	PRECACHE_SOUND( "weapons/cbar_hitbod1.wav" );
	PRECACHE_SOUND( "weapons/cbar_hitbod2.wav" );
	PRECACHE_SOUND( "weapons/cbar_hitbod3.wav" );
	PRECACHE_SOUND( "weapons/cbar_miss1.wav" );

	m_usCrowbar = PRECACHE_EVENT( 1, "events/crowbar.sc" );

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "crowbar_rocket" );
	s_iWaveSprite = PRECACHE_MODEL( "sprites/shockwave.spr" );
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
#endif
}

int CCrowbar::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 0;
	p->iPosition = 0;
	p->iId       = WEAPON_CROWBAR;
	p->iWeight   = CROWBAR_WEIGHT;
	return 1;
}

BOOL CCrowbar::Deploy()
{
	return DefaultDeploy( "models/v_crowbar.mdl", "models/p_crowbar.mdl", CROWBAR_DRAW, "crowbar" );
}

void CCrowbar::WeaponIdle()
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;
	SendWeaponAnim( CROWBAR_IDLE );
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + CROWBAR_NO_IDLE;
}

void CCrowbar::Holster( int skiplocal  )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( CROWBAR_HOLSTER );
}

void FindHullIntersection( const Vector &vecSrc, TraceResult &tr, float *mins, float *maxs, edict_t *pEntity )
{
	int i, j, k;
	float distance;
	float *minmaxs[2] = { mins, maxs };
	TraceResult tmpTrace;
	Vector vecHullEnd = tr.vecEndPos;
	Vector vecEnd;

	distance = 1e6f;

	vecHullEnd = vecSrc + ( ( vecHullEnd - vecSrc ) * 2 );
	UTIL_TraceLine( vecSrc, vecHullEnd, dont_ignore_monsters, pEntity, &tmpTrace );
	if ( tmpTrace.flFraction < 1.0 )
	{
		tr = tmpTrace;
		return;
	}

	for ( i = 0; i < 2; i++ )
	{
		for ( j = 0; j < 2; j++ )
		{
			for ( k = 0; k < 2; k++ )
			{
				vecEnd.x = vecHullEnd.x + minmaxs[i][0];
				vecEnd.y = vecHullEnd.y + minmaxs[j][1];
				vecEnd.z = vecHullEnd.z + minmaxs[k][2];

				UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, pEntity, &tmpTrace );
				if ( tmpTrace.flFraction < 1.0 )
				{
					float thisDistance = ( tmpTrace.vecEndPos - vecSrc ).Length();
					if ( thisDistance < distance )
					{
						tr       = tmpTrace;
						distance = thisDistance;
					}
				}
			}
		}
	}
}

void CCrowbar::PrimaryAttack()
{
	if ( !Swing( 1 ) )
	{
		SetThink( &CCrowbar::SwingAgain );
		pev->nextthink = gpGlobals->time + 0.1;
	}
}

void CCrowbar::SecondaryAttack()
{
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + CROWBAR_NO_IDLE;
	m_flNextPrimaryAttack   = UTIL_WeaponTimeBase() + CROWBAR_ROCKET_PRIMARY_REFIRE;
#ifdef CLIENT_DLL
	const BOOL bPowerUp = HUD_HasPowerUp() != 0;
#else
	const BOOL bPowerUp = m_pPlayer->m_bPowerUp;
#endif
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + ( bPowerUp ? CROWBAR_POWER_REFIRE : CROWBAR_ROCKET_REFIRE * Difficulty_CostScale() );

	PLAYBACK_EVENT_FULL( FEV_NOTHOST, m_pPlayer->edict(), m_usCrowbar, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, 0, 0, 0, 0.0, 0, 0.0 );
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

#ifndef CLIENT_DLL
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecAim = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecAngles( -m_pPlayer->pev->v_angle.x, m_pPlayer->pev->v_angle.y, 0 );

	PowerUpAttack attack( m_pPlayer, CROWBAR_ROCKET_ENERGY );
	CCrowbarRocket *pRocket = (CCrowbarRocket *)CBaseEntity::Create( "crowbar_rocket", vecSrc, vecAngles, m_pPlayer->edict() );
	if ( !pRocket )
		return;
	pRocket->pev->velocity = vecAim * pRocket->m_flSpeed;

	if ( m_pPlayer->m_bPowerUp )
	{
		pRocket->m_bPowered = TRUE;
		pRocket->m_hTarget = CrowbarPickTarget( m_pPlayer, vecSrc, vecAim );
		if ( (CBaseEntity *)pRocket->m_hTarget )
			pRocket->pev->nextthink = gpGlobals->time + CROWBAR_HOMING_THINK;
	}
#endif
}

void CCrowbar::PowerWave( void )
{
#ifndef CLIENT_DLL
	m_flNextWave = gpGlobals->time + CROWBAR_WAVE_REFIRE;

	Vector vecCenter = m_pPlayer->pev->origin;
	float flFloor    = m_pPlayer->pev->absmin.z + 8;

	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/mortarhit.wav", 1, ATTN_NORM );
	UTIL_ScreenShake( vecCenter, 8.0, 100.0, 0.6, CROWBAR_WAVE_RADIUS * 2 );

	for ( int i = 1; i <= 2; i++ )
	{
		MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecCenter );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( vecCenter.x );
		WRITE_COORD( vecCenter.y );
		WRITE_COORD( flFloor );
		WRITE_COORD( vecCenter.x );
		WRITE_COORD( vecCenter.y );
		WRITE_COORD( flFloor + CROWBAR_WAVE_RADIUS / i / 0.2 );
		WRITE_SHORT( s_iWaveSprite );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 3 );
		WRITE_BYTE( 24 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 120 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 0 );
		MESSAGE_END();
	}

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, CROWBAR_WAVE_RADIUS ) ) != NULL )
	{
		if ( pEntity == m_pPlayer || pEntity->pev->takedamage == DAMAGE_NO ||
		     ( pEntity->pev->effects & EF_NODRAW ) || TestMode_BlocksEffects( pEntity ) )
			continue;
		if ( g_pGameRules->PlayerRelationship( m_pPlayer, pEntity ) == GR_TEAMMATE )
			continue;
		if ( !m_pPlayer->FVisible( pEntity ) )
			continue;

		Vector vecAway = pEntity->Center() - vecCenter;
		float flScale  = 1.0f - 0.5f * min( vecAway.Length() / CROWBAR_WAVE_RADIUS, 1.0f );
		BOOL bBody     = ( pEntity->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) != 0;

		s_bWaveHurts = TRUE;
		pEntity->TakeDamage( m_pPlayer->pev, m_pPlayer->pev, CROWBAR_WAVE_DAMAGE * flScale, DMG_CLUB );
		s_bWaveHurts = FALSE;

		if ( bBody )
		{
			vecAway.z = 0;
			pEntity->pev->flags &= ~FL_ONGROUND;
			pEntity->pev->origin.z += 1;
			pEntity->pev->velocity = pEntity->pev->velocity + vecAway.Normalize() * ( CROWBAR_WAVE_PUSH * flScale );
			pEntity->pev->velocity.z += CROWBAR_WAVE_LIFT * flScale;
		}
	}
#endif
}

void CCrowbar::Smack()
{
	DecalGunshot( &m_trHit, BULLET_PLAYER_CROWBAR );
}

void CCrowbar::SwingAgain( void )
{
	Swing( 0 );
}

int CCrowbar::Swing( int fFirst )
{
	int fDidHit = FALSE;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + CROWBAR_NO_IDLE;

	TraceResult tr;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecEnd = vecSrc + gpGlobals->v_forward * 32;

	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );

#ifndef CLIENT_DLL
	if ( tr.flFraction >= 1.0 )
	{
		UTIL_TraceHull( vecSrc, vecEnd, dont_ignore_monsters, head_hull, ENT( m_pPlayer->pev ), &tr );
		if ( tr.flFraction < 1.0 )
		{
			CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
			if ( !pHit || pHit->IsBSPModel() )
				FindHullIntersection( vecSrc, tr, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX, m_pPlayer->edict() );
			vecEnd = tr.vecEndPos;
		}
	}
#endif

	if ( fFirst )
	{
		PLAYBACK_EVENT_FULL( FEV_NOTHOST, m_pPlayer->edict(), m_usCrowbar, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, 0, 0, 0, 0.0, 0, 0.0 );
	}

	if ( tr.flFraction >= 1.0 )
	{
		if ( fFirst )
		{
			m_flNextPrimaryAttack = GetNextAttackDelay( 0.25 );

			m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
		}
	}
	else
	{
		switch ( ( ( m_iSwing++ ) % 2 ) + 1 )
		{
		case 0:
			SendWeaponAnim( CROWBAR_ATTACK1HIT );
			break;
		case 1:
			SendWeaponAnim( CROWBAR_ATTACK2HIT );
			break;
		case 2:
			SendWeaponAnim( CROWBAR_ATTACK3HIT );
			break;
		}

		m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

#ifndef CLIENT_DLL

		fDidHit              = TRUE;
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

		ClearMultiDamage();

		if ( ( m_flNextPrimaryAttack + 1.0f <= UTIL_WeaponTimeBase() ) || g_pGameRules->IsMultiplayer() )
		{
			pEntity->TraceAttack( m_pPlayer->pev, gSkillData.plrDmgCrowbar, gpGlobals->v_forward, &tr, DMG_CLUB );
		}
		else
		{
			pEntity->TraceAttack( m_pPlayer->pev, gSkillData.plrDmgCrowbar / 2, gpGlobals->v_forward, &tr, DMG_CLUB );
		}
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );

		if ( m_pPlayer->m_bPowerUp && m_flNextWave <= gpGlobals->time )
		{
			PowerUpAttack attack( m_pPlayer, CROWBAR_WAVE_ENERGY );
			PowerWave();
		}

		float flVol   = 1.0;
		int fHitWorld = TRUE;

		if ( pEntity )
		{
			if ( pEntity->Classify() != CLASS_NONE && pEntity->Classify() != CLASS_MACHINE )
			{
				switch ( RANDOM_LONG( 0, 2 ) )
				{
				case 0:
					EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/cbar_hitbod1.wav", 1, ATTN_NORM );
					break;
				case 1:
					EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/cbar_hitbod2.wav", 1, ATTN_NORM );
					break;
				case 2:
					EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/cbar_hitbod3.wav", 1, ATTN_NORM );
					break;
				}
				m_pPlayer->m_iWeaponVolume = CROWBAR_BODYHIT_VOLUME;
				if ( !pEntity->IsAlive() )
				{
					if ( g_pGameRules && g_pGameRules->FFixMeleeCorpseAttackDelay() )
					{
						flVol     = 0.1;
						fHitWorld = FALSE;
					}
					else
					{
						return TRUE;
					}
				}
				else
					flVol = 0.1;

				fHitWorld = FALSE;
			}
		}


		if ( fHitWorld )
		{
			float fvolbar = TEXTURETYPE_PlaySound( &tr, vecSrc, vecSrc + ( vecEnd - vecSrc ) * 2, BULLET_PLAYER_CROWBAR );

			if ( g_pGameRules->IsMultiplayer() )
			{

				fvolbar = 1;
			}

			switch ( RANDOM_LONG( 0, 1 ) )
			{
			case 0:
				EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/cbar_hit1.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			case 1:
				EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/cbar_hit2.wav", fvolbar, ATTN_NORM, 0, 98 + RANDOM_LONG( 0, 3 ) );
				break;
			}

			m_trHit = tr;
		}

		m_pPlayer->m_iWeaponVolume = flVol * CROWBAR_WALLHIT_VOLUME;
#endif
		m_flNextPrimaryAttack = GetNextAttackDelay( 0.125 );

		SetThink( &CCrowbar::Smack );
		pev->nextthink = gpGlobals->time + 0.1;
	}
	return fDidHit;
}
