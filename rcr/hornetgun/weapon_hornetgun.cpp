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
#include "rcr/hornetgun/weapon_hornetgun.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#ifndef CLIENT_DLL
#include "rcr/hornetgun/sv_freeze.h"
#include "rcr/hornetgun/sv_swarm.h"
#endif

#define HGUN_SHOT_COST          1
#define HGUN_SHOT_DAMAGE        30.0f
#define HGUN_SHOT_THRESHOLD     60.0f
#define HGUN_SHOT_TIME          6.0f
#define HGUN_CHARGE_COST        5
#define HGUN_CHARGE_TIME        5.0f
#define HGUN_CHARGE_MIN         0.5f
#define HGUN_CHARGE_OVER        5.0f
#define HGUN_BACKFIRE_SCALE     0.9f
#define HGUN_CHARGE_DAMAGE      30.0f
#define HGUN_CHARGE_DAMAGE_ADD  120.0f
#define HGUN_CHARGE_THRESH      90.0f
#define HGUN_CHARGE_THRESH_ADD  510.0f
#define HGUN_CHARGE_FREEZE      12.0f
#define HGUN_CHARGE_FREEZE_ADD  24.0f
#define HGUN_GRENADE_COST       10
#define HGUN_SWARM_BUGS         6
#define HGUN_SWARM_ENERGY       25
#define HGUN_SWARM_GAP          0.1f
#define HGUN_GIVE_DELAY         0.6f

enum hgun_e
{
	HGUN_IDLE1 = 0,
	HGUN_FIDGETSWAY,
	HGUN_FIDGETSHAKE,
	HGUN_DOWN,
	HGUN_UP,
	HGUN_SHOOT
};

enum firemode_e
{
	FIREMODE_TRACK = 0,
	FIREMODE_FAST
};

LINK_ENTITY_TO_CLASS( weapon_hornetgun, CHgun );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_hornetgun, 1400 );
#endif

BOOL CHgun::IsUseable( void )
{
	return TRUE;
}

void CHgun::Spawn()
{
	Precache();
	m_iId = WEAPON_HORNETGUN;
	SET_MODEL( ENT( pev ), "models/w_hgun.mdl" );

	m_iDefaultAmmo = HIVEHAND_DEFAULT_GIVE;
	m_flChargeStart = 0;
	m_iSwarmLeft = 0;

	FallInit();
}

void CHgun::Precache( void )
{
	PRECACHE_MODEL( "models/v_hgun.mdl" );
	PRECACHE_MODEL( "models/w_hgun.mdl" );
	PRECACHE_MODEL( "models/p_hgun.mdl" );

	m_usHornetFire = PRECACHE_EVENT( 1, "events/firehornet.sc" );

	UTIL_PrecacheOther( "hornet" );
#ifndef CLIENT_DLL
	PRECACHE_SOUND( "ambience/alien_purrmachine.wav" );
	PRECACHE_SOUND( "agrunt/ag_fire1.wav" );
	PRECACHE_SOUND( "agrunt/ag_fire2.wav" );
	PRECACHE_SOUND( "agrunt/ag_fire3.wav" );
	Hgun_PrecacheIce();
#endif
}

int CHgun::AddToPlayer( CBasePlayer *pPlayer )
{
	if ( CBasePlayerWeapon::AddToPlayer( pPlayer ) )
	{

#ifndef CLIENT_DLL
		if ( g_pGameRules->IsMultiplayer() )
		{
			pPlayer->m_rgAmmo[PrimaryAmmoIndex()] = HORNET_MAX_CARRY;
		}
#endif

		return TRUE;
	}
	return FALSE;
}

int CHgun::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "Hornets";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "Hornets", HORNET_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 3;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_HORNETGUN;
	p->iFlags      = ITEM_FLAG_NOAUTOSWITCHEMPTY | ITEM_FLAG_NOAUTORELOAD;
	p->iWeight     = HORNETGUN_WEIGHT;

	return 1;
}

BOOL CHgun::Deploy()
{
	m_flChargeStart = 0;
	m_iSwarmLeft = 0;
	return DefaultDeploy( "models/v_hgun.mdl", "models/p_hgun.mdl", HGUN_UP, "hive" );
}

