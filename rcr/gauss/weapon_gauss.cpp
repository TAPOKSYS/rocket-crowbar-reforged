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
#include "rcr/gauss/weapon_gauss.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#else
#include "rcr/gauss/sv_attacks.h"
#endif

#define GAUSS_BOLT_AMMO       10
#define GAUSS_BOLT_REFIRE     0.2f
#define GAUSS_BOLT_REFIRE_ALT 0.4f
#define GAUSS_BALL_AMMO       20
#define GAUSS_BALL_REFIRE     0.2f
#define GAUSS_STORM_AMMO      15
#define GAUSS_STORM_REFIRE    0.2f
#define GAUSS_CHAIN_CHARGE    0.5f
#define GAUSS_CHAIN_BURN      0.1f
#define GAUSS_CHAIN_BURN_AMMO 2
#define GAUSS_CHAIN_AMMO      2
#define GAUSS_CHAIN_NEED      12
#define GAUSS_CHAIN_REFIRE    0.25f

#define GAUSS_VOLUME 450

enum gauss_e
{
	GAUSS_IDLE = 0,
	GAUSS_IDLE2,
	GAUSS_FIDGET,
	GAUSS_SPINUP,
	GAUSS_SPIN,
	GAUSS_FIRE,
	GAUSS_FIRE2,
	GAUSS_HOLSTER,
	GAUSS_DRAW
};

LINK_ENTITY_TO_CLASS( weapon_gauss, CGauss );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_gauss, 600 );
#endif

void CGauss::Spawn()
{
	Precache();
	m_iId = WEAPON_GAUSS;
	SET_MODEL( ENT( pev ), "models/w_gauss.mdl" );

	m_iDefaultAmmo = GAUSS_DEFAULT_GIVE;

	FallInit();
}

void CGauss::Precache( void )
{
	PRECACHE_MODEL( "models/w_gauss.mdl" );
	PRECACHE_MODEL( "models/v_gauss.mdl" );
	PRECACHE_MODEL( "models/p_gauss.mdl" );

	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "weapons/electro5.wav" );
	PRECACHE_SOUND( "weapons/electro6.wav" );
	PRECACHE_SOUND( "ambience/pulsemachine.wav" );

#ifndef CLIENT_DLL
	GaussAttacksPrecache();
#endif
}

int CGauss::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "uranium";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "uranium", URANIUM_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 3;
	p->iPosition = 1;
	p->iId = m_iId = WEAPON_GAUSS;
	p->iFlags      = 0;
	p->iWeight     = GAUSS_WEIGHT;

	return 1;
}

BOOL CGauss::Deploy()
{
	return DefaultDeploy( "models/v_gauss.mdl", "models/p_gauss.mdl", GAUSS_DRAW, "gauss" );
}

void CGauss::Holster( int skiplocal  )
{
	StopCharge();

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;

	SendWeaponAnim( GAUSS_HOLSTER );
}

BOOL CGauss::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CGauss::CanShoot( int iAmmo )
{
	BOOL bUnderwater = m_pPlayer->pev->waterlevel == 3;
	if ( !bUnderwater && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] >= iAmmo )
		return TRUE;

	PlayEmptySound();
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + ( bUnderwater ? 0.15f : 0.5f );
	return FALSE;
}

float CGauss::Weaken( int iCost )
{
	return 1.0f - (float)min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iCost ) / iCost;
}

void CGauss::Shot( int iAmmo, float flPrimary, float flSecondary )
{
	Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iAmmo );

	m_pPlayer->m_iWeaponVolume = GAUSS_VOLUME;
	m_pPlayer->pev->effects    = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( GAUSS_FIRE2 );

	m_flNextPrimaryAttack   = UTIL_WeaponTimeBase() + flPrimary;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flSecondary;
	m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + 1.0;
}

void CGauss::PrimaryAttack()
{
	if ( HasPowerUp() )
	{
		StartCharge();
		return;
	}

	if ( !CanShoot( 1 ) )
		return;

	const float flWeaken = Weaken( GAUSS_BOLT_AMMO );
	Shot( GAUSS_BOLT_AMMO, GAUSS_BOLT_REFIRE, GAUSS_BOLT_REFIRE_ALT );
#ifndef CLIENT_DLL
	GaussBoltAttack( m_pPlayer, flWeaken );
	m_pPlayer->pev->punchangle.x -= 2;
#endif
}

