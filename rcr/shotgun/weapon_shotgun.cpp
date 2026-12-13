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

#include "rcr/difficulty/ammo.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/shotgun/weapon_shotgun.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#include "weapons/projectile_grenade.h"
#ifndef CLIENT_DLL
#include "rcr/shotgun/sv_flight.h"
#endif
#include "rcr/shotgun/numbers.h"

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
void HUD_StartCrateCharge( void );
extern int g_runfuncs;
#else
#include "rcr/shotgun/sv_things.h"

int g_iSgSmokeSprite;
int g_iSgWoodGibs;
#endif

enum shotgun_e
{
	SHOTGUN_IDLE = 0,
	SHOTGUN_FIRE,
	SHOTGUN_FIRE2,
	SHOTGUN_RELOAD,
	SHOTGUN_PUMP,
	SHOTGUN_START_RELOAD,
	SHOTGUN_DRAW,
	SHOTGUN_HOLSTER,
	SHOTGUN_IDLE4,
	SHOTGUN_IDLE_DEEP
};

LINK_ENTITY_TO_CLASS( weapon_shotgun, CShotgun );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_shotgun, 100 );
#endif

void CShotgun::Spawn()
{
	Precache();
	m_iId = WEAPON_SHOTGUN;
	SET_MODEL( ENT( pev ), "models/w_shotgun.mdl" );

	m_iDefaultAmmo = SHOTGUN_DEFAULT_GIVE;

	FallInit();
}

void CShotgun::Precache( void )
{
	PRECACHE_MODEL( "models/v_shotgun.mdl" );
	PRECACHE_MODEL( "models/w_shotgun.mdl" );
	PRECACHE_MODEL( "models/p_shotgun.mdl" );

	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "weapons/dbarrel1.wav" );
	PRECACHE_SOUND( "weapons/sbarrel1.wav" );

	PRECACHE_SOUND( "weapons/reload1.wav" );
	PRECACHE_SOUND( "weapons/reload3.wav" );

	PRECACHE_SOUND( "weapons/357_cock1.wav" );
	PRECACHE_SOUND( "weapons/scock1.wav" );

#ifndef CLIENT_DLL
	PRECACHE_MODEL( "models/scientist.mdl" );
	PRECACHE_MODEL( "models/rcr_dive_sci.mdl" );
	PRECACHE_MODEL( "models/shotgunsuit.mdl" );
	PRECACHE_MODEL( "models/crate.mdl" );
	g_iSgWoodGibs    = PRECACHE_MODEL( "models/woodgibs.mdl" );
	g_iSgSmokeSprite = PRECACHE_MODEL( "sprites/smoke.spr" );
	PRECACHE_SOUND( "weapons/rocket1.wav" );
	PRECACHE_SOUND( "debris/beamstart4.wav" );
	PRECACHE_SOUND( SG_CHARGE_SOUND );
	PRECACHE_SOUND( "debris/bustcrate1.wav" );
	PRECACHE_SOUND( "scientist/scream01.wav" );
	PRECACHE_SOUND( "scientist/scream02.wav" );
	PRECACHE_SOUND( "scientist/scream03.wav" );
	PRECACHE_SOUND( "scientist/scream04.wav" );
	PRECACHE_SOUND( "scientist/scream05.wav" );
	PRECACHE_SOUND( "scientist/scream06.wav" );
	PRECACHE_SOUND( "scientist/scream07.wav" );
	PRECACHE_SOUND( "scientist/scream08.wav" );
	PRECACHE_SOUND( "scientist/scream09.wav" );
#endif
}

int CShotgun::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "buckshot";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "buckshot", BUCKSHOT_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = SHOTGUN_MAX_CLIP;
	p->iSlot     = 2;
	p->iPosition = 1;
	p->iFlags    = 0;
	p->iId = m_iId = WEAPON_SHOTGUN;
	p->iWeight     = SHOTGUN_WEIGHT;

	return 1;
}

static inline BOOL FFixShotgunReloadDesyncEnabled( void )
{
#ifndef CLIENT_DLL
	return g_pGameRules && g_pGameRules->FFixShotgunReloadDesync();
#else
	return FALSE;
#endif
}

BOOL CShotgun::Deploy()
{
	m_fInAttack = 0;
	m_flCrateTime = 0;
	return DefaultDeploy( "models/v_shotgun.mdl", "models/p_shotgun.mdl", SHOTGUN_DRAW, "shotgun" );
}

void CShotgun::Holster( int skiplocal  )
{
	if ( FFixShotgunReloadDesyncEnabled() )
	{
		m_fInSpecialReload = 0;
		m_flPumpTime       = 0;
	}
	StopChargeSound();
	m_fInAttack = 0;
	m_flCrateTime = 0;
	CBasePlayerWeapon::Holster( skiplocal );
}

