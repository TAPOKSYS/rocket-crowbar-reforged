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
#include "rcr/crossbow/weapon_crossbow.h"
#include "rcr/crossbow/sv_bolt.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#else
int HUD_HasPowerUp( void );
#endif
#include "gameplay/gamerules.h"

#define CROSSBOW_BOLT_REFIRE 0.375f
#define CROSSBOW_GAS_REFIRE  0.75f
#define CROSSBOW_POWER_REFIRE 0.25f
#define CROSSBOW_BOLT_ENERGY  10
#define CROSSBOW_GAS_ENERGY   12

LINK_ENTITY_TO_CLASS( weapon_crossbow, CCrossbow );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_crossbow, 800 );
#endif

void CCrossbow::Spawn()
{
	Precache();
	m_iId = WEAPON_CROSSBOW;
	SET_MODEL( ENT( pev ), "models/w_crossbow.mdl" );

	m_iDefaultAmmo = CROSSBOW_DEFAULT_GIVE;

	FallInit();
}

void CCrossbow::Precache( void )
{
	PRECACHE_MODEL( "models/w_crossbow.mdl" );
	PRECACHE_MODEL( "models/v_crossbow.mdl" );
	PRECACHE_MODEL( "models/p_crossbow.mdl" );

	PRECACHE_SOUND( "weapons/xbow_fire1.wav" );
	PRECACHE_SOUND( "weapons/xbow_reload1.wav" );

	UTIL_PrecacheOther( "crossbow_bolt" );

	m_usCrossbow  = PRECACHE_EVENT( 1, "events/crossbow1.sc" );
	m_usCrossbow2 = PRECACHE_EVENT( 1, "events/crossbow2.sc" );
}

int CCrossbow::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "bolts";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "bolts", BOLT_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = CROSSBOW_MAX_CLIP;
	p->iSlot     = 2;
	p->iPosition = 2;
	p->iId       = WEAPON_CROSSBOW;
	p->iFlags    = 0;
	p->iWeight   = CROSSBOW_WEIGHT;
	return 1;
}

BOOL CCrossbow::Deploy()
{
	if ( m_iClip )
		return DefaultDeploy( "models/v_crossbow.mdl", "models/p_crossbow.mdl", CROSSBOW_DRAW1, "bow" );
	return DefaultDeploy( "models/v_crossbow.mdl", "models/p_crossbow.mdl", CROSSBOW_DRAW2, "bow" );
}

void CCrossbow::Holster( int skiplocal  )
{
	m_fInReload = FALSE;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	if ( m_iClip )
		SendWeaponAnim( CROSSBOW_HOLSTER1 );
	else
		SendWeaponAnim( CROSSBOW_HOLSTER2 );
}

void CCrossbow::PrimaryAttack( void )
{
	Shoot( FALSE );
}

void CCrossbow::SecondaryAttack( void )
{
	Shoot( TRUE );
}

void CCrossbow::Shoot( BOOL bGas )
{
	if ( m_iClip == 0 )
	{
		if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
			Reload();
		else
			PlayEmptySound();
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5;
		return;
	}

	m_pPlayer->m_iWeaponVolume = QUIET_GUN_VOLUME;

	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], 1 );

	int flags;
#if defined( CLIENT_WEAPONS )
	flags = FEV_NOTHOST;
#else
	flags = 0;
#endif

	PLAYBACK_EVENT_FULL( flags, m_pPlayer->edict(), m_usCrossbow, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, 0, 0, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], 0, 0 );

	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	Vector anglesAim = m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle;
	UTIL_MakeVectors( anglesAim );

	anglesAim.x   = -anglesAim.x;
	Vector vecSrc = m_pPlayer->GetGunPosition() - gpGlobals->v_up * 2;
	Vector vecDir = gpGlobals->v_forward;

#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, bGas ? CROSSBOW_GAS_ENERGY : CROSSBOW_BOLT_ENERGY );
	CCrossbowBolt *pBolt = CCrossbowBolt::BoltCreate();
	pBolt->m_iType       = bGas ? BOLT_GAS : BOLT_EXPLOSIVE;
	pBolt->m_bPowerUp    = m_pPlayer->m_bPowerUp;
	pBolt->pev->origin   = vecSrc;
	pBolt->pev->angles   = anglesAim;
	pBolt->pev->owner    = m_pPlayer->edict();

	if ( m_pPlayer->pev->waterlevel == 3 )
	{
		pBolt->pev->velocity = vecDir * BOLT_WATER_VELOCITY;
		pBolt->pev->speed    = BOLT_WATER_VELOCITY;
	}
	else
	{
		pBolt->pev->velocity = vecDir * BOLT_AIR_VELOCITY;
		pBolt->pev->speed    = BOLT_AIR_VELOCITY;
	}
	pBolt->pev->avelocity.z = 10;

	if ( bGas )
	{
		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT( pBolt->entindex() );
		WRITE_SHORT( pBolt->m_iTrail );
		WRITE_BYTE( 5 );
		WRITE_BYTE( 3 );
		WRITE_BYTE( 90 );
		WRITE_BYTE( 220 );
		WRITE_BYTE( 40 );
		WRITE_BYTE( 180 );
		MESSAGE_END();
	}
#endif

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

#ifdef CLIENT_DLL
	const BOOL bPowerUp = HUD_HasPowerUp() != 0;
#else
	const BOOL bPowerUp = m_pPlayer->m_bPowerUp;
#endif
	float flRefire        = bPowerUp ? CROSSBOW_POWER_REFIRE : bGas ? CROSSBOW_GAS_REFIRE : CROSSBOW_BOLT_REFIRE;
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flRefire;

	if ( m_iClip != 0 )
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0;
	else
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.75;
}

void CCrossbow::Reload( void )
{
	if ( m_pPlayer->ammo_bolts <= 0 )
		return;

	if ( DefaultReload( 5, CROSSBOW_RELOAD, 2.25 ) )
	{
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/xbow_reload1.wav", RANDOM_FLOAT( 0.95, 1.0 ), ATTN_NORM, 0, 93 + RANDOM_LONG( 0, 0xF ) );
	}
}

void CCrossbow::WeaponIdle( void )
{
	m_pPlayer->GetAutoaimVector( AUTOAIM_2DEGREES );

	ResetEmptySound();

	if ( m_flTimeWeaponIdle < UTIL_WeaponTimeBase() )
	{
		float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
		if ( flRand <= 0.75 )
		{
			if ( m_iClip )
			{
				SendWeaponAnim( CROSSBOW_IDLE1 );
			}
			else
			{
				SendWeaponAnim( CROSSBOW_IDLE2 );
			}
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
		}
		else
		{
			if ( m_iClip )
			{
				SendWeaponAnim( CROSSBOW_FIDGET1 );
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 90.0 / 30.0;
			}
			else
			{
				SendWeaponAnim( CROSSBOW_FIDGET2 );
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 80.0 / 30.0;
			}
		}
	}
}

#endif