void CGauss::SecondaryAttack()
{
	BOOL bStorm = HasPowerUp();
	int iAmmo   = bStorm ? GAUSS_STORM_AMMO : GAUSS_BALL_AMMO;
	if ( !CanShoot( 1 ) )
		return;

	const float flWeaken = Weaken( iAmmo );
	float flRefire = bStorm ? GAUSS_STORM_REFIRE : GAUSS_BALL_REFIRE;
	Shot( iAmmo, flRefire, flRefire );
#ifndef CLIENT_DLL
	if ( bStorm )
	{
		PowerUpAttack attack( m_pPlayer, 25 );
		GaussCallStorm( m_pPlayer, flWeaken );
	}
	else
		GaussThrowBall( m_pPlayer, flWeaken );
	m_pPlayer->pev->punchangle.x -= 2;
#endif
}

void CGauss::StartCharge( void )
{
	if ( !CanShoot( 1 ) )
		return;

	m_flChainWeaken                = Weaken( GAUSS_CHAIN_NEED );
	m_fInAttack                    = 1;
	m_pPlayer->m_flNextAmmoBurn    = UTIL_WeaponTimeBase();
	m_pPlayer->m_flAmmoStartCharge = UTIL_WeaponTimeBase() + GAUSS_CHAIN_CHARGE;
	m_pPlayer->m_iWeaponVolume     = GAUSS_VOLUME;
	m_flTimeWeaponIdle             = UTIL_WeaponTimeBase() + 1.0;
	SendWeaponAnim( GAUSS_SPINUP );
#ifndef CLIENT_DLL
	EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "ambience/pulsemachine.wav", 1.0, ATTN_NORM, 0, 160 );
#endif
}

void CGauss::StopCharge( void )
{
	if ( !m_fInAttack )
		return;

	m_fInAttack = 0;
#ifndef CLIENT_DLL
	STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "ambience/pulsemachine.wav" );
#endif
}

void CGauss::ItemPostFrame( void )
{
	if ( !m_fInAttack )
	{
		CBasePlayerWeapon::ItemPostFrame();
		return;
	}

	if ( m_pPlayer->m_flAmmoStartCharge > UTIL_WeaponTimeBase() )
	{
		if ( m_pPlayer->m_flNextAmmoBurn <= UTIL_WeaponTimeBase() )
		{
			int &iHave        = m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType];
			const int iBefore = iHave;
			Difficulty_SpendAmmo( m_pPlayer, iHave, GAUSS_CHAIN_BURN_AMMO );
			if ( !iHave && iBefore > 0 )
				iHave = 1;
			m_pPlayer->m_flNextAmmoBurn += GAUSS_CHAIN_BURN;
		}
		return;
	}

	StopCharge();
	if ( !CanShoot( 0 ) )
		return;

	Shot( GAUSS_CHAIN_AMMO, GAUSS_CHAIN_REFIRE, GAUSS_CHAIN_REFIRE );
#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, 10 );
	GaussChainAttack( m_pPlayer, m_flChainWeaken );
	m_pPlayer->pev->punchangle.x -= 2;
#endif
}

void CGauss::WeaponIdle( void )
{
	ResetEmptySound();

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	float flRand = RANDOM_FLOAT( 0, 1 );
	if ( flRand <= 0.5 )
	{
		iAnim              = GAUSS_IDLE;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	}
	else if ( flRand <= 0.75 )
	{
		iAnim              = GAUSS_IDLE2;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	}
	else
	{
		iAnim              = GAUSS_FIDGET;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3;
	}

	return;
	SendWeaponAnim( iAnim );
}

#endif

#ifndef CLIENT_DLL

TYPEDESCRIPTION CGauss::m_SaveData[] =
    {
        DEFINE_FIELD( CGauss, m_fInAttack, FIELD_INTEGER ),
        DEFINE_FIELD( CGauss, m_fPrimaryFire, FIELD_BOOLEAN ),
};
IMPLEMENT_SAVERESTORE( CGauss, CBasePlayerWeapon );

#endif