void CShotgun::StopChargeSound( void )
{
#ifndef CLIENT_DLL
	if ( m_flCrateTime != 0 )
		STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, SG_CHARGE_SOUND );
#endif
}

BOOL CShotgun::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CShotgun::CanHolster( void )
{
	return m_flCrateTime == 0;
}

BOOL CShotgun::CanShoot( int iAmmo )
{
	BOOL bUnderwater = m_pPlayer->pev->waterlevel == 3;
	if ( !bUnderwater && ( m_iClip >= iAmmo || ( m_iClip > 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 ) ) )
		return TRUE;

	if ( !bUnderwater && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
	{
		m_fInAttack = iAmmo;
		if ( m_fInSpecialReload == 0 || m_flTimeWeaponIdle <= UTIL_WeaponTimeBase() )
			Reload();
		return FALSE;
	}

	m_fInAttack = 0;
	PlayEmptySound();
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.15;
	if ( FFixShotgunReloadDesyncEnabled() )
	{
		m_fInSpecialReload = 0;
		m_flPumpTime       = 0;
	}
	return FALSE;
}

float CShotgun::Spend( int iAmmo )
{
	const int iSpent = min( m_iClip, iAmmo );
	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = NORMAL_GUN_FLASH;
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
	m_fInAttack = 0;
	m_fInSpecialReload = 0;
	m_flPumpTime       = 0;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );
	return 1.0f - (float)iSpent / iAmmo;
}

void CShotgun::Shot( int iAnim, int iSkipLocal )
{
	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( iAnim, iSkipLocal );
	if ( m_iClip != 0 )
	{
		m_flPumpTime       = gpGlobals->time + 0.2;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5.0;
	}
	else
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.75;
}

void CShotgun::PrimaryAttack()
{
	BOOL bPowerUp = HasPowerUp();
	if ( !CanShoot( SG_SCI_AMMO ) )
		return;
	Spend( SG_SCI_AMMO );
	Shot( SHOTGUN_FIRE, 1 );

	const float flRefire  = bPowerUp ? SG_POWER_REFIRE : 0.375f;
	m_flNextPrimaryAttack = GetNextAttackDelay( flRefire );
	if ( m_flNextPrimaryAttack < UTIL_WeaponTimeBase() )
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flRefire;

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/sbarrel1.wav", 0.95, ATTN_NORM );
	if ( bPowerUp )
	{
		PowerUpAttack attack( m_pPlayer, SG_RUNNER_ENERGY );
		LaunchRunner();
	}
	else
		LaunchSci();
#endif
}

void CShotgun::SecondaryAttack( void )
{
	if ( HasPowerUp() )
		StartCrate();
	else
		FireSuit();
}

void CShotgun::FireSuit( void )
{
	if ( !CanShoot( SG_HEV_AMMO ) )
		return;
	const float flWeaken = Spend( SG_HEV_AMMO );
	Shot( SHOTGUN_FIRE, 1 );

	m_flNextPrimaryAttack   = UTIL_WeaponTimeBase() + 0.375;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.5;

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/sbarrel1.wav", 0.95, ATTN_NORM );
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecDir = gpGlobals->v_forward;
	CBaseEntity *pSuit = CBaseEntity::Create( "shotgun_hev", m_pPlayer->GetGunPosition() + vecDir * 8, g_vecZero, m_pPlayer->edict() );
	if ( pSuit )
	{
		pSuit->pev->fuser2  = flWeaken;
		pSuit->pev->velocity = vecDir * SG_HEV_SPEED;
		pSuit->pev->movedir  = vecDir;
		pSuit->pev->angles   = UTIL_VecToAngles( vecDir );
		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMFOLLOW );
		WRITE_SHORT( pSuit->entindex() );
		WRITE_SHORT( g_iSgSmokeSprite );
		WRITE_BYTE( 6 );
		WRITE_BYTE( 6 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 140 );
		WRITE_BYTE( 40 );
		WRITE_BYTE( 200 );
		MESSAGE_END();
	}
	m_pPlayer->pev->velocity = m_pPlayer->pev->velocity - vecDir * SG_HEV_RECOIL;
	m_pPlayer->pev->punchangle.x -= 5;
#endif
}

void CShotgun::StartCrate( void )
{
	if ( !CanShoot( SG_CRATE_AMMO ) )
		return;
	m_flCrateWeaken = Spend( SG_CRATE_AMMO );

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + SG_CRATE_CHARGE;
	m_flNextPrimaryAttack     = UTIL_WeaponTimeBase() + SG_CRATE_CHARGE + SG_POWER_REFIRE;
	m_flNextSecondaryAttack   = UTIL_WeaponTimeBase() + SG_CRATE_CHARGE + SG_POWER_REFIRE;
	m_flTimeWeaponIdle        = UTIL_WeaponTimeBase() + SG_CRATE_CHARGE + 0.75;

#ifndef CLIENT_DLL
	m_flCrateTime  = gpGlobals->time + SG_CRATE_CHARGE;
	m_flCrateSound = gpGlobals->time + 0.1;
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "debris/beamstart4.wav", 0.8, ATTN_NORM );
	EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, SG_CHARGE_SOUND, 0.9, ATTN_NORM, 0, 90 );
