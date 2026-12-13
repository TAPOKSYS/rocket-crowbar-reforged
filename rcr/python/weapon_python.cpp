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

#include "weapons/weapon_base.h"
#include "rcr/python/weapon_python.h"
#include "ai/monsters.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#ifndef CLIENT_DLL
#include "core/decals.h"
#endif

#define PYTHON_BOLT_AMMO     1
#define PYTHON_BOLT_REFIRE   0.5f
#define PYTHON_FLASH_REFIRE  0.25f
#define PYTHON_FLASH_ENERGY  8
#define PYTHON_BALL_ENERGY   25
#define PYTHON_BOLT_DAMAGE   55.0f
#define PYTHON_SPLASH_DAMAGE 40.0f
#define PYTHON_SPLASH_RADIUS 128.0f

#define PYTHON_CHAIN_AMMO   1
#define PYTHON_CHAIN_REFIRE 1.0f
#define PYTHON_CHAIN_DAMAGE 75.0f
#define PYTHON_CHAIN_REACH  384.0f
#define PYTHON_CHAIN_JUMPS  3

#define PYTHON_BALL_AMMO   6
#define PYTHON_BALL_REFIRE 0.25f
#define PYTHON_BALL_SPEED  1000.0f
#define PYTHON_BALL_LIFE   30.0f
#define PYTHON_BALL_DAMAGE 150.0f
#define PYTHON_BALL_RADIUS 140.0f

#ifdef CLIENT_DLL
int HUD_HasPowerUp( void );
#else
class CPythonDot : public CBaseEntity
{
  public:
	void Spawn( void )
	{
		pev->movetype   = MOVETYPE_NONE;
		pev->solid      = SOLID_NOT;
		pev->rendermode = kRenderGlow;
		pev->renderfx   = kRenderFxNoDissipation;
		pev->renderamt  = 255;
		pev->scale      = 0.5;
		SET_MODEL( ENT( pev ), "sprites/laserdot.spr" );
		UTIL_SetOrigin( pev, pev->origin );
	}
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
};
LINK_ENTITY_TO_CLASS( python_dot, CPythonDot );

static int s_iBoltSprite;
static int s_iRingSprite;
static const char *s_pszAttack;

static BOOL PythonCanHurt( CBaseEntity *pEntity )
{
	return pEntity->pev->takedamage != DAMAGE_NO && !( pEntity->pev->effects & EF_NODRAW );
}

static BOOL PythonSees( const Vector &vecFrom, CBaseEntity *pEntity )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, pEntity->Center(), ignore_monsters, NULL, &tr );
	return tr.flFraction >= 1.0 || tr.pHit == pEntity->edict();
}

static void PythonBeamTail( int iWidth, int iNoise )
{
	WRITE_SHORT( s_iBoltSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 10 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( iNoise );
	WRITE_BYTE( 120 );
	WRITE_BYTE( 180 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 230 );
	WRITE_BYTE( 20 );
	MESSAGE_END();
}

static void PythonArc( const Vector &vecFrom, const Vector &vecTo )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecFrom.x );
	WRITE_COORD( vecFrom.y );
	WRITE_COORD( vecFrom.z );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	PythonBeamTail( 15, 35 );
}

static void PythonSplash( const Vector &vecCenter, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage,
                          float flRadius, float flFalloff, CBaseEntity *pSkip )
{
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, flRadius ) ) != NULL )
	{
		if ( pEntity == pSkip || !PythonCanHurt( pEntity ) || !PythonSees( vecCenter, pEntity ) )
			continue;
		float flAmount = flDamage;
		if ( flFalloff > 0 )
			flAmount *= 1.0f - pow( ( pEntity->Center() - vecCenter ).Length() / flRadius, flFalloff );
		if ( flAmount <= 0 )
			continue;
		PythonArc( vecCenter, pEntity->Center() );
		pEntity->TakeDamage( pevInflictor, pevAttacker, flAmount, DMG_SHOCK | DMG_NEVERGIB );
	}
}

