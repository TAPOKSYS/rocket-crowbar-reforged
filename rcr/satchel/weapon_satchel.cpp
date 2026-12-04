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
#include "rcr/satchel/numbers.h"
#include "rcr/satchel/sv_satchel.h"
#include "rcr/satchel/weapon_satchel.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#else
#include "rcr/satchel/sv_bug.h"
#include "rcr/satchel/sv_cult.h"
#endif

enum
{
	SATCHEL_ATTACK_MEDKIT,
	SATCHEL_ATTACK_BUG,
	SATCHEL_ATTACK_STASH,
	SATCHEL_ATTACK_CULT
};

LINK_ENTITY_TO_CLASS( weapon_satchel, CSatchel );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_satchel, 1100 );
#endif

void CSatchel::Spawn()
{
	Precache();
	m_iId = WEAPON_SATCHEL;
	SET_MODEL( ENT( pev ), "models/w_satchel.mdl" );

	m_iDefaultAmmo = SATCHEL_DEFAULT_GIVE;

	FallInit();
}

void CSatchel::Precache( void )
{
	PRECACHE_MODEL( "models/v_rcr_box.mdl" );
	PRECACHE_MODEL( "models/v_rcr_crab.mdl" );
	PRECACHE_MODEL( "models/p_rcr_crab.mdl" );
	PRECACHE_MODEL( "models/p_rcr_box.mdl" );
	PRECACHE_MODEL( "models/w_satchel.mdl" );

	UTIL_PrecacheOther( "monster_satchel" );
#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "monster_rcr_thiefbug" );
	UTIL_PrecacheOther( "monster_rcr_cultcrab" );
	UTIL_PrecacheOther( "monster_rcr_lurecrab" );
#endif
}

int CSatchel::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "Satchel Charge";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "Satchel Charge", SATCHEL_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 4;
	p->iPosition = 1;
	p->iFlags    = ITEM_FLAG_SELECTONEMPTY | ITEM_FLAG_LIMITINWORLD | ITEM_FLAG_EXHAUSTIBLE;
	p->iId = m_iId = WEAPON_SATCHEL;
	p->iWeight     = SATCHEL_WEIGHT;

	return 1;
}

BOOL CSatchel::IsUseable( void )
{
	return m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] > 0;
}

BOOL CSatchel::CanDeploy( void )
{
	return m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] > 0;
}

BOOL CSatchel::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CSatchel::DrawInHands( void )
{
	m_bCrabInHands = HasPowerUp();
	if ( m_bCrabInHands )
		return DefaultDeploy( "models/v_rcr_crab.mdl", "models/p_rcr_crab.mdl", SATCHEL_DRAW, "squeak" );
	return DefaultDeploy( "models/v_rcr_box.mdl", "models/p_rcr_box.mdl", SATCHEL_DRAW, "trip" );
}

BOOL CSatchel::Deploy()
{
	m_chargeReady      = 0;
	BOOL bDone         = DrawInHands();
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0;
	return bDone;
}

void CSatchel::Holster( int skiplocal  )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( SATCHEL_HOLSTER );
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "common/null.wav", 1.0, ATTN_NORM );

	if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
	{
		m_pPlayer->pev->weapons &= ~( 1 << WEAPON_SATCHEL );
		SetThink( &CSatchel::DestroyItem );
		pev->nextthink = gpGlobals->time + 0.1;
	}
}

void CSatchel::PrimaryAttack()
{
	if ( HasPowerUp() )
		Throw( SATCHEL_ATTACK_STASH, SATCHEL_COST_STASH );
	else
		Throw( SATCHEL_ATTACK_MEDKIT, SATCHEL_COST_MEDKIT );
}

void CSatchel::SecondaryAttack( void )
{
	if ( HasPowerUp() )
		Throw( SATCHEL_ATTACK_CULT, SATCHEL_COST_CULT );
	else
		Throw( SATCHEL_ATTACK_BUG, SATCHEL_COST_BUG );
}

void CSatchel::Throw( int iAttack, int iCost )
{
	float flDelay = 0.3f;

	const int iSpent = min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iCost );
	if ( iSpent > 0 )
	{
		BOOL bDone = TRUE;
#ifndef CLIENT_DLL
		UTIL_MakeVectors( m_pPlayer->pev->v_angle );
		switch ( iAttack )
		{
		case SATCHEL_ATTACK_MEDKIT:
			Satchel_ThrowMedkit( m_pPlayer );
			break;
		case SATCHEL_ATTACK_STASH:
			bDone = Satchel_ThrowStash( m_pPlayer, 1.0f - (float)iSpent / iCost );
			break;
		case SATCHEL_ATTACK_BUG:
			bDone = ThiefBug_Release( m_pPlayer );
			break;
		case SATCHEL_ATTACK_CULT:
			bDone = Cult_ReleaseCrab( m_pPlayer, 1.0f - (float)iSpent / iCost );
			break;
		}
#endif
		if ( bDone )
		{
			SendWeaponAnim( SATCHEL_THROW );
			m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
			Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
			m_chargeReady = 1;
			const BOOL bPowerAttack = iAttack == SATCHEL_ATTACK_STASH || iAttack == SATCHEL_ATTACK_CULT;
			flDelay                 = bPowerAttack ? 0.5f : 1.0f;
#ifndef CLIENT_DLL
			if ( bPowerAttack )
				PowerUp_Spend( m_pPlayer, iAttack == SATCHEL_ATTACK_STASH ? 15 : 20 );
#endif
		}
	}

	m_flNextPrimaryAttack   = GetNextAttackDelay( flDelay );
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flDelay;
	m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + 0.6;
}

void CSatchel::WeaponIdle( void )
{
	if ( m_bCrabInHands != HasPowerUp() && m_chargeReady == 0 )
	{
		DrawInHands();
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0;
		return;
	}

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_chargeReady )
	{
		m_chargeReady = 0;
		if ( !m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
		{
			RetireWeapon();
			return;
		}
		DrawInHands();
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.0;
		return;
	}

	if ( UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 ) < 0.7f )
		SendWeaponAnim( SATCHEL_IDLE1 );
	else
		SendWeaponAnim( SATCHEL_FIDGET1 );
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 3, 5 );
}

#endif

#ifndef CLIENT_DLL

TYPEDESCRIPTION CSatchel::m_SaveData[] =
    {
        DEFINE_FIELD( CSatchel, m_chargeReady, FIELD_INTEGER ),
};
IMPLEMENT_SAVERESTORE( CSatchel, CBasePlayerWeapon );

#endif
