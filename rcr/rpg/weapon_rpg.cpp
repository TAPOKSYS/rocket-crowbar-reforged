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
#if !defined( OEM_BUILD )

#include "rcr/difficulty/ammo.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/rpg/sv_rocket.h"
#include "rcr/rpg/weapon_rpg.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#include "rcr/rpg/sv_mines.h"

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#endif

#define RPG_CANDLE_COST 3

enum rpg_e
{
	RPG_IDLE = 0,
	RPG_FIDGET,
	RPG_RELOAD,
	RPG_FIRE2,
	RPG_HOLSTER1,
	RPG_DRAW1,
	RPG_HOLSTER2,
	RPG_DRAW_UL,
	RPG_IDLE_UL,
	RPG_FIDGET_UL,
};

LINK_ENTITY_TO_CLASS( weapon_rpg, CRpg );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_rpg, 700 );
#endif

void CRpg::Reload( void )
{

	int iResult;

	if ( m_iClip == 1 )
	{
		return;
	}

	if ( m_pPlayer->ammo_rockets <= 0 )
		return;


	m_flNextPrimaryAttack = GetNextAttackDelay( 0.25 );

	if ( m_cActiveRockets && m_fSpotActive )
	{

		return;
	}

#ifndef CLIENT_DLL
	if ( m_pSpot && m_fSpotActive )
	{
		m_pSpot->Suspend( 1.05 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 1.05;
	}
#endif

	if ( m_iClip == 0 )
		iResult = DefaultReload( RPG_MAX_CLIP, RPG_RELOAD, 1 );

	if ( iResult )
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

void CRpg::Spawn()
{
	Precache();
	m_iId = WEAPON_RPG;

	SET_MODEL( ENT( pev ), "models/w_rpg.mdl" );
	m_fSpotActive = 0;

#ifdef CLIENT_DLL
	if ( bIsMultiplayer() )
#else
	if ( g_pGameRules->IsMultiplayer() )
#endif
	{
		m_iDefaultAmmo = RPG_DEFAULT_GIVE * 2;
	}
	else
	{
		m_iDefaultAmmo = RPG_DEFAULT_GIVE;
	}

	FallInit();
}

void CRpg::Precache( void )
{
	PRECACHE_MODEL( "models/w_rpg.mdl" );
	PRECACHE_MODEL( "models/v_rpg.mdl" );
	PRECACHE_MODEL( "models/p_rpg.mdl" );

	PRECACHE_SOUND( "items/9mmclip1.wav" );

	UTIL_PrecacheOther( "laser_spot" );
	UTIL_PrecacheOther( "rpg_rocket" );
#ifndef CLIENT_DLL
	RpgMine_Precache();
#endif

	PRECACHE_SOUND( "weapons/rocketfire1.wav" );
	PRECACHE_SOUND( "weapons/glauncher.wav" );

	m_usRpg = PRECACHE_EVENT( 1, "events/rpg.sc" );
}

int CRpg::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "rockets";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "rockets", ROCKET_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = RPG_MAX_CLIP;
	p->iSlot     = 3;
	p->iPosition = 0;
	p->iId = m_iId = WEAPON_RPG;
	p->iFlags      = ITEM_FLAG_NOAUTOSWITCHTO;
	p->iWeight     = RPG_WEIGHT;

	return 1;
}

BOOL CRpg::Deploy()
{
	if ( m_iClip == 0 )
	{
		return DefaultDeploy( "models/v_rpg.mdl", "models/p_rpg.mdl", RPG_DRAW_UL, "rpg" );
	}

	return DefaultDeploy( "models/v_rpg.mdl", "models/p_rpg.mdl", RPG_DRAW1, "rpg" );
}

BOOL CRpg::CanHolster( void )
{
	if ( m_fSpotActive && m_cActiveRockets )
	{
		return FALSE;
	}

	return TRUE;
}

void CRpg::Holster( int skiplocal  )
{
	m_fInReload = FALSE;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;

	SendWeaponAnim( RPG_HOLSTER1 );

#ifndef CLIENT_DLL
	if ( m_pSpot )
	{
		m_pSpot->Killed( NULL, GIB_NEVER );
		m_pSpot = NULL;
	}
#endif
}

#define RPG_POWER_REFIRE  0.25f
#define RPG_SPHERE_ENERGY 20
#define RPG_CANDLE_ENERGY 25

void CRpg::PrimaryAttack()
{
	LaunchMine( HasPowerUp() ? RPG_MINE_SPHERE : RPG_MINE_SCI, 1 );
}

void CRpg::SecondaryAttack()
{
	if ( HasPowerUp() )
		LaunchMine( RPG_MINE_CANDLE, RPG_CANDLE_COST );
	else
		LaunchMine( RPG_MINE_TURRET, 1 );
}

BOOL CRpg::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

void CRpg::LaunchMine( int iType, int iCost )
{
	int &iReserve = m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType];

	const int iSpent = min( m_iClip + iReserve, iCost );
	if ( iSpent <= 0 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack   = GetNextAttackDelay( 0.3 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
		return;
	}

#ifndef CLIENT_DLL
	const int iEnergy = iType == RPG_MINE_SPHERE ? RPG_SPHERE_ENERGY : iType == RPG_MINE_CANDLE ? RPG_CANDLE_ENERGY : 0;
	PowerUpAttack attack( m_pPlayer, iEnergy );
	if ( !RpgMine_Throw( m_pPlayer, iType, 1.0f - (float)iSpent / iCost ) )
	{
		m_flNextPrimaryAttack   = GetNextAttackDelay( 0.3 );
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.3;
		return;
	}
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
#endif

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = BRIGHT_GUN_FLASH;

	int flags;
#if defined( CLIENT_WEAPONS )
	flags = FEV_NOTHOST;
#else
	flags = 0;
#endif

	PLAYBACK_EVENT( flags, m_pPlayer->edict(), m_usRpg );

	Difficulty_SpendClip( m_pPlayer, m_iClip, iReserve, iSpent );

	const float flRefire    = iType == RPG_MINE_SPHERE || iType == RPG_MINE_CANDLE ? RPG_POWER_REFIRE : 0.75f;
	m_flNextPrimaryAttack   = GetNextAttackDelay( flRefire );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + 1.5;

	ResetEmptySound();
}

void CRpg::WeaponIdle( void )
{
	UpdateSpot();

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		int iAnim;
		float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
		if ( flRand <= 0.75 || m_fSpotActive )
		{
			if ( m_iClip == 0 )
				iAnim = RPG_IDLE_UL;
			else
				iAnim = RPG_IDLE;

			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 90.0 / 15.0;
		}
		else
		{
			if ( m_iClip == 0 )
				iAnim = RPG_FIDGET_UL;
			else
				iAnim = RPG_FIDGET;

			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3.0;
		}

		ResetEmptySound();
		SendWeaponAnim( iAnim );
	}
	else
	{
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1;
	}
}

void CRpg::UpdateSpot( void )
{

#ifndef CLIENT_DLL
	if ( m_fSpotActive )
	{
		if ( !m_pSpot )
		{
			m_pSpot = CLaserSpot::CreateSpot();
		}

		UTIL_MakeVectors( m_pPlayer->pev->v_angle );
		Vector vecSrc = m_pPlayer->GetGunPosition();
		;
		Vector vecAiming = gpGlobals->v_forward;

		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecAiming * 8192, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );

		UTIL_SetOrigin( m_pSpot->pev, tr.vecEndPos );
	}
#endif
}

#endif

#ifndef CLIENT_DLL

TYPEDESCRIPTION CRpg::m_SaveData[] =
    {
        DEFINE_FIELD( CRpg, m_fSpotActive, FIELD_INTEGER ),
        DEFINE_FIELD( CRpg, m_cActiveRockets, FIELD_INTEGER ),
};
IMPLEMENT_SAVERESTORE( CRpg, CBasePlayerWeapon );

#endif