static void PythonChain( CBaseEntity *pFirst, Vector vecFrom, CBasePlayer *pShooter )
{
	CBaseEntity *pHit[PYTHON_CHAIN_JUMPS + 1] = { pFirst };

	for ( int iJump = 1; iJump <= PYTHON_CHAIN_JUMPS; iJump++ )
	{
		CBaseEntity *pBest   = NULL;
		float flBest         = PYTHON_CHAIN_REACH;
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecFrom, PYTHON_CHAIN_REACH ) ) != NULL )
		{
			if ( pEntity == pShooter || !( pEntity->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
				continue;
			if ( !PythonCanHurt( pEntity ) || !pEntity->IsAlive() || !PythonSees( vecFrom, pEntity ) )
				continue;
			if ( pEntity->IsPlayer() && g_pGameRules->PlayerRelationship( pShooter, pEntity ) == GR_TEAMMATE )
				continue;
			BOOL bDone = FALSE;
			for ( int i = 0; i < iJump; i++ )
				bDone = bDone || pHit[i] == pEntity;
			float flDist = ( pEntity->Center() - vecFrom ).Length();
			if ( !bDone && flDist <= flBest )
			{
				pBest  = pEntity;
				flBest = flDist;
			}
		}
		if ( !pBest )
			return;

		pHit[iJump]  = pBest;
		Vector vecTo = pBest->Center();
		PythonArc( vecFrom, vecTo );
		vecFrom = vecTo;
		pBest->TakeDamage( pShooter->pev, pShooter->pev, PYTHON_CHAIN_DAMAGE, DMG_SHOCK | DMG_NEVERGIB );
	}
}

class CPythonBall : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void EXPORT FlyThink( void );
	void Blast( void );

	EHANDLE m_hShooter;
	float m_flDie;
	float m_flWeaken;
};

LINK_ENTITY_TO_CLASS( python_ball, CPythonBall );

void CPythonBall::Precache( void )
{
	PRECACHE_MODEL( "sprites/xspark1.spr" );
	PRECACHE_SOUND( "weapons/electro4.wav" );
	s_iRingSprite = PRECACHE_MODEL( "sprites/shockwave.spr" );
}

void CPythonBall::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "python_ball" );
	pev->movetype  = MOVETYPE_FLY;
	pev->solid     = SOLID_BBOX;

	SET_MODEL( ENT( pev ), "sprites/xspark1.spr" );
	pev->rendermode  = kRenderTransAdd;
	pev->rendercolor = Vector( 120, 180, 255 );
	pev->renderamt   = 255;
	pev->scale       = 1.0;
	pev->effects     = EF_BRIGHTLIGHT;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );

	m_flDie = gpGlobals->time + PYTHON_BALL_LIFE;
	SetTouch( &CPythonBall::HitTouch );
	SetThink( &CPythonBall::FlyThink );
	pev->nextthink = gpGlobals->time + 0.05;
}

void CPythonBall::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05;
	pev->frame     = ( (int)pev->frame + 1 ) % MODEL_FRAMES( pev->modelindex );
	if ( gpGlobals->time >= m_flDie )
		Blast();
}

void CPythonBall::HitTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	Blast();
}

void CPythonBall::Blast( void )
{
	SetTouch( NULL );
	SetThink( NULL );
	Vector vecCenter = pev->origin - pev->velocity.Normalize() * 8;

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecCenter );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z );
	WRITE_COORD( vecCenter.x );
	WRITE_COORD( vecCenter.y );
	WRITE_COORD( vecCenter.z + PYTHON_BALL_RADIUS * 2.5 );
	WRITE_SHORT( s_iRingSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 24 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 120 );
	WRITE_BYTE( 180 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/electro4.wav", 1, ATTN_NORM );

	entvars_t *pevAttacker = (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev;
	PythonSplash( vecCenter, pev, pevAttacker, PYTHON_BALL_DAMAGE * ( 1.0f - m_flWeaken ), PYTHON_BALL_RADIUS, 2.0f, NULL );
	UTIL_Remove( this );
}

const char *Python_KillName( entvars_t *pevInflictor )
{
	if ( !pevInflictor )
		return NULL;
	if ( FClassnameIs( pevInflictor, "python_ball" ) )
		return "python_ball";
	return ( pevInflictor->flags & FL_CLIENT ) ? s_pszAttack : NULL;
}
#endif

enum python_e
{
	PYTHON_IDLE1 = 0,
	PYTHON_FIDGET,
	PYTHON_FIRE1,
	PYTHON_RELOAD,
	PYTHON_HOLSTER,
	PYTHON_DRAW,
	PYTHON_IDLE2,
	PYTHON_IDLE3
};

LINK_ENTITY_TO_CLASS( weapon_python, CPython );
LINK_ENTITY_TO_CLASS( weapon_357, CPython );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_357, 500 );
#endif

int CPython::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "357";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "357", _357_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = PYTHON_MAX_CLIP;
	p->iFlags    = 0;
	p->iSlot     = 1;
	p->iPosition = 1;
	p->iId = m_iId = WEAPON_PYTHON;
	p->iWeight     = PYTHON_WEIGHT;

	return 1;
}