void CHgun::Holster( int skiplocal  )
{
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( HGUN_DOWN );
#ifndef CLIENT_DLL
	StopCharge();
	m_iSwarmLeft = 0;
#endif

	if ( !m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] )
	{
		m_pPlayer->m_rgAmmo[PrimaryAmmoIndex()] = 1;
	}
}

void CHgun::PrimaryAttack()
{
#ifndef CLIENT_DLL
	if ( m_flChargeStart != 0 || m_iSwarmLeft > 0 || m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		return;

	if ( m_pPlayer->m_bPowerUp )
	{
		const float flWeaken = Spend( HGUN_GRENADE_COST );
		PowerUpAttack attack( m_pPlayer, 12 );
		Hgun_ThrowGrenade( m_pPlayer, flWeaken );
		ShotEffects();
		NextAttacks( 0.25, 0.25 );
		RechargeAfter( 0.75 );
		return;
	}

	Spend( HGUN_SHOT_COST );
	ShotEffects();
	FreezeShot( HGUN_SHOT_DAMAGE, HGUN_SHOT_THRESHOLD, HGUN_SHOT_TIME, 0 );
	NextAttacks( 0.125, 0.15 );
	RechargeAfter( 0.75 );
#endif
}

void CHgun::SecondaryAttack( void )
{
#ifndef CLIENT_DLL
	if ( m_flChargeStart != 0 || m_iSwarmLeft > 0 )
		return;

	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		return;

	if ( m_pPlayer->m_bPowerUp )
	{
		m_iSwarmSize = m_iSwarmLeft = min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], HGUN_SWARM_BUGS );
		m_flNextBug  = gpGlobals->time;
		NextAttacks( 0.25, 0.25 );
		RechargeAfter( 0.75 );
		PowerUpAttack attack( m_pPlayer, HGUN_SWARM_ENERGY );
		PowerUp_TrackAttack( this );
		return;
	}

	Spend( 1 );
	m_iChargeAmmo   = 1;
	m_flChargeStart = gpGlobals->time;
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "ambience/alien_purrmachine.wav", 0.7, 0.8, 0, 120 );
#endif
}

#ifndef CLIENT_DLL
float CHgun::Spend( int iCost )
{
	const int iSpent = min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iCost );
	Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
	return 1.0f - (float)iSpent / iCost;
}

void CHgun::NextAttacks( float flPrimary, float flSecondary )
{
	m_flNextPrimaryAttack   = UTIL_WeaponTimeBase() + flPrimary;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flSecondary;
	m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

void CHgun::RechargeAfter( float flDelay )
{
	m_flRechargeTime = max( m_flRechargeTime, gpGlobals->time + flDelay );
}

void CHgun::ShotEffects( void )
{
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = DIM_GUN_FLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	PLAYBACK_EVENT_FULL( 0, m_pPlayer->edict(), m_usHornetFire, 0.0, (float *)&g_vecZero, (float *)&g_vecZero, 0.0, 0.0, 0, 0, 0, 0 );
}

void CHgun::FreezeShot( float flDamage, float flThreshold, float flTime, float flStrength )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	const Vector vecDir = gpGlobals->v_forward;
	const Vector vecSrc = m_pPlayer->GetGunPosition();
	const Vector vecMuzzle = vecSrc + vecDir * 16 + gpGlobals->v_right * 6 + gpGlobals->v_up * -8;

	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecDir * 8192, dont_ignore_monsters, m_pPlayer->edict(), &tr );
	Hgun_RayEffect( vecMuzzle, tr.vecEndPos, flStrength );
	if ( tr.flFraction < 1.0 && !FNullEnt( tr.pHit ) )
		Hgun_FreezeDamage( CBaseEntity::Instance( tr.pHit ), m_pPlayer->pev, m_pPlayer->pev, flDamage, flThreshold, flTime, &tr, vecDir );
}

