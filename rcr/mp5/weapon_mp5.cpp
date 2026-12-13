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
#include "rcr/mp5/weapon_mp5.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "ai/soundent.h"
#include "gameplay/gamerules.h"

#define MP5_BLASTER_AMMO    1
#define MP5_BLASTER_REFIRE  0.05f
#define MP5_BLASTER_DAMAGE  25.0f
#define MP5_BOUNCY_AMMO     2
#define MP5_BOUNCY_REFIRE   0.075f
#define MP5_BOUNCY_DAMAGE   30.0f
#define MP5_BOUNCY_BOUNCES  5
#define MP5_BOLT_SPEED      2000.0f
#define MP5_BOLT_LIFE       30.0f
#define MP5_SPLASH_DAMAGE   50.0f
#define MP5_SPLASH_RADIUS   200.0f
#define MP5_PULSE_AMMO      5
#define MP5_PULSE_CHARGE    0.5f
#define MP5_BOUNCY_ENERGY   2
#define MP5_PULSE_ENERGY    20
#define MP5_PULSE_SPEED     2000.0f
#define MP5_PULSE_DAMAGE    160.0f
#define MP5_PULSE_RADIUS    200.0f
#define MP5_PULSE_FALLOFF   4.0f

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#else
static int s_iTrailSprite;
static int s_iBlastSprite;

const char *Mp5_KillName( entvars_t *pevInflictor )
{
	return NULL;
}

class CMP5Bolt : public CBaseEntity
{
  public:
	void Spawn( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void EXPORT DieThink( void ) { UTIL_Remove( this ); }
	void Blast( void );
	void Trail( void );

	EHANDLE m_hShooter;
	int m_iBounces;
	float m_flWeaken;
};

LINK_ENTITY_TO_CLASS( mp5_blaster, CMP5Bolt );
LINK_ENTITY_TO_CLASS( mp5_bouncy, CMP5Bolt );
LINK_ENTITY_TO_CLASS( mp5_pulse, CMP5Bolt );
LINK_ENTITY_TO_CLASS( mp5_gas, CMP5Bolt );

void CMP5Bolt::Spawn( void )
{
	BOOL bBouncy = FClassnameIs( pev, "mp5_bouncy" );
	pev->movetype = bBouncy ? MOVETYPE_BOUNCEMISSILE : MOVETYPE_FLY;
	pev->solid    = SOLID_BBOX;
	m_iBounces    = bBouncy ? MP5_BOUNCY_BOUNCES : 0;

	SET_MODEL( ENT( pev ), "sprites/hotglow.spr" );
	pev->rendermode = kRenderTransAdd;
	pev->renderamt  = 255;
	pev->scale      = FClassnameIs( pev, "mp5_pulse" ) ? 1.6 : 0.25;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );

	SetTouch( &CMP5Bolt::HitTouch );
	SetThink( &CMP5Bolt::DieThink );
	pev->nextthink = gpGlobals->time + MP5_BOLT_LIFE;
}

void CMP5Bolt::Trail( void )
{
	BOOL bBouncy = FClassnameIs( pev, "mp5_bouncy" );
	BOOL bPulse  = FClassnameIs( pev, "mp5_pulse" );
	pev->rendercolor = bBouncy ? Vector( 90, 255, 90 ) : bPulse ? Vector( 200, 110, 255 ) : Vector( 80, 160, 255 );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( entindex() );
	WRITE_SHORT( s_iTrailSprite );
	WRITE_BYTE( 1 );
	WRITE_BYTE( bPulse ? 16 : 3 );
	WRITE_BYTE( (int)pev->rendercolor.x );
	WRITE_BYTE( (int)pev->rendercolor.y );
	WRITE_BYTE( (int)pev->rendercolor.z );
	WRITE_BYTE( 220 );
	MESSAGE_END();
}