void CPython::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_357" );
	Precache();
	m_iId = WEAPON_PYTHON;
	SET_MODEL( ENT( pev ), "models/w_357.mdl" );

	m_iDefaultAmmo = PYTHON_DEFAULT_GIVE;

	FallInit();
}

void CPython::Precache( void )
{
	PRECACHE_MODEL( "models/v_357.mdl" );
	PRECACHE_MODEL( "models/w_357.mdl" );
	PRECACHE_MODEL( "models/p_357.mdl" );

	PRECACHE_MODEL( "models/w_357ammobox.mdl" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );

	PRECACHE_SOUND( "weapons/357_reload1.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );
	PRECACHE_SOUND( "weapons/357_shot1.wav" );
	PRECACHE_SOUND( "weapons/357_shot2.wav" );

#ifndef CLIENT_DLL
	PRECACHE_SOUND( "weapons/electro4.wav" );
	s_iBoltSprite = PRECACHE_MODEL( "sprites/lgtning.spr" );
	UTIL_PrecacheOther( "python_ball" );
	PRECACHE_MODEL( "sprites/laserdot.spr" );
#endif
}

BOOL CPython::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

int CPython::SightBody( void )
{
#ifdef CLIENT_DLL
	pev->body = HasPowerUp() ? 1 : 0;
#endif
	return pev->body;
}

BOOL CPython::Deploy()
{
#ifndef CLIENT_DLL
	pev->body = HasPowerUp() ? 1 : 0;
#endif
	SightBody();
	return DefaultDeploy( "models/v_357.mdl", "models/p_357.mdl", PYTHON_DRAW, "python", UseDecrement(), pev->body );
}

void CPython::Holster( int skiplocal  )
{
	m_fInReload = FALSE;

#ifndef CLIENT_DLL
	RemoveDot();
#endif

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 1.0;
	m_flTimeWeaponIdle        = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	SendWeaponAnim( PYTHON_HOLSTER, 1, SightBody() );
}

void CPython::PrimaryAttack()
{
	if ( !CanShoot( PYTHON_BOLT_AMMO ) )
		return;

	Shot( PYTHON_BOLT_AMMO, HasPowerUp() ? PYTHON_FLASH_REFIRE : PYTHON_BOLT_REFIRE );
#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, PYTHON_FLASH_ENERGY );
	Lightning( FALSE );
	m_pPlayer->pev->punchangle.x -= 10;
#endif
}

void CPython::SecondaryAttack( void )
{
	BOOL bBall = HasPowerUp();
	int iAmmo  = bBall ? PYTHON_BALL_AMMO : PYTHON_CHAIN_AMMO;
	if ( !CanShoot( iAmmo ) )
		return;

	const float flWeaken = 1.0f - (float)min( m_iClip, iAmmo ) / iAmmo;
	Shot( iAmmo, bBall ? PYTHON_BALL_REFIRE : PYTHON_CHAIN_REFIRE );
#ifndef CLIENT_DLL
	if ( bBall )
	{
		PowerUpAttack attack( m_pPlayer, PYTHON_BALL_ENERGY );
		ThrowBall( flWeaken );
	}
	else
		Lightning( TRUE );
	m_pPlayer->pev->punchangle.x -= 10;
#endif
}

BOOL CPython::CanShoot( int iAmmo )
{
	BOOL bUnderwater = m_pPlayer->pev->waterlevel == 3;
	if ( !bUnderwater && ( m_iClip >= iAmmo || ( m_iClip > 0 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 ) ) )
		return TRUE;

	if ( !bUnderwater && m_iClip < PYTHON_MAX_CLIP && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 &&
	     ( m_iClip > 0 || !m_fFireOnEmpty ) )
		Reload();
	else
		PlayEmptySound();

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.15;
	return FALSE;
}

void CPython::Shot( int iAmmo, float flRefire )
{
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], min( m_iClip, iAmmo ) );

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects    = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	SendWeaponAnim( PYTHON_FIRE1, 1, SightBody() );

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_shot1.wav", 0.9, ATTN_NORM );
#endif

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flTimeWeaponIdle    = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

