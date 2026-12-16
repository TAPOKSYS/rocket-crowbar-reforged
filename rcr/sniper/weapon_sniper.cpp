#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "weapons/weapon_damage.h"
#include "core/player.h"
#include "rcr/difficulty/ammo.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#include "rcr/sniper/weapon_sniper.h"
#ifndef CLIENT_DLL
#include "core/decals.h"
#else
int HUD_HasPowerUp( void );
#endif

#define SNIPER_SHOT_DAMAGE    100.0f
#define SNIPER_SHOT_REFIRE    0.7f
#define SNIPER_HIP_SPREAD     0.05f
#define SNIPER_PIERCE_DAMAGE  120.0f
#define SNIPER_PIERCE_REFIRE  0.25f
#define SNIPER_PIERCE_ENERGY  20
#define SNIPER_PIERCE_TARGETS 3
#define SNIPER_PIERCE_WALL    48.0f
#define SNIPER_PIERCE_WALLS   2
#define SNIPER_BLAST_DIRECT   90.0f
#define SNIPER_BLAST_DAMAGE   110.0f
#define SNIPER_BLAST_RADIUS   160.0f
#define SNIPER_BLAST_REFIRE   0.25f
#define SNIPER_BLAST_CHARGE   0.5f
#define SNIPER_BLAST_ENERGY   40
#define SNIPER_ZOOM           20
#define SNIPER_RELOAD_TIME    1.3f
#define SNIPER_HOME_DEG       4.0f
#define SNIPER_HOME_EXACT     0.6f
#define SNIPER_RANGE          8192.0f

enum sniper_anim_e
{
	SNIPER_LONGIDLE = 0,
	SNIPER_IDLE,
	SNIPER_UNUSED,
	SNIPER_RELOAD,
	SNIPER_DRAW,
	SNIPER_FIRE1,
	SNIPER_FIRE2,
	SNIPER_FIRE3
};

enum sniper_charge_e
{
	SNIPER_CHARGE_IDLE,
	SNIPER_CHARGING,
	SNIPER_CHARGE_READY,
	SNIPER_CHARGE_CANCELLED
};

static BOOL SniperPowered( CBasePlayer *pPlayer )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return pPlayer->m_bPowerUp;
#endif
}

LINK_ENTITY_TO_CLASS( weapon_sniper, CSniper );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_sniper, 215 );
#endif

#ifndef CLIENT_DLL
static int s_iBeamSprite;
#endif

void CSniper::Spawn()
{
	Precache();
	m_iId = WEAPON_SNIPER;
	SET_MODEL( ENT( pev ), "models/w_sniper.mdl" );
	m_iDefaultAmmo = SNIPER_DEFAULT_GIVE;
	m_bHeld        = FALSE;
	m_fInAttack    = SNIPER_CHARGE_IDLE;
	FallInit();
}

void CSniper::Precache( void )
{
	PRECACHE_MODEL( "models/v_sniper.mdl" );
	PRECACHE_MODEL( "models/w_sniper.mdl" );
	PRECACHE_MODEL( "models/p_sniper.mdl" );
	PRECACHE_SOUND( "weapons/357_shot1.wav" );
	PRECACHE_SOUND( "weapons/357_shot2.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );
	PRECACHE_SOUND( "weapons/357_reload1.wav" );
	PRECACHE_SOUND( "weapons/explode3.wav" );
	PRECACHE_SOUND( "items/9mmclip1.wav" );
#ifndef CLIENT_DLL
	s_iBeamSprite = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	PRECACHE_MODEL( "sprites/zerogxplode.spr" );
#endif
}

int CSniper::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "357";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "357", SNIPER_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = SNIPER_MAX_CLIP;
	p->iFlags    = 0;
	p->iSlot     = 2;
	p->iPosition = 3;
	p->iId = m_iId = WEAPON_SNIPER;
	p->iWeight     = SNIPER_WEIGHT;
	return 1;
}

BOOL CSniper::Deploy()
{
	m_bHeld     = FALSE;
	m_fInAttack = SNIPER_CHARGE_IDLE;
	return DefaultDeploy( "models/v_sniper.mdl", "models/p_sniper.mdl", SNIPER_DRAW, "mp5", UseDecrement() );
}

void CSniper::Holster( int skiplocal  )
{
	m_fInReload = FALSE;
	Zoom( 0 );
	m_bHeld     = FALSE;
	m_fInAttack = SNIPER_CHARGE_IDLE;
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( SNIPER_IDLE );
}

void CSniper::Zoom( int iFov )
{
#ifndef CLIENT_DLL
	m_pPlayer->pev->fov = m_pPlayer->m_iFOV = iFov;
#endif
}