#else
	if ( g_runfuncs )
		HUD_StartCrateCharge();
#endif
}

#ifndef CLIENT_DLL
void CShotgun::LaunchSci( void )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecDir     = gpGlobals->v_forward;
	CBaseEntity *pSci = CBaseEntity::Create( "shotgun_sci", m_pPlayer->GetGunPosition() + Vector( 0, 0, SG_DIVE_BODY ), g_vecZero, m_pPlayer->edict() );
	if ( pSci )
	{
		SgFlight_Start( pSci->pev );
		pSci->pev->velocity = vecDir * SG_SCI_SPEED + Vector( 0, 0, SG_SCI_LIFT );
		( (CShotgunSci *)pSci )->Aim();
	}
	m_pPlayer->pev->velocity = m_pPlayer->pev->velocity - vecDir * SG_SCI_RECOIL;
	m_pPlayer->pev->punchangle.x -= 5;
}

void CShotgun::LaunchRunner( void )
{
	const float flYaw = m_pPlayer->pev->v_angle.y;
	UTIL_MakeVectors( Vector( 0, flYaw, 0 ) );
	Vector vecForward = gpGlobals->v_forward;
	const Vector vecGun = m_pPlayer->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( vecGun, vecGun + vecForward * 16, ignore_monsters, m_pPlayer->edict(), &tr );
	const Vector vecSpot = SgFlight_Spot( tr.flFraction < 1.0f ? vecGun : vecGun + vecForward * 16, m_pPlayer->edict() );

	CShotgunRunner *pRunner = (CShotgunRunner *)CBaseEntity::Create( "shotgun_runner", vecSpot, Vector( 0, flYaw, 0 ), m_pPlayer->edict() );
	if ( pRunner )
	{
		pRunner->m_hShooter = m_pPlayer;
		SgFlight_Start( pRunner->pev );
		pRunner->Jump( vecForward, SG_RUN_LEAP, SG_RUN_LEAP_UP );
		SgFlight_Aim( pRunner->pev );
	}
}

void CShotgun::ItemPreFrame( void )
{
	if ( m_flCrateTime == 0 )
		return;
	if ( gpGlobals->time < m_flCrateTime )
	{
		if ( gpGlobals->time >= m_flCrateSound )
		{
			m_flCrateSound  = gpGlobals->time + 0.1;
			const float f   = 1.0f - ( m_flCrateTime - gpGlobals->time ) / SG_CRATE_CHARGE;
			const int pitch = 90 + (int)( 160 * f );
			EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, SG_CHARGE_SOUND, 0.9, ATTN_NORM, SND_CHANGE_PITCH, pitch );
		}
		return;
	}
	StopChargeSound();
	m_flCrateTime = 0;
	if ( !m_pPlayer->IsAlive() || m_pPlayer->pev->waterlevel == 3 )
		return;

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = NORMAL_GUN_FLASH;
	Shot( SHOTGUN_FIRE2, 0 );
	MESSAGE_BEGIN( MSG_ONE, SVC_WEAPONANIM, NULL, m_pPlayer->pev );
	WRITE_BYTE( SHOTGUN_FIRE2 );
	WRITE_BYTE( pev->body );
	MESSAGE_END();
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( m_iClip ? 5.0 : 0.75 );
	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + SG_POWER_REFIRE;
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/dbarrel1.wav", 1.0, ATTN_NORM );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecDir = gpGlobals->v_forward;
	PowerUpAttack attack( m_pPlayer, SG_CRATE_ENERGY );
	CShotgunCrate *pCrate = (CShotgunCrate *)CBaseEntity::Create( "shotgun_crate", m_pPlayer->GetGunPosition() + vecDir * 6, g_vecZero, m_pPlayer->edict() );
	if ( pCrate )
	{
		pCrate->m_hShooter     = m_pPlayer;
		pCrate->m_flWeaken     = m_flCrateWeaken;
		pCrate->pev->velocity = vecDir * SG_CRATE_SPEED + Vector( 0, 0, SG_CRATE_LIFT );
	}
	m_pPlayer->pev->velocity = m_pPlayer->pev->velocity - vecDir * SG_CRATE_RECOIL;
	m_pPlayer->pev->punchangle.x -= 10;
}
#endif