void CHgun::ReleaseCharge( BOOL bBackfire )
{
	float flCharge = ( gpGlobals->time - m_flChargeStart ) / HGUN_CHARGE_TIME;
	flCharge       = flCharge < 0 ? 0 : flCharge > 1 ? 1 : flCharge;
	StopCharge();

	const float flDamage    = HGUN_CHARGE_DAMAGE + HGUN_CHARGE_DAMAGE_ADD * flCharge;
	const float flThreshold = HGUN_CHARGE_THRESH + HGUN_CHARGE_THRESH_ADD * flCharge;
	const float flTime      = HGUN_CHARGE_FREEZE + HGUN_CHARGE_FREEZE_ADD * flCharge;

	ShotEffects();
	NextAttacks( 0.2, 0.25 );
	RechargeAfter( 1.0 );
	if ( !bBackfire )
		FreezeShot( flDamage, flThreshold, flTime, flCharge );
	else
		Hgun_FreezeDamage( m_pPlayer, m_pPlayer->pev, m_pPlayer->pev, flDamage * HGUN_BACKFIRE_SCALE,
		                   flThreshold * HGUN_BACKFIRE_SCALE, flTime * HGUN_BACKFIRE_SCALE, NULL, g_vecZero );
}

void CHgun::StopCharge( void )
{
	if ( m_flChargeStart == 0 )
		return;
	m_flChargeStart = 0;
	STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "ambience/alien_purrmachine.wav" );
}

void CHgun::NextBug( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
	{
		m_iSwarmLeft = 0;
		return;
	}
	Spend( 1 );
	ShotEffects();
	PowerUpAttack attack( this );
	Hgun_ReleaseBug( m_pPlayer, m_iSwarmSize - m_iSwarmLeft, m_iSwarmSize );
	m_iSwarmLeft--;
	m_flNextBug += HGUN_SWARM_GAP;
	RechargeAfter( 0.75 );
}

void CHgun::ItemPreFrame( void )
{
	if ( m_iSwarmLeft > 0 )
	{
		if ( gpGlobals->time >= m_flNextBug )
			NextBug();
		return;
	}

	if ( m_flChargeStart == 0 )
	{
		Reload();
		return;
	}

	const float flHeld = gpGlobals->time - m_flChargeStart;
	const BOOL bBot    = ( m_pPlayer->pev->flags & FL_FAKECLIENT ) != 0;
	if ( ( !( m_pPlayer->pev->button & IN_ATTACK2 ) && flHeld >= HGUN_CHARGE_MIN ) || ( bBot && flHeld >= HGUN_CHARGE_TIME ) )
	{
		ReleaseCharge( FALSE );
		return;
	}
	if ( flHeld > HGUN_CHARGE_OVER )
	{
		ReleaseCharge( TRUE );
		return;
	}
	if ( m_iChargeAmmo < HGUN_CHARGE_COST && flHeld >= m_iChargeAmmo * HGUN_CHARGE_TIME / HGUN_CHARGE_COST )
	{
		if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		{
			ReleaseCharge( FALSE );
			return;
		}
		Spend( 1 );
		m_iChargeAmmo++;
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "ambience/alien_purrmachine.wav", 0.7 + 0.06 * m_iChargeAmmo, 0.8,
		                SND_CHANGE_PITCH | SND_CHANGE_VOL, 120 + 12 * m_iChargeAmmo );
	}
}
#endif

void CHgun::Reload( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] >= HORNET_MAX_CARRY )
		return;

	while ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] < HORNET_MAX_CARRY && m_flRechargeTime < gpGlobals->time )
	{
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType]++;
		m_flRechargeTime += HGUN_GIVE_DELAY;
	}
}

void CHgun::WeaponIdle( void )
{
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
	if ( flRand <= 0.75 )
	{
		iAnim              = HGUN_IDLE1;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 30.0 / 16 * ( 2 );
	}
	else if ( flRand <= 0.875 )
	{
		iAnim              = HGUN_FIDGETSWAY;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 40.0 / 16.0;
	}
	else
	{
		iAnim              = HGUN_FIDGETSHAKE;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 35.0 / 16.0;
	}
	SendWeaponAnim( iAnim );
}

#endif