BOOL CSniper::Ready( void )
{
	if ( m_pPlayer->pev->waterlevel == 3 || m_iClip <= 0 )
	{
		if ( m_pPlayer->pev->waterlevel != 3 && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
			Reload();
		else
			PlayEmptySound();
		m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + 0.2;
		return FALSE;
	}
	return TRUE;
}

void CSniper::Spend( float flRefire, int iAnim )
{
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], 1 );

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects    = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	SendWeaponAnim( iAnim );

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flTimeWeaponIdle = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

void CSniper::PrimaryAttack()
{
	if ( !Ready() )
		return;
	const BOOL bPierce = SniperPowered( m_pPlayer );
	Spend( bPierce ? SNIPER_PIERCE_REFIRE : SNIPER_SHOT_REFIRE, SNIPER_FIRE1 + RANDOM_LONG( 0, 2 ) );
#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, bPierce ? SNIPER_PIERCE_ENERGY : 0 );
	Shoot( bPierce );
	m_pPlayer->pev->punchangle.x -= bPierce ? 4 : 7;
#endif
}

void CSniper::Reload( void )
{
	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 || m_iClip >= SNIPER_MAX_CLIP )
		return;
	Zoom( 0 );
	DefaultReload( SNIPER_MAX_CLIP, SNIPER_RELOAD, SNIPER_RELOAD_TIME );
}

void CSniper::WeaponIdle( void )
{
	ResetEmptySound();
	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );
	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;
	const BOOL bLong   = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 ) > 0.7;
	m_flTimeWeaponIdle = bLong ? ( 90.0 / 18.0 ) : ( 60.0 / 29.0 );
	SendWeaponAnim( bLong ? SNIPER_LONGIDLE : SNIPER_IDLE );
}

void CSniper::ItemPostFrame( void )
{
	const int buttons = m_pPlayer->pev->button;
	const BOOL bAim = ( buttons & IN_ATTACK2 ) != 0;
	const BOOL bFire = ( buttons & IN_ATTACK ) != 0;
	const BOOL bReload = ( buttons & IN_RELOAD ) != 0;
	const BOOL bPower = SniperPowered( m_pPlayer );
	const float flNow = UTIL_WeaponTimeBase();

	if ( bAim && !m_bHeld && !m_fInReload && m_flNextSecondaryAttack <= flNow )
	{
		m_bHeld = TRUE;
		Zoom( SNIPER_ZOOM );
	}
	else if ( !bAim && m_bHeld )
	{
		m_bHeld = FALSE;
		Zoom( 0 );
	}
	m_pPlayer->pev->button &= ~IN_ATTACK2;

	if ( m_fInAttack != SNIPER_CHARGE_IDLE && ( !bPower || bReload || m_fInReload ) )
		m_fInAttack = SNIPER_CHARGE_CANCELLED;

	if ( m_fInAttack == SNIPER_CHARGE_CANCELLED )
	{
		if ( !bFire )
			m_fInAttack = SNIPER_CHARGE_IDLE;
	}
	else if ( m_fInAttack != SNIPER_CHARGE_IDLE )
	{
		const BOOL bCharged = pev->fuser1 <= flNow;
		if ( bFire )
		{
			if ( bCharged && m_fInAttack == SNIPER_CHARGING )
			{
				m_fInAttack = SNIPER_CHARGE_READY;
#ifndef CLIENT_DLL
				EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/357_cock1.wav", 0.8, ATTN_NORM );
#endif
			}
			return;
		}

		m_fInAttack = SNIPER_CHARGE_IDLE;
		if ( !bCharged )
			PrimaryAttack();
		else if ( Ready() )
		{
			Spend( SNIPER_BLAST_REFIRE, SNIPER_FIRE1 + RANDOM_LONG( 0, 2 ) );
#ifndef CLIENT_DLL
			PowerUpAttack attack( m_pPlayer, SNIPER_BLAST_ENERGY );
			Explode();
			m_pPlayer->pev->punchangle.x -= 8;
#endif
		}
		return;
	}
	else if ( bPower && bFire && !bReload && !m_fInReload && m_flNextPrimaryAttack <= flNow )
	{
		if ( Ready() )
		{
			m_fInAttack = SNIPER_CHARGING;
			pev->fuser1 = flNow + SNIPER_BLAST_CHARGE;
		}
		return;
	}
	if ( bPower || m_fInAttack == SNIPER_CHARGE_CANCELLED )
		m_pPlayer->pev->button &= ~IN_ATTACK;
	CBasePlayerWeapon::ItemPostFrame();
	m_pPlayer->pev->button |= buttons & IN_ATTACK;
}