void CMP5Bolt::HitTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	if ( FClassnameIs( pev, "mp5_gas" ) && pOther->pev->takedamage != DAMAGE_NO &&
	     ( pOther->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) && pOther->IsAlive() )
	{
		Blast();
		return;
	}
	if ( FClassnameIs( pev, "mp5_pulse" ) )
	{
		Blast();
		return;
	}

	if ( FClassnameIs( pev, "mp5_gas" ) )
	{
		UTIL_Remove( this );
		return;
	}
	entvars_t *pevAttacker = (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev;
	if ( pOther->pev->takedamage != DAMAGE_NO )
	{
		TraceResult tr = UTIL_GetGlobalTrace();
		ClearMultiDamage();
		pOther->TraceAttack( pevAttacker, ( FClassnameIs( pev, "mp5_bouncy" ) ? MP5_BOUNCY_DAMAGE : MP5_BLASTER_DAMAGE ) * ( 1.0f - m_flWeaken ),
		                     pev->velocity.Normalize(), &tr, DMG_ENERGYBEAM );
		ApplyMultiDamage( pev, pevAttacker );
	}
	else if ( pOther->IsBSPModel() && m_iBounces > 0 )
	{
		m_iBounces--;
		pev->owner = NULL;
		return;
	}

	SetTouch( NULL );
	UTIL_Remove( this );
}

void CMP5Bolt::Blast( void )
{
	SetTouch( NULL );
	const BOOL bSplash = FClassnameIs( pev, "mp5_gas" );
	const float flRadius = bSplash ? MP5_SPLASH_RADIUS : MP5_PULSE_RADIUS;
	Vector vecCenter = pev->origin - pev->velocity.Normalize() * 4;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecCenter );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z + flRadius * 2.5 );
	WRITE_SHORT( s_iBlastSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 32 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 110 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
	UTIL_EmitAmbientSound( ENT( 0 ), vecCenter, "weapons/electro4.wav", 0.9, ATTN_NORM, 0, PITCH_NORM );

	entvars_t *pevAttacker = (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev;
	CBaseEntity *pEntity   = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, flRadius ) ) != NULL )
	{
		if ( pEntity->pev->takedamage == DAMAGE_NO || ( pEntity->pev->effects & EF_NODRAW ) )
			continue;
		Vector vecNear = vecCenter;
		for ( int i = 0; i < 3; i++ )
			vecNear[i] = vecNear[i] < pEntity->pev->absmin[i] ? pEntity->pev->absmin[i]
			             : vecNear[i] > pEntity->pev->absmax[i] ? pEntity->pev->absmax[i]
			                                                     : vecNear[i];
		TraceResult tr;
		UTIL_TraceLine( vecCenter, pEntity->Center(), ignore_monsters, NULL, &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEntity->edict() )
			continue;
		float flDamage = bSplash ? MP5_SPLASH_DAMAGE : MP5_PULSE_DAMAGE * ( 1.0f - pow( ( vecNear - vecCenter ).Length() / flRadius, MP5_PULSE_FALLOFF ) );
		if ( flDamage > 0 )
			pEntity->TakeDamage( pev, pevAttacker, flDamage * ( 1.0f - m_flWeaken ), DMG_ENERGYBEAM );
	}
	UTIL_Remove( this );
}
#endif

enum mp5_e
{
	MP5_LONGIDLE = 0,
	MP5_IDLE1,
	MP5_LAUNCH,
	MP5_RELOAD,
	MP5_DEPLOY,
	MP5_FIRE1,
	MP5_FIRE2,
	MP5_FIRE3,
};

LINK_ENTITY_TO_CLASS( weapon_mp5, CMP5 );
LINK_ENTITY_TO_CLASS( weapon_9mmAR, CMP5 );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_9mmAR, 400 );
#endif

int CMP5::SecondaryAmmoIndex( void )
{
	return m_iSecondaryAmmoType;
}

void CMP5::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_9mmAR" );
	Precache();
	SET_MODEL( ENT( pev ), "models/w_9mmAR.mdl" );
	m_iId = WEAPON_MP5;

	m_iDefaultAmmo = gpGlobals->maxClients > 1 ? MP5_MAX_CLIP : MP5_DEFAULT_GIVE;

	FallInit();
}

