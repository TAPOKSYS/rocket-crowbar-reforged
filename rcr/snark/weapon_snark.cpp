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

#include "rcr/difficulty/ammo.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/snark/sv_snark.h"
#include "rcr/snark/weapon_snark.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "ai/soundent.h"
#include "gameplay/gamerules.h"

enum squeak_e
{
	SQUEAK_IDLE1 = 0,
	SQUEAK_FIDGETFIT,
	SQUEAK_FIDGETNIP,
	SQUEAK_DOWN,
	SQUEAK_UP,
	SQUEAK_THROW
};

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#endif

#define SNARK_COST_LASER    1
#define SNARK_COST_KAMIKAZE 2
#define SNARK_COST_SWARM    5
#define SNARK_COST_CHAIN    5

LINK_ENTITY_TO_CLASS( weapon_snark, CSqueak );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_snark, 1300 );
#endif

void CSqueak::Spawn()
{
	Precache();
	m_iId = WEAPON_SNARK;
	SET_MODEL( ENT( pev ), "models/w_sqknest.mdl" );

	FallInit();

	m_iDefaultAmmo = SNARK_DEFAULT_GIVE;

	pev->sequence  = 1;
	pev->animtime  = gpGlobals->time;
	pev->framerate = 1.0;
}

void CSqueak::Precache( void )
{
	PRECACHE_MODEL( "models/w_sqknest.mdl" );
	PRECACHE_MODEL( "models/v_squeak.mdl" );
	PRECACHE_MODEL( "models/p_squeak.mdl" );
	PRECACHE_SOUND( "squeek/sqk_hunt2.wav" );
	PRECACHE_SOUND( "squeek/sqk_hunt3.wav" );
	UTIL_PrecacheOther( "monster_snark" );

	m_usSnarkFire = PRECACHE_EVENT( 1, "events/snarkfire.sc" );
}

int CSqueak::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "Snarks";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "Snarks", SNARK_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 4;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_SNARK;
	p->iWeight     = SNARK_WEIGHT;
	p->iFlags      = ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;

	return 1;
}

BOOL CSqueak::Deploy()
{
	float flRndSound = RANDOM_FLOAT( 0, 1 );

	if ( flRndSound <= 0.5 )
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt2.wav", 1, ATTN_NORM, 0, 100 );
	else
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt3.wav", 1, ATTN_NORM, 0, 100 );

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;

	return DefaultDeploy( "models/v_squeak.mdl", "models/p_squeak.mdl", SQUEAK_UP, "squeak" );
}

void CSqueak::Holster( int skiplocal  )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;

	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->pev->weapons &= ~( 1 << WEAPON_SNARK );
		SetThink( &CSqueak::DestroyItem );
		pev->nextthink = gpGlobals->time + 0.1;
		return;
	}

	SendWeaponAnim( SQUEAK_DOWN );
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "common/null.wav", 1.0, ATTN_NORM );
}

extern "C" void AngleVectors( const float *angles, float *forward, float *right, float *up );

BOOL CSqueak::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

void CSqueak::PrimaryAttack()
{
	if ( HasPowerUp() )
		Throw( SNARK_SWARM, SNARK_COST_SWARM, 0.5f );
	else
		Throw( SNARK_LASER, SNARK_COST_LASER, 0.3f );
}

void CSqueak::SecondaryAttack( void )
{
	if ( HasPowerUp() )
		Throw( SNARK_CHAIN, SNARK_COST_CHAIN, 0.5f );
	else
		Throw( SNARK_KAMIKAZE, SNARK_COST_KAMIKAZE, 0.8f );
}

void CSqueak::Throw( int iType, int iCost, float flDelay )
{
	const int iSpent = min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iCost );
	if ( iSpent <= 0 )
	{
		m_flNextPrimaryAttack   = GetNextAttackDelay( 0.3 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
	}
	else
	{
		vec3_t forward, right, up;
		vec3_t vEntityForward = m_pPlayer->pev->v_angle;
		vEntityForward[0]     = 0;
		AngleVectors( vEntityForward, forward, right, up );
		vEntityForward = forward;

		AngleVectors( m_pPlayer->pev->v_angle, forward, right, up );
		TraceResult tr;
		Vector trace_origin;

		float flAimDownFraction = m_pPlayer->pev->v_angle[0] > 0 ? m_pPlayer->pev->v_angle[0] / 90.f : 0;
		trace_origin            = m_pPlayer->pev->origin;
		if ( m_pPlayer->pev->flags & FL_DUCKING )
		{
			trace_origin = trace_origin - ( flAimDownFraction + 1 ) * ( VEC_HULL_MIN - VEC_DUCK_HULL_MIN );
		}

		Vector vTraceForward = ( flAimDownFraction * vEntityForward ) + ( 1 - flAimDownFraction ) * forward;
		UTIL_TraceLine( trace_origin + vTraceForward * 24, trace_origin + forward * 60, dont_ignore_monsters, NULL, &tr );

		int flags;
#ifdef CLIENT_WEAPONS
		flags = FEV_NOTHOST;
#else
		flags = 0;
#endif

		PLAYBACK_EVENT_FULL( flags, m_pPlayer->edict(), m_usSnarkFire, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, 0.0, 0.0, 0, 0, 0, 0 );

		if ( tr.fAllSolid == 0 && tr.fStartSolid == 0 && tr.flFraction > 0 )
		{
			m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

#ifndef CLIENT_DLL
			if ( !Snark_Launch( m_pPlayer, iType, tr.vecEndPos, vTraceForward, 1.0f - (float)iSpent / iCost ) )
			{
				m_flNextPrimaryAttack   = GetNextAttackDelay( 0.3 );
				m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
				return;
			}
			if ( iType == SNARK_SWARM || iType == SNARK_CHAIN )
				PowerUp_Spend( m_pPlayer, iType == SNARK_SWARM ? 15 : 20 );
#endif

			float flRndSound = RANDOM_FLOAT( 0, 1 );

			if ( flRndSound <= 0.5 )
				EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt2.wav", 1, ATTN_NORM, 0, 105 );
			else
				EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "squeek/sqk_hunt3.wav", 1, ATTN_NORM, 0, 105 );

			m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;

			Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );

			m_fJustThrown = 1;

			m_flNextPrimaryAttack   = GetNextAttackDelay( flDelay );
			m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flDelay;
			m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + 1.0;
		}
	}
}

void CSqueak::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_fJustThrown )
	{
		m_fJustThrown = 0;

		if ( !m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] )
		{
			RetireWeapon();
			return;
		}

		SendWeaponAnim( SQUEAK_UP );
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
		return;
	}

	int iAnim;
	float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
	if ( flRand <= 0.75 )
	{
		iAnim              = SQUEAK_IDLE1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 30.0 / 16 * ( 2 );
	}
	else if ( flRand <= 0.875 )
	{
		iAnim              = SQUEAK_FIDGETFIT;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 70.0 / 16.0;
	}
	else
	{
		iAnim              = SQUEAK_FIDGETNIP;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 80.0 / 16.0;
	}
	SendWeaponAnim( iAnim );
}

#endif