void CShotgun::Reload( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_iClip == SHOTGUN_MAX_CLIP )
		return;

	if ( m_flNextPrimaryAttack > UTIL_WeaponTimeBase() )
		return;

	if ( m_fInSpecialReload == 0 )
	{
		if ( FFixShotgunReloadDesyncEnabled() )
		{
			m_flPumpTime = 0;
		}
		SendWeaponAnim( SHOTGUN_START_RELOAD );
		m_fInSpecialReload        = 1;
		m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.3;
		m_flTimeWeaponIdle        = UTIL_WeaponTimeBase() + 0.3;
		m_flNextPrimaryAttack     = GetNextAttackDelay( 0.5 );
		m_flNextSecondaryAttack   = UTIL_WeaponTimeBase() + 0.5;
		return;
	}
	else if ( m_fInSpecialReload == 1 )
	{
		if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
			return;
		m_fInSpecialReload = 2;

		if ( RANDOM_LONG( 0, 1 ) )
			EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/reload1.wav", 1, ATTN_NORM, 0, 85 + RANDOM_LONG( 0, 0x1f ) );
		else
			EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/reload3.wav", 1, ATTN_NORM, 0, 85 + RANDOM_LONG( 0, 0x1f ) );

		SendWeaponAnim( SHOTGUN_RELOAD );

		m_flNextReload     = UTIL_WeaponTimeBase() + 0.25;
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 0.25;
	}
	else
	{
		m_iClip += 1;
		m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] -= 1;
		m_fInSpecialReload = 1;
	}
}

void CShotgun::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if ( m_flTimeWeaponIdle < UTIL_WeaponTimeBase() )
	{
		if ( m_iClip == 0 && m_fInSpecialReload == 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
		{
			Reload();
		}
		else if ( m_fInSpecialReload != 0 )
		{
			if ( m_iClip != SHOTGUN_MAX_CLIP && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] )
			{
				Reload();
			}
			else
			{
				SendWeaponAnim( SHOTGUN_PUMP );

				EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/scock1.wav", 1, ATTN_NORM, 0, 95 + RANDOM_LONG( 0, 0x1f ) );
				m_fInSpecialReload = 0;
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 1.5;
			}
		}
		else
		{
			int iAnim;
			float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
			if ( flRand <= 0.8 )
			{
				iAnim              = SHOTGUN_IDLE_DEEP;
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 60.0 / 12.0 );
			}
			else if ( flRand <= 0.95 )
			{
				iAnim              = SHOTGUN_IDLE;
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 20.0 / 9.0 );
			}
			else
			{
				iAnim              = SHOTGUN_IDLE4;
				m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + ( 20.0 / 9.0 );
			}
			SendWeaponAnim( iAnim );
		}
	}
}

void CShotgun::ItemPostFrame( void )
{
	if ( m_flPumpTime && m_flPumpTime < gpGlobals->time )
	{
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/scock1.wav", 1, ATTN_NORM, 0, 95 + RANDOM_LONG( 0, 0x1f ) );
		m_flPumpTime = 0;
	}

	if ( m_fInAttack && m_flCrateTime == 0 )
	{
		const int iNeed = m_fInAttack;
		const int iHave = m_iClip + m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType];
		if ( m_pPlayer->pev->waterlevel == 3 || iHave <= 0 )
			m_fInAttack = 0;
		else if ( m_iClip >= min( iNeed, iHave ) && ( iNeed == SG_SCI_AMMO ? m_flNextPrimaryAttack : m_flNextSecondaryAttack ) <= UTIL_WeaponTimeBase() )
		{
			m_fInAttack = 0;
			if ( iNeed == SG_SCI_AMMO )
				PrimaryAttack();
			else
				SecondaryAttack();
			return;
		}
	}

	if ( ( m_iClip == 0 || m_iClip < m_fInAttack ) && m_flCrateTime == 0 && m_flNextPrimaryAttack <= UTIL_WeaponTimeBase() &&
	     ( m_fInSpecialReload == 0 || m_flTimeWeaponIdle <= UTIL_WeaponTimeBase() ) )
		Reload();

	CBasePlayerWeapon::ItemPostFrame();
}

#ifndef CLIENT_DLL

TYPEDESCRIPTION CShotgun::m_SaveData[] =
    {
        DEFINE_FIELD( CShotgun, m_flNextReload, FIELD_TIME ),
        DEFINE_FIELD( CShotgun, m_fInSpecialReload, FIELD_INTEGER ),
        DEFINE_FIELD( CShotgun, m_flNextReload, FIELD_TIME ),
        DEFINE_FIELD( CShotgun, m_flPumpTime, FIELD_TIME ),
};
IMPLEMENT_SAVERESTORE( CShotgun, CBasePlayerWeapon );

#endif