void CMP5::Precache( void )
{
	PRECACHE_MODEL( "models/v_9mmAR.mdl" );
	PRECACHE_MODEL( "models/w_9mmAR.mdl" );
	PRECACHE_MODEL( "models/p_9mmAR.mdl" );

	m_iShell = PRECACHE_MODEL( "models/shell.mdl" );

	PRECACHE_MODEL( "models/grenade.mdl" );

	PRECACHE_MODEL( "models/w_9mmARclip.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "items/clipinsert1.wav" );
	PRECACHE_SOUND( "items/cliprelease1.wav" );

	PRECACHE_SOUND( "weapons/hks1.wav" );
	PRECACHE_SOUND( "weapons/hks2.wav" );
	PRECACHE_SOUND( "weapons/hks3.wav" );

	PRECACHE_SOUND( "weapons/glauncher.wav" );
	PRECACHE_SOUND( "weapons/glauncher2.wav" );

	PRECACHE_SOUND( "weapons/357_cock1.wav" );

#ifndef CLIENT_DLL
	PRECACHE_MODEL( "sprites/hotglow.spr" );
	s_iTrailSprite = PRECACHE_MODEL( "sprites/smoke.spr" );
	s_iBlastSprite = PRECACHE_MODEL( "sprites/shockwave.spr" );
	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "debris/beamstart4.wav" );
#endif
}

int CMP5::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "9mm";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "9mm", _9MM_MAX_CARRY );
	p->pszAmmo2  = "ARgrenades";
	p->iMaxAmmo2 = WEAPON_GET_MAX_AMMO( "ARgrenades", M203_GRENADE_MAX_CARRY );
	p->iMaxClip  = MP5_MAX_CLIP;
	p->iSlot     = 2;
	p->iPosition = 0;
	p->iFlags    = 0;
	p->iId = m_iId = WEAPON_MP5;
	p->iWeight     = MP5_WEIGHT;

	return 1;
}

BOOL CMP5::Deploy()
{
	m_flPulseTime = 0;
	return DefaultDeploy( "models/v_9mmAR.mdl", "models/p_9mmAR.mdl", MP5_DEPLOY, "mp5" );
}

BOOL CMP5::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CMP5::CanHolster( void )
{
	return m_flPulseTime == 0;
}

void CMP5::Holster( int skiplocal  )
{
	m_fInReload   = FALSE;
	m_flPulseTime = 0;
	CBasePlayerWeapon::Holster( skiplocal );
}

BOOL CMP5::CanShoot( int iAmmo )
{
	BOOL bUnderwater = m_pPlayer->pev->waterlevel == 3;
	if ( !bUnderwater && ( m_iClip >= iAmmo || ( m_iClip > 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 ) ) )
		return TRUE;

	if ( !bUnderwater && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
		Reload();
	else
		PlayEmptySound();

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.15;
	return FALSE;
}

void CMP5::PrimaryAttack()
{
	BOOL bBouncy = HasPowerUp();
	int iAmmo    = bBouncy ? MP5_BOUNCY_AMMO : MP5_BLASTER_AMMO;
	if ( !CanShoot( iAmmo ) )
		return;

	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = NORMAL_GUN_FLASH;
	const int iSpent     = min( m_iClip, iAmmo );
	const float flWeaken = 1.0f - (float)iSpent / iAmmo;
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( MP5_FIRE1 + UTIL_SharedRandomLong( m_pPlayer->random_seed, 0, 2 ), 1 );

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	float flRefire        = bBouncy ? MP5_BOUNCY_REFIRE : MP5_BLASTER_REFIRE;
	m_flNextPrimaryAttack = GetNextAttackDelay( flRefire );
	if ( m_flNextPrimaryAttack < UTIL_WeaponTimeBase() )
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.25;
	m_flTimeWeaponIdle      = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, RANDOM_LONG( 0, 1 ) ? "weapons/hks1.wav" : "weapons/hks2.wav", 0.9, ATTN_NORM );
	PowerUpAttack attack( m_pPlayer, bBouncy ? MP5_BOUNCY_ENERGY : 0 );
	ShootBolt( bBouncy ? "mp5_bouncy" : "mp5_blaster", MP5_BOLT_SPEED, flWeaken );
	float &flPitchKick = m_pPlayer->pev->punchangle.x;
	if ( flPitchKick > -1.0f )
		flPitchKick = max( -1.0f, flPitchKick - 1.0f );
#endif
}