#ifndef CLIENT_DLL
static void SniperBeam( const Vector &vecFrom, const Vector &vecTo, BOOL bPower )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecFrom.x );
	WRITE_COORD( vecFrom.y );
	WRITE_COORD( vecFrom.z );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	WRITE_SHORT( s_iBeamSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 4 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( bPower ? 34 : 150 );
	WRITE_BYTE( bPower ? 14 : 10 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

static const char *s_pszKind = "sniper_shot";

const char *Sniper_KillName( const char *pszClass )
{
	return !strcmp( pszClass, "weapon_sniper" ) ? s_pszKind : NULL;
}

static BOOL SniperCanHurt( CBaseEntity *pEntity )
{
	return pEntity && pEntity->pev->takedamage != DAMAGE_NO && !( pEntity->pev->effects & EF_NODRAW );
}

static BOOL SniperHome( CBasePlayer *pPlayer, const Vector &vecSrc, const Vector &vecAim, Vector &vecOut, CBaseEntity *&pTarget, float &flFactor )
{
	const float flCone = cosf( SNIPER_HOME_DEG * (float)M_PI / 180.0f );
	float flBest = flCone;
	pTarget = NULL;
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_FindEntityInSphere( pEnt, vecSrc, SNIPER_RANGE ) ) != NULL )
	{
		if ( pEnt == pPlayer || !( pEnt->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) || !pEnt->IsAlive() || !SniperCanHurt( pEnt ) )
			continue;
		if ( ( pEnt->pev->flags & FL_CLIENT ) && g_pGameRules->PlayerRelationship( pPlayer, pEnt ) == GR_TEAMMATE )
			continue;
		const Vector vecHead = pEnt->pev->origin + pEnt->pev->view_ofs;
		const Vector vecTo   = ( vecHead - vecSrc ).Normalize();
		const float flDot    = DotProduct( vecTo, vecAim );
		if ( flDot < flBest )
			continue;
		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecHead, dont_ignore_monsters, ENT( pPlayer->pev ), &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEnt->edict() )
			continue;
		flBest  = flDot;
		vecOut  = vecTo;
		pTarget = pEnt;
	}
	if ( !pTarget )
		return FALSE;
	const float flDeg = acosf( min( 1.0f, flBest ) ) * 180.0f / (float)M_PI;
	flFactor = flDeg <= SNIPER_HOME_EXACT ? 1.0f : 1.0f - ( flDeg - SNIPER_HOME_EXACT ) / ( SNIPER_HOME_DEG - SNIPER_HOME_EXACT );
	return TRUE;
}

static Vector SniperAim( CBasePlayer *pPlayer, BOOL bZoom, BOOL bPower, BOOL bHome, CBaseEntity **ppTarget = NULL, float *pflFactor = NULL )
{
	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	Vector vecDir = gpGlobals->v_forward;
	if ( bHome && bPower )
	{
		Vector vecHead;
		CBaseEntity *pTarget = NULL;
		float flFactor       = 1.0f;
		if ( SniperHome( pPlayer, pPlayer->GetGunPosition(), vecDir, vecHead, pTarget, flFactor ) )
		{
			if ( ppTarget )
				*ppTarget = pTarget;
			if ( pflFactor )
				*pflFactor = flFactor;
			return vecHead;
		}
	}
	if ( !bZoom && !bPower )
		vecDir = vecDir + RANDOM_FLOAT( -SNIPER_HIP_SPREAD, SNIPER_HIP_SPREAD ) * gpGlobals->v_right +
		         RANDOM_FLOAT( -SNIPER_HIP_SPREAD, SNIPER_HIP_SPREAD ) * gpGlobals->v_up;
	return vecDir.Normalize();
}

