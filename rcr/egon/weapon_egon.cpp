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
#include "core/player.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "rcr/egon/weapon_egon.h"
#include "rcr/egon/sv_egon.h"
#include "ai/nodes.h"
#include "gameplay/gamerules.h"

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#else
extern bool IsBustingGame();
#endif

#define EGON_CLOT_COST   3
#define EGON_SHRINK_COST 10
#define EGON_BOMB_COST   25
#define EGON_NUKE_COST   75

enum egon_e
{
	EGON_IDLE1 = 0,
	EGON_FIDGET1,
	EGON_ALTFIREON,
	EGON_ALTFIRECYCLE,
	EGON_ALTFIREOFF,
	EGON_FIRE1,
	EGON_FIRE2,
	EGON_FIRE3,
	EGON_FIRE4,
	EGON_DRAW,
	EGON_HOLSTER
};

LINK_ENTITY_TO_CLASS( weapon_egon, CEgon );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_egon, 900 );
#endif

void CEgon::Spawn()
{
	Precache();
	m_iId = WEAPON_EGON;
	SET_MODEL( ENT( pev ), "models/w_egon.mdl" );

	m_iDefaultAmmo = EGON_DEFAULT_GIVE;

	FallInit();
}

void CEgon::Precache( void )
{
	PRECACHE_MODEL( "models/w_egon.mdl" );
	PRECACHE_MODEL( "models/v_egon.mdl" );
	PRECACHE_MODEL( "models/p_egon.mdl" );

	PRECACHE_MODEL( "models/w_9mmclip.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );
#ifndef CLIENT_DLL
	RlEgon_Precache();
#endif
}

BOOL CEgon::Deploy( void )
{
	return DefaultDeploy( "models/v_egon.mdl", "models/p_egon.mdl", EGON_DRAW, "egon" );
}

void CEgon::Holster( int skiplocal  )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( EGON_HOLSTER );
}

int CEgon::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "uranium";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "uranium", URANIUM_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 3;
	p->iPosition = 2;
	p->iId = m_iId = WEAPON_EGON;
	p->iFlags      = 0;
	p->iWeight     = EGON_WEIGHT;

	return 1;
}

BOOL CEgon::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CEgon::CanAttack( int iCost )
{
	if ( m_pPlayer->pev->waterlevel != 3 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] >= iCost )
		return TRUE;
	PlayEmptySound();
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5;
	return FALSE;
}

float CEgon::Spend( int iCost )
{
	const int iSpent = min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iCost );
	Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
	return 1.0f - (float)iSpent / iCost;
}

void CEgon::ShotEffects( float flDelay )
{
	SendWeaponAnim( EGON_FIRE1 + UTIL_SharedRandomLong( m_pPlayer->random_seed, 0, 3 ) );
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->pev->punchangle.x -= 2;
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flDelay;
	m_flTimeWeaponIdle                              = UTIL_WeaponTimeBase() + 3.0;
}

#ifndef CLIENT_DLL
static void EgonAim( CBasePlayer *pPlayer, Vector &vecSrc, Vector &vecDir )
{
	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	const Vector vecEyes = pPlayer->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( vecEyes, vecEyes + gpGlobals->v_forward * 8192, dont_ignore_monsters, pPlayer->edict(), &tr );
	vecSrc = vecEyes + gpGlobals->v_forward * 16 + gpGlobals->v_right * 6 + gpGlobals->v_up * -8;
	if ( ( tr.vecEndPos - vecEyes ).Length() < 64 )
		vecSrc = vecEyes;
	vecDir = ( tr.vecEndPos - vecSrc ).Normalize();
}
#endif

void CEgon::PrimaryAttack( void )
{
	const BOOL bPowerUp = HasPowerUp();
	if ( !CanAttack( 1 ) )
		return;

	float flWeaken = 0;
	if ( !bPowerUp )
		flWeaken = Spend( EGON_CLOT_COST );

#ifndef CLIENT_DLL
	Vector vecSrc, vecDir;
	EgonAim( m_pPlayer, vecSrc, vecDir );
	if ( !bPowerUp )
	{
		RlEgon_FireClot( m_pPlayer, vecSrc, vecDir, flWeaken );
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/gauss2.wav", 0.7, ATTN_NORM, 0, 140 );
	}
	else if ( RlEgon_Bomb( m_pPlayer, m_pPlayer->GetGunPosition(), gpGlobals->v_forward,
	                       1.0f - (float)min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], EGON_BOMB_COST ) / EGON_BOMB_COST ) )
	{
		Spend( EGON_BOMB_COST );
		PowerUp_Spend( m_pPlayer, 25 );
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/gauss2.wav", 1.0, ATTN_NORM );
	}
	else
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_cock1.wav", 0.8, ATTN_NORM );
#endif

	ShotEffects( 0.25 );
}

void CEgon::SecondaryAttack( void )
{
	const BOOL bPowerUp = HasPowerUp();
	const int iCost     = bPowerUp ? EGON_NUKE_COST : EGON_SHRINK_COST;
	if ( !CanAttack( 1 ) )
		return;
	const float flWeaken = Spend( iCost );

#ifndef CLIENT_DLL
	Vector vecSrc, vecDir;
	EgonAim( m_pPlayer, vecSrc, vecDir );
	if ( bPowerUp )
	{
		PowerUpAttack attack( m_pPlayer, 34 );
		RlEgon_FireNuke( m_pPlayer, vecSrc, vecDir, flWeaken );
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/rocketfire1.wav", 1.0, ATTN_NORM );
	}
	else
	{
		RlEgon_FireShrinker( m_pPlayer, vecSrc, vecDir, flWeaken );
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/gauss2.wav", 0.7, ATTN_NORM, 0, 70 );
	}
#endif

	ShotEffects( bPowerUp ? 0.25 : 0.5 );
}

void CEgon::WeaponIdle( void )
{
	ResetEmptySound();

	if ( m_flTimeWeaponIdle > gpGlobals->time )
		return;

	int iAnim;

	float flRand = RANDOM_FLOAT( 0, 1 );

	if ( flRand <= 0.5 )
	{
		iAnim              = EGON_IDLE1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	}
	else
	{
		iAnim              = EGON_FIDGET1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 3;
	}

	SendWeaponAnim( iAnim );
}

#endif