void CMP5::SecondaryAttack( void )
{
	if ( HasPowerUp() )
		StartPulse();
	else
		ExplosiveBlaster();
}

void CMP5::ExplosiveBlaster( void )
{
	if ( !CanShoot( 1 ) )
		return;

	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], 1 );
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash = NORMAL_GUN_FLASH;
	m_pPlayer->pev->effects = (int)m_pPlayer->pev->effects | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( MP5_FIRE1, 1 );
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.25;
	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 5;

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/hks1.wav", 0.9, ATTN_NORM );
	ShootBolt( "mp5_gas", MP5_BOLT_SPEED, 0 );
#endif
}

void CMP5::StartPulse( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType] <= 0 )
	{
		PlayEmptySound();
		m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.15;
		return;
	}
	if ( !CanShoot( MP5_PULSE_AMMO ) )
		return;

	const int iSpent = min( m_iClip, MP5_PULSE_AMMO );
	m_flPulseWeaken  = 1.0f - (float)iSpent / MP5_PULSE_AMMO;
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iSpent );
	m_pPlayer->m_rgAmmo[m_iSecondaryAmmoType]--;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + MP5_PULSE_CHARGE;
	m_flNextPrimaryAttack     = UTIL_WeaponTimeBase() + MP5_PULSE_CHARGE + 0.25;
	m_flNextSecondaryAttack   = UTIL_WeaponTimeBase() + MP5_PULSE_CHARGE + 0.25;
	m_flTimeWeaponIdle        = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );

#ifndef CLIENT_DLL
	m_flPulseTime = gpGlobals->time + MP5_PULSE_CHARGE;
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "debris/beamstart4.wav", 0.8, ATTN_NORM );
#endif
}

#ifndef CLIENT_DLL
void CMP5::ShootBolt( const char *pszClass, float flSpeed, float flWeaken )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecDir = gpGlobals->v_forward;

	CMP5Bolt *pBolt = (CMP5Bolt *)CBaseEntity::Create( (char *)pszClass, m_pPlayer->GetGunPosition(), g_vecZero, m_pPlayer->edict() );
	if ( pBolt )
	{
		pBolt->m_hShooter     = m_pPlayer;
		pBolt->m_flWeaken     = flWeaken;
		pBolt->pev->velocity = vecDir * flSpeed;
		pBolt->Trail();
	}
}

void CMP5::ItemPreFrame( void )
{
	if ( m_flPulseTime == 0 || gpGlobals->time < m_flPulseTime )
		return;
	m_flPulseTime = 0;
	if ( !m_pPlayer->IsAlive() || m_pPlayer->pev->waterlevel == 3 )
		return;

	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = NORMAL_GUN_FLASH;
	m_pPlayer->pev->effects    = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( MP5_FIRE1, 0 );
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/glauncher.wav", 0.9, ATTN_NORM );
	PowerUpAttack attack( m_pPlayer, MP5_PULSE_ENERGY );
	ShootBolt( "mp5_pulse", MP5_PULSE_SPEED, m_flPulseWeaken );
	m_pPlayer->pev->punchangle.x -= 5;
}
#endif

void CMP5::Reload( void )
{
	if ( m_pPlayer->ammo_9mm <= 0 )
		return;

	DefaultReload( MP5_MAX_CLIP, MP5_RELOAD, 0.75 );
}

void CMP5::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_5DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:
		iAnim = MP5_LONGIDLE;
		break;

	default:
	case 1:
		iAnim = MP5_IDLE1;
		break;
	}

	SendWeaponAnim( iAnim );

	m_flTimeWeaponIdle = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}