void CSniper::Shoot( BOOL bPierce )
{
	const Vector vecSrc = m_pPlayer->GetGunPosition();
	CBaseEntity *pHomed = NULL;
	float flHomeFactor  = 1.0f;
	const Vector vecDir = SniperAim( m_pPlayer, m_bHeld, bPierce, m_bHeld, &pHomed, &flHomeFactor );
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector vecMuzzle = vecSrc + gpGlobals->v_forward * 20 + gpGlobals->v_right * 4 - gpGlobals->v_up * 3;

	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, bPierce ? "weapons/357_shot1.wav" : "weapons/357_shot2.wav", 1.0, ATTN_NORM );

	const float flDamage = bPierce ? SNIPER_PIERCE_DAMAGE : SNIPER_SHOT_DAMAGE;
	EHANDLE ahHit[SNIPER_PIERCE_TARGETS];
	int aiSolid[SNIPER_PIERCE_TARGETS];
	int iHits = 0, iWalls = 0;
	Vector vecStart = vecSrc, vecEnd = vecSrc + vecDir * SNIPER_RANGE;

	for ( int iPass = 0; iPass < 8; iPass++ )
	{
		TraceResult tr;
		UTIL_TraceLine( vecStart, vecStart + vecDir * SNIPER_RANGE, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
		vecEnd = tr.vecEndPos;
		if ( tr.flFraction >= 1.0 )
			break;

		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if ( SniperCanHurt( pHit ) )
		{
			const BOOL bLiving = ( pHit->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) != 0 && pHit->IsAlive();
			if ( pHit == pHomed )
			{
				s_pszKind = "sniper_homing";
				const float flKill = pHit->pev->health + pHit->pev->armorvalue * 5 + 10;
				const float flHurt = flKill * flHomeFactor;
				SpawnBlood( tr.vecEndPos, pHit->BloodColor(), flHurt );
				pHit->TakeDamage( m_pPlayer->pev, m_pPlayer->pev, flHurt, DMG_BULLET | DMG_NEVERGIB );
			}
			else
			{
				s_pszKind = bPierce ? "sniper_pierce" : "sniper_shot";
				ClearMultiDamage();
				pHit->TraceAttack( m_pPlayer->pev, flDamage, vecDir, &tr, DMG_BULLET | DMG_NEVERGIB );
				ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
			}
			if ( bPierce && bLiving && iHits < SNIPER_PIERCE_TARGETS )
			{
				ahHit[iHits]   = pHit;
				aiSolid[iHits] = pHit->pev->solid;
				pHit->pev->solid = SOLID_NOT;
				iHits++;
				if ( iHits < SNIPER_PIERCE_TARGETS )
				{
					vecStart = tr.vecEndPos + vecDir * 2;
					continue;
				}
			}
			break;
		}

		UTIL_DecalTrace( &tr, DECAL_GUNSHOT1 + RANDOM_LONG( 0, 4 ) );
		UTIL_Sparks( tr.vecEndPos );
		if ( !bPierce || iWalls >= SNIPER_PIERCE_WALLS )
			break;
		float flThick = 4;
		while ( flThick <= SNIPER_PIERCE_WALL && UTIL_PointContents( tr.vecEndPos + vecDir * flThick ) == CONTENTS_SOLID )
			flThick += 4;
		if ( flThick > SNIPER_PIERCE_WALL || UTIL_PointContents( tr.vecEndPos + vecDir * flThick ) == CONTENTS_SKY )
			break;
		iWalls++;
		vecStart = tr.vecEndPos + vecDir * ( flThick + 1 );
	}

	for ( int i = 0; i < iHits; i++ )
	{
		CBaseEntity *pBack = ahHit[i];
		if ( pBack && pBack->IsAlive() )
			pBack->pev->solid = aiSolid[i];
	}
	SniperBeam( vecMuzzle, vecEnd, bPierce );
}

void CSniper::Explode( void )
{
	const Vector vecSrc = m_pPlayer->GetGunPosition();
	const Vector vecDir = SniperAim( m_pPlayer, m_bHeld, TRUE, m_bHeld );
	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector vecMuzzle = vecSrc + gpGlobals->v_forward * 20 + gpGlobals->v_right * 4 - gpGlobals->v_up * 3;

	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/357_shot1.wav", 1.0, ATTN_NORM );

	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecDir * SNIPER_RANGE, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
	SniperBeam( vecMuzzle, tr.vecEndPos, TRUE );
	if ( tr.flFraction >= 1.0 )
		return;

	CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
	if ( SniperCanHurt( pHit ) )
	{
		ClearMultiDamage();
		s_pszKind = "sniper_blast";
		pHit->TraceAttack( m_pPlayer->pev, SNIPER_BLAST_DIRECT, vecDir, &tr, DMG_BULLET | DMG_NEVERGIB );
		ApplyMultiDamage( m_pPlayer->pev, m_pPlayer->pev );
	}
	const Vector vecBurst = tr.vecEndPos - vecDir * 8;
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecBurst );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( vecBurst.x );
	WRITE_COORD( vecBurst.y );
	WRITE_COORD( vecBurst.z );
	WRITE_SHORT( g_sModelIndexFireball );
	WRITE_BYTE( 20 );
	WRITE_BYTE( 18 );
	WRITE_BYTE( TE_EXPLFLAG_NOPARTICLES | TE_EXPLFLAG_NOSOUND );
	MESSAGE_END();
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/explode3.wav", 0.4, ATTN_NONE );
	s_pszKind = "sniper_blast";
	RadiusDamage( vecBurst, m_pPlayer->pev, m_pPlayer->pev, SNIPER_BLAST_DAMAGE, SNIPER_BLAST_RADIUS, CLASS_NONE, DMG_BLAST );
}
#endif