#ifndef CLIENT_DLL
void CPython::Lightning( BOOL bChain )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	Vector vecDir = gpGlobals->v_forward;

	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecDir * 8192, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMENTPOINT );
	WRITE_SHORT( m_pPlayer->entindex() | 0x1000 );
	WRITE_COORD( tr.vecEndPos.x );
	WRITE_COORD( tr.vecEndPos.y );
	WRITE_COORD( tr.vecEndPos.z );
	PythonBeamTail( bChain ? 30 : 20, bChain ? 25 : 12 );

	UTIL_EmitAmbientSound( ENT( 0 ), tr.vecEndPos, "weapons/electro4.wav", 0.7, ATTN_NORM, 0, PITCH_NORM );
	UTIL_Sparks( tr.vecEndPos );

	CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
	if ( pHit && ( tr.flFraction >= 1.0 || !PythonCanHurt( pHit ) ) )
		pHit = NULL;

	BOOL bLiving = pHit && ( pHit->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) && pHit->IsAlive();
	Vector vecFrom = bLiving ? pHit->Center() : tr.vecEndPos;
	Vector vecBurst = tr.vecEndPos - vecDir * 4;
	BOOL bBurst     = !bChain && m_pPlayer->m_bPowerUp;

	s_pszAttack = bChain ? "python_chain" : bBurst ? "python_splash" : "python_bolt";

	if ( pHit )
	{
		ClearMultiDamage();
		pHit->TraceAttack( m_pPlayer->pev, bChain ? PYTHON_CHAIN_DAMAGE : PYTHON_BOLT_DAMAGE, vecDir, &tr, DMG_SHOCK | DMG_NEVERGIB );
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
	}
	if ( tr.flFraction < 1.0 && ( !pHit || pHit->IsBSPModel() ) )
		UTIL_DecalTrace( &tr, DECAL_SMALLSCORCH1 + RANDOM_LONG( 0, 2 ) );

	if ( bChain && bLiving )
		PythonChain( pHit, vecFrom, m_pPlayer );
	if ( bBurst )
		PythonSplash( vecBurst, m_pPlayer->pev, m_pPlayer->pev, PYTHON_SPLASH_DAMAGE, PYTHON_SPLASH_RADIUS, 0, pHit );
	s_pszAttack = NULL;
}

void CPython::ThrowBall( float flWeaken )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecDir = gpGlobals->v_forward;

	CPythonBall *pBall = (CPythonBall *)CBaseEntity::Create( "python_ball", m_pPlayer->GetGunPosition(), g_vecZero, m_pPlayer->edict() );
	if ( pBall )
	{
		pBall->m_hShooter     = m_pPlayer;
		pBall->m_flWeaken     = flWeaken;
		pBall->pev->velocity = vecDir * PYTHON_BALL_SPEED;
	}
}

void CPython::ItemPreFrame( void )
{
	int iBody = m_pPlayer->m_bPowerUp ? 1 : 0;
	if ( pev->body != iBody )
	{
		pev->body = iBody;
		MESSAGE_BEGIN( MSG_ONE, SVC_WEAPONANIM, NULL, m_pPlayer->pev );
		WRITE_BYTE( m_pPlayer->pev->weaponanim );
		WRITE_BYTE( iBody );
		MESSAGE_END();
	}

	if ( !iBody || !m_pPlayer->IsAlive() )
	{
		RemoveDot();
		return;
	}

	CBaseEntity *pDot = m_hDot;
	if ( !pDot )
	{
		pDot = CBaseEntity::Create( "python_dot", m_pPlayer->pev->origin, g_vecZero, NULL );
		if ( !pDot )
			return;
		m_hDot = pDot;
		pDot->SetThink( &CBaseEntity::SUB_Remove );
	}
	pDot->pev->nextthink = gpGlobals->time + 2.5;

	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecSrc = m_pPlayer->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 8192, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
	UTIL_SetOrigin( pDot->pev, tr.vecEndPos );
}

void CPython::RemoveDot( void )
{
	CBaseEntity *pDot = m_hDot;
	if ( pDot )
		UTIL_Remove( pDot );
	m_hDot = NULL;
}
#endif

void CPython::Reload( void )
{
	if ( m_pPlayer->ammo_357 <= 0 )
		return;

	DefaultReload( PYTHON_MAX_CLIP, PYTHON_RELOAD, 1.0, SightBody() );
}

void CPython::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
	if ( flRand <= 0.5 )
	{
		iAnim              = PYTHON_IDLE1;
		m_flTimeWeaponIdle = ( 70.0 / 30.0 );
	}
	else if ( flRand <= 0.7 )
	{
		iAnim              = PYTHON_IDLE2;
		m_flTimeWeaponIdle = ( 60.0 / 30.0 );
	}
	else if ( flRand <= 0.9 )
	{
		iAnim              = PYTHON_IDLE3;
		m_flTimeWeaponIdle = ( 88.0 / 30.0 );
	}
	else
	{
		iAnim              = PYTHON_FIDGET;
		m_flTimeWeaponIdle = ( 170.0 / 30.0 );
	}

	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0, SightBody() );
}

#endif
