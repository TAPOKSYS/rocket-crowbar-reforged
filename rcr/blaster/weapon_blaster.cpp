#if !defined( OEM_BUILD ) && !defined( HLDEMO_BUILD )

#include "rcr/difficulty/ammo.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"

#include "weapons/weapon_base.h"
#include "rcr/blaster/weapon_blaster.h"
#include "ai/monsters.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#include "rcr/testmode/sv_testmode.h"
#endif
#include "gameplay/gamerules.h"
#ifndef CLIENT_DLL
#include "core/decals.h"
#else
int HUD_HasPowerUp( void );
#endif

#define BLASTER_BOLT_AMMO    1
#define BLASTER_BOLT_REFIRE  0.125f
#define BLASTER_BOLT_DAMAGE  35.0f
#define BLASTER_BOLT_SPEED   3000.0f

static int s_iChargeSteps = -1;
int Blaster_ChargeSteps( void )
{
	return s_iChargeSteps;
}

#define BLASTER_BEAM_AMMO    5
#define BLASTER_BEAM_REFIRE  0.5f
#define BLASTER_BEAM_DAMAGE  90.0f
#define BLASTER_BEAM_DAMAGE_MAX 300.0f
#define BLASTER_CHARGE_FULL  3.0f
#define BLASTER_BEAM_TARGETS 2
#define BLASTER_CHARGE_TIME  1.0f
#define BLASTER_RANGE        8192.0f
#define BLASTER_AIM_MIN      1.0f
#define BLASTER_AIM_MAX      6.0f
#define BLASTER_BLAST_MIN    60.0f
#define BLASTER_BLAST_MAX    220.0f
#define BLASTER_BLAST_SHARE  0.6f

#define BLASTER_FIRE_AMMO    1
#define BLASTER_FIRE_REFIRE  0.2f
#define BLASTER_FIRE_ENERGY  15
#define BLASTER_FIRE_DAMAGE  20.0f
#define BLASTER_FIRE_SPREAD  4.0f
#define BLASTER_BURN_TICK    7.5f
#define BLASTER_BURN_RADIUS  100.0f
#define BLASTER_BURN_TICKS   20

#define BLASTER_SHIPS_AMMO   6
#define BLASTER_SHIPS_REFIRE 0.25f
#define BLASTER_SHIPS_ENERGY 60
#define BLASTER_SHIPS        3
#define BLASTER_SHIP_LIFE    60.0f
#define BLASTER_SHIP_HEALTH  100.0f
#define BLASTER_SHIP_SPEED   320.0f
#define BLASTER_SHIP_TURN    60.0f
#define BLASTER_SHIP_TURN_HARD 120.0f
#define BLASTER_SHIP_LOOK    450.0f
#define BLASTER_SHIP_CONE    0.866f
#define BLASTER_SHIP_CEIL    3.0f
#define BLASTER_SHIP_RANGE   1400.0f
#define BLASTER_SHIP_DMG_MIN 10
#define BLASTER_SHIP_DMG_MAX 18
#define BLASTER_SHIP_REFIRE  0.4f

#ifndef CLIENT_DLL
static int s_iBeamSprite;
static int s_iFireSprite;
static int s_iGlowSprite;
static const char *s_pszKind = "blaster_bolt";

const char *Blaster_KillName( const char *pszClass )
{
	if ( !strcmp( pszClass, "blaster_burn" ) )
		return "blaster_fire";
	if ( !strcmp( pszClass, "blaster_ship" ) )
		return "blaster_ship";
	if ( !strcmp( pszClass, "weapon_blaster" ) || !strcmp( pszClass, "blaster_bolt" ) )
		return s_pszKind;
	return NULL;
}

static BOOL BlasterCanHurt( CBaseEntity *pEntity )
{
	return pEntity && pEntity->pev->takedamage != DAMAGE_NO && !( pEntity->pev->effects & EF_NODRAW );
}

static BOOL BlasterLiving( CBaseEntity *pEntity )
{
	return pEntity && ( pEntity->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) && pEntity->IsAlive();
}

static void BlasterSparks( const Vector &vecAt )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_SPARKS );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	MESSAGE_END();
}

static void BlasterBeamPoints( const Vector &vecFrom, const Vector &vecTo, int iWidth, int iLife, int r, int g, int b )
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
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( 0 );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( 230 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

class CBlasterBurn : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT BurnThink( void );
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }

	EHANDLE m_hTarget;
	EHANDLE m_hShooter;
	int m_iTicks;
};
LINK_ENTITY_TO_CLASS( blaster_burn, CBlasterBurn );

void CBlasterBurn::Precache( void )
{
	s_iGlowSprite = PRECACHE_MODEL( "sprites/hotglow.spr" );
	s_iFireSprite = PRECACHE_MODEL( "sprites/fire.spr" );
}

void CBlasterBurn::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "blaster_burn" );
	pev->movetype  = MOVETYPE_NONE;
	pev->solid     = SOLID_NOT;
	pev->effects   = EF_NODRAW;
	m_iTicks       = BLASTER_BURN_TICKS;
	SetThink( &CBlasterBurn::BurnThink );
	pev->nextthink = gpGlobals->time + 0.5;
}

void CBlasterBurn::BurnThink( void )
{
	CBaseEntity *pTarget = m_hTarget;
	if ( !pTarget || !pTarget->IsAlive() || pTarget->pev->waterlevel >= 2 || TestMode_BlocksEffects( pTarget ) || m_iTicks-- <= 0 )
	{
		UTIL_Remove( this );
		return;
	}
	pev->nextthink = gpGlobals->time + 0.25;
	UTIL_SetOrigin( pev, pTarget->Center() );

	static const float aflUp[3] = { 26, 4, -20 };
	for ( int i = 0; i < 3; i++ )
	{
		const Vector vecAt = pev->origin + Vector( RANDOM_FLOAT( -8, 8 ), RANDOM_FLOAT( -8, 8 ), aflUp[i] );
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
		WRITE_BYTE( TE_SPRITE );
		WRITE_COORD( vecAt.x );
		WRITE_COORD( vecAt.y );
		WRITE_COORD( vecAt.z );
		WRITE_SHORT( s_iFireSprite );
		WRITE_BYTE( 9 );
		WRITE_BYTE( 230 );
		MESSAGE_END();
	}
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
	WRITE_BYTE( TE_SPRITE );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_SHORT( s_iGlowSprite );
	WRITE_BYTE( 8 );
	WRITE_BYTE( 120 );
	MESSAGE_END();

	if ( m_iTicks & 1 )
		return;

	CBaseEntity *pShooter = m_hShooter;
	pTarget->TakeDamage( pev, pShooter ? pShooter->pev : pev, BLASTER_BURN_TICK, DMG_BURN | DMG_NEVERGIB );

	CBaseEntity *pNear = NULL;
	while ( ( pNear = UTIL_FindEntityInSphere( pNear, pev->origin, BLASTER_BURN_RADIUS ) ) != NULL )
	{
		if ( pNear == pTarget || pNear == pShooter || !pNear->pev->takedamage || !pNear->IsAlive() || pNear->pev->waterlevel >= 2 )
			continue;
		pNear->TakeDamage( pev, pShooter ? pShooter->pev : pev, BLASTER_BURN_TICK, DMG_BURN | DMG_NEVERGIB );
	}
}

static void BlasterIgnite( CBaseEntity *pTarget, CBaseEntity *pShooter )
{
	if ( TestMode_BlocksEffects( pTarget ) )
		return;
	CBaseEntity *pOld = NULL;
	while ( ( pOld = UTIL_FindEntityByClassname( pOld, "blaster_burn" ) ) != NULL )
	{
		CBlasterBurn *pBurn = (CBlasterBurn *)pOld;
		if ( (CBaseEntity *)pBurn->m_hTarget == pTarget )
		{
			pBurn->m_iTicks   = BLASTER_BURN_TICKS;
			pBurn->m_hShooter = pShooter;
			return;
		}
	}
	CBlasterBurn *pBurn = (CBlasterBurn *)CBaseEntity::Create( "blaster_burn", pTarget->Center(), g_vecZero, NULL );
	if ( pBurn )
	{
		pBurn->m_hTarget  = pTarget;
		pBurn->m_hShooter = pShooter;
	}
}

class CBlasterBolt : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void EXPORT FlyThink( void );
	void Arm( CBaseEntity *pShooter, BOOL bFire, const Vector &vecVelocity );
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }

	EHANDLE m_hShooter;
	BOOL m_bFire;
	float m_flDie;
};
LINK_ENTITY_TO_CLASS( blaster_bolt, CBlasterBolt );

void CBlasterBolt::Precache( void )
{
	PRECACHE_MODEL( "sprites/xspark1.spr" );
	PRECACHE_SOUND( "weapons/blaster_hit.wav" );
	s_iBeamSprite = PRECACHE_MODEL( "sprites/laserbeam.spr" );
}

void CBlasterBolt::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "blaster_bolt" );
	pev->movetype  = MOVETYPE_FLY;
	pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "sprites/xspark1.spr" );
	pev->rendermode  = kRenderTransAdd;
	pev->rendercolor = Vector( 255, 30, 20 );
	pev->renderamt   = 255;
	pev->scale       = 0.35;
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );

	m_flDie = gpGlobals->time + 4.0;
	SetTouch( &CBlasterBolt::HitTouch );
	SetThink( &CBlasterBolt::FlyThink );
	pev->nextthink = gpGlobals->time + 0.05;
}

void CBlasterBolt::Arm( CBaseEntity *pShooter, BOOL bFire, const Vector &vecVelocity )
{
	m_hShooter   = pShooter;
	m_bFire      = bFire;
	pev->velocity = vecVelocity;
	pev->angles   = UTIL_VecToAngles( vecVelocity );
	if ( bFire )
	{
		pev->rendercolor = Vector( 255, 120, 20 );
		pev->scale       = 0.5;
	}

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( entindex() );
	WRITE_SHORT( s_iBeamSprite );
	WRITE_BYTE( 2 );
	WRITE_BYTE( bFire ? 6 : 4 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( bFire ? 130 : 40 );
	WRITE_BYTE( bFire ? 20 : 25 );
	WRITE_BYTE( 230 );
	MESSAGE_END();
}

void CBlasterBolt::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05;
	pev->frame     = ( (int)pev->frame + 1 ) % MODEL_FRAMES( pev->modelindex );
	if ( gpGlobals->time >= m_flDie )
		UTIL_Remove( this );
}

void CBlasterBolt::HitTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	SetTouch( NULL );
	const Vector vecDir = pev->velocity.Normalize();
	CBaseEntity *pShooter = m_hShooter;
	entvars_t *pevAttacker = pShooter ? pShooter->pev : pev;

	if ( BlasterCanHurt( pOther ) )
	{
		const BOOL bLiving = BlasterLiving( pOther );
		s_pszKind = "blaster_bolt";
		if ( m_bFire )
			s_pszKind = "blaster_fire";
		pOther->TakeDamage( pev, pevAttacker, m_bFire ? BLASTER_FIRE_DAMAGE : BLASTER_BOLT_DAMAGE, DMG_ENERGYBEAM | DMG_NEVERGIB );
		if ( m_bFire && bLiving )
			BlasterIgnite( pOther, pShooter );
	}
	else
	{
		TraceResult tr;
		UTIL_TraceLine( pev->origin - vecDir * 16, pev->origin + vecDir * 16, ignore_monsters, ENT( pev ), &tr );
		if ( tr.flFraction < 1.0 )
			UTIL_DecalTrace( &tr, DECAL_SMALLSCORCH1 + RANDOM_LONG( 0, 2 ) );
	}
	BlasterSparks( pev->origin - vecDir * 4 );
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/blaster_hit.wav", 0.8, ATTN_NORM );
	UTIL_Remove( this );
}

class CBlasterShip : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT FlyThink( void );
	void EXPORT CrashThink( void );
	void Killed( entvars_t *pevAttacker, int iGib ) override;
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }

	CBaseEntity *Hunt( void );
	void Steer( CBaseEntity *pPrey );
	void Turn( float flDt );
	void Fire( CBaseEntity *pPrey );
	void Flash( void );
	void Smoke( void );

	EHANDLE m_hOwner;
	float m_flDie;
	float m_flNextShot;
	float m_flNextHum;
	float m_flNextSmoke;
	BOOL m_bTie;
	float m_flCeiling;
	Vector m_vecDir;
	int m_iBurst;
	Vector m_vecAim;
	Vector m_vecWish;
};
LINK_ENTITY_TO_CLASS( blaster_ship, CBlasterShip );

void CBlasterShip::Precache( void )
{
	PRECACHE_MODEL( "models/blaster_ship.mdl" );
	PRECACHE_MODEL( "models/blaster_tie.mdl" );
	PRECACHE_SOUND( "weapons/blaster_ship.wav" );
	PRECACHE_SOUND( "weapons/blaster_engine.wav" );
	s_iBeamSprite = PRECACHE_MODEL( "sprites/laserbeam.spr" );
}

void CBlasterShip::Spawn( void )
{
	Precache();
	pev->classname  = MAKE_STRING( "blaster_ship" );
	pev->movetype   = MOVETYPE_NOCLIP;
	pev->solid      = SOLID_BBOX;
	pev->takedamage = DAMAGE_YES;
	pev->health     = BLASTER_SHIP_HEALTH;
	SET_MODEL( ENT( pev ), "models/blaster_ship.mdl" );
	UTIL_SetSize( pev, Vector( -22, -22, -12 ), Vector( 22, 22, 12 ) );
	UTIL_SetOrigin( pev, pev->origin );

	m_flDie      = gpGlobals->time + BLASTER_SHIP_LIFE;
	m_flNextShot = gpGlobals->time + 0.5;
	m_flNextHum   = 0;
	m_flNextSmoke = 0;
	{
		TraceResult trFloor;
		UTIL_TraceLine( pev->origin, pev->origin - Vector( 0, 0, 4096 ), ignore_monsters, ENT( pev ), &trFloor );
		const float flHeight = pev->origin.z - trFloor.vecEndPos.z;
		m_flCeiling          = trFloor.vecEndPos.z + BLASTER_SHIP_CEIL * ( flHeight > 48.0f ? flHeight : 48.0f );
	}
	m_iBurst     = 0;
	m_bTie       = FALSE;
	UTIL_MakeVectors( pev->angles );
	m_vecWish = gpGlobals->v_forward;
	m_vecDir  = m_vecWish;
	SetThink( &CBlasterShip::FlyThink );
	pev->nextthink = gpGlobals->time + 0.1;
}

CBaseEntity *CBlasterShip::Hunt( void )
{
	CBaseEntity *pOwner = m_hOwner;
	CBaseEntity *pBest  = NULL;
	float flBest        = BLASTER_SHIP_RANGE;
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, BLASTER_SHIP_RANGE ) ) != NULL )
	{
		if ( pEntity == pOwner || !BlasterCanHurt( pEntity ) || !BlasterLiving( pEntity ) )
			continue;
		if ( pOwner && pEntity->IsPlayer() && pOwner->IsPlayer() && g_pGameRules->PlayerRelationship( pOwner, pEntity ) == GR_TEAMMATE )
			continue;
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pEntity->Center(), ignore_monsters, ENT( pev ), &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEntity->edict() )
			continue;
		const float flDist = ( pEntity->Center() - pev->origin ).Length();
		if ( flDist <= flBest )
		{
			pBest  = pEntity;
			flBest = flDist;
		}
	}
	return pBest;
}

void CBlasterShip::Steer( CBaseEntity *pPrey )
{
	Vector vecWish = m_vecWish;
	if ( pPrey )
		vecWish = ( pPrey->Center() + Vector( 0, 0, 40 ) - pev->origin ).Normalize();
	for ( int i = 0; i < 12; i++ )
	{
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pev->origin + vecWish * BLASTER_SHIP_LOOK, ignore_monsters, ENT( pev ), &tr );
		if ( tr.flFraction >= 1.0 )
			break;
		vecWish = Vector( RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -1, 1 ), RANDOM_FLOAT( -0.4, 0.4 ) ).Normalize();
		if ( i == 11 )
			vecWish = -m_vecDir;
	}
	if ( pev->origin.z > m_flCeiling && vecWish.z > -0.3f )
	{
		vecWish.z = -0.3f;
		vecWish   = vecWish.Normalize();
	}
	if ( vecWish.z > 0.5f )
	{
		vecWish.z = 0.5f;
		vecWish   = vecWish.Normalize();
	}
	m_vecWish = vecWish;
}

void CBlasterShip::Turn( float flDt )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin, pev->origin + m_vecDir * 150.0f, ignore_monsters, ENT( pev ), &tr );
	const float flStep = ( tr.flFraction < 1.0 ? BLASTER_SHIP_TURN_HARD : BLASTER_SHIP_TURN ) * flDt * ( M_PI / 180.0f );

	const float flCos   = DotProduct( m_vecDir, m_vecWish );
	const float flAngle = acosf( flCos > 1.0f ? 1.0f : ( flCos < -1.0f ? -1.0f : flCos ) );
	if ( flAngle <= flStep )
	{
		m_vecDir = m_vecWish;
		return;
	}
	Vector vecNew = m_vecDir + ( m_vecWish - m_vecDir ) * ( flStep / flAngle );
	if ( vecNew.Length() < 0.1f )
		vecNew = Vector( -m_vecDir.y, m_vecDir.x, 0 );
	m_vecDir = vecNew.Normalize();
}

void CBlasterShip::Fire( CBaseEntity *pPrey )
{
	CBaseEntity *pOwner = m_hOwner;
	m_vecAim  = pPrey->Center();
	m_iBurst  = 3;
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/blaster_ship.wav", 1.0, ATTN_NORM );
	s_pszKind = "blaster_ship";
	pPrey->TakeDamage( pev, pOwner ? pOwner->pev : pev, RANDOM_LONG( BLASTER_SHIP_DMG_MIN, BLASTER_SHIP_DMG_MAX ), DMG_ENERGYBEAM | DMG_NEVERGIB );
}

void CBlasterShip::Flash( void )
{
	Vector vecFly = UTIL_VecToAngles( pev->velocity );
	vecFly.x      = -vecFly.x;
	UTIL_MakeVectors( vecFly );
	const int iStep = 3 - m_iBurst;
	const int iCannons = m_bTie ? 2 : 4;
	for ( int i = 0; i < iCannons; i++ )
	{
		const float flAhead = m_bTie ? 12.3f : 14.2f;
		const float flSide  = ( i & 1 ) ? -( m_bTie ? 1.7f : 19.4f ) : ( m_bTie ? 1.7f : 19.4f );
		const float flUp    = m_bTie ? -4.9f : ( ( i & 2 ) ? -9.2f : 9.2f );
		const Vector vecMuzzle = pev->origin + gpGlobals->v_forward * flAhead + gpGlobals->v_right * flSide + gpGlobals->v_up * flUp;
		const Vector vecWay    = m_vecAim - vecMuzzle;
		const float flDist     = vecWay.Length() + 1.0f;
		const float flFrom     = iStep / 3.0f;
		const float flTo       = flFrom + min( 130.0f / flDist, 1.0f / 3.0f );
		BlasterBeamPoints( vecMuzzle + vecWay * flFrom, vecMuzzle + vecWay * flTo, 5, 1, 255, 40, 25 );
	}
	if ( --m_iBurst == 0 )
		BlasterSparks( m_vecAim );
}

void CBlasterShip::Smoke( void )
{
	if ( gpGlobals->time < m_flNextSmoke )
		return;

	const Vector vecAt = pev->origin - m_vecDir * 16;
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_SMOKE );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	WRITE_SHORT( g_sModelIndexSmoke );
	WRITE_BYTE( 16 );
	WRITE_BYTE( 12 );
	MESSAGE_END();
	m_flNextSmoke = gpGlobals->time + 0.2f;
}

void CBlasterShip::Killed( entvars_t *, int )
{
	pev->takedamage = DAMAGE_NO;
	pev->deadflag   = DEAD_DEAD;
	pev->movetype   = MOVETYPE_TOSS;
	pev->gravity    = 1.0f;
	pev->flags     &= ~FL_ONGROUND;
	pev->velocity.z = min( pev->velocity.z, -80.0f );
	pev->avelocity  = Vector( 80, 0, 110 );
	STOP_SOUND( ENT( pev ), CHAN_BODY, "weapons/blaster_engine.wav" );
	BlasterSparks( pev->origin );
	Smoke();
	m_flDie = gpGlobals->time + 6.0f;
	SetThink( &CBlasterShip::CrashThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CBlasterShip::CrashThink( void )
{
	if ( ( pev->flags & FL_ONGROUND ) || !IsInWorld() || gpGlobals->time >= m_flDie )
	{
		BlasterSparks( pev->origin );
		UTIL_Remove( this );
		return;
	}

	Smoke();
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CBlasterShip::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1;
	if ( gpGlobals->time >= m_flDie )
	{
		BlasterSparks( pev->origin );
		UTIL_Remove( this );
		return;
	}
	if ( pev->health < BLASTER_SHIP_HEALTH )
		Smoke();
	CBaseEntity *pPrey = Hunt();
	Steer( pPrey );

	if ( gpGlobals->time >= m_flNextHum )
	{
		m_flNextHum = gpGlobals->time + 2.3;
		EMIT_SOUND( ENT( pev ), CHAN_BODY, "weapons/blaster_engine.wav", 0.8, ATTN_NORM );
	}

	Turn( 0.1f );
	{
		TraceResult trStep;
		UTIL_TraceLine( pev->origin, pev->origin + m_vecDir * ( BLASTER_SHIP_SPEED * 0.1f + 30.0f ), ignore_monsters, ENT( pev ), &trStep );
		if ( trStep.flFraction < 1.0 )
		{
			const Vector vecN = trStep.vecPlaneNormal;
			Vector vecSlide   = m_vecDir - vecN * DotProduct( m_vecDir, vecN );
			if ( vecSlide.Length() < 0.2f )
				vecSlide = Vector( -vecN.y, vecN.x, 0 );
			m_vecDir  = vecSlide.Normalize();
			m_vecWish = ( m_vecDir + vecN * 0.7f ).Normalize();
			const float flDist = ( trStep.vecEndPos - pev->origin ).Length();
			if ( flDist < 24.0f )
				UTIL_SetOrigin( pev, pev->origin + vecN * ( 24.0f - flDist ) );
		}
	}
	pev->velocity = m_vecDir * BLASTER_SHIP_SPEED;
	Vector vecAngles = UTIL_VecToAngles( pev->velocity );
	vecAngles.x      = -vecAngles.x;
	vecAngles.y     -= 90.0f;
	pev->angles      = vecAngles;

	if ( m_iBurst > 0 )
		Flash();

	if ( pPrey && gpGlobals->time >= m_flNextShot && DotProduct( ( pPrey->Center() - pev->origin ).Normalize(), m_vecDir ) >= BLASTER_SHIP_CONE )
	{
		m_flNextShot = gpGlobals->time + BLASTER_SHIP_REFIRE;
		Fire( pPrey );
	}
}
#endif

enum blaster_e
{
	BLASTER_IDLE1 = 1,
	BLASTER_FIDGET = 0,
	BLASTER_FIRE1 = 5,
	BLASTER_RELOAD = 3,
	BLASTER_HOLSTER = 4,
	BLASTER_DRAW = 4,
	BLASTER_IDLE2 = 1,
	BLASTER_IDLE3 = 1
};

LINK_ENTITY_TO_CLASS( weapon_blaster, CBlaster );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_blaster, 220 );
#endif

int CBlaster::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "uranium";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "uranium", URANIUM_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = BLASTER_MAX_CLIP;
	p->iFlags    = 0;
	p->iSlot     = 2;
	p->iPosition = 4;
	p->iId = m_iId = WEAPON_BLASTER;
	p->iWeight     = BLASTER_WEIGHT;
	return 1;
}

void CBlaster::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_blaster" );
	Precache();
	m_iId = WEAPON_BLASTER;
	SET_MODEL( ENT( pev ), "models/w_blaster.mdl" );
	m_iDefaultAmmo = BLASTER_DEFAULT_GIVE;
	m_bCharging    = FALSE;
	FallInit();
}

void CBlaster::Precache( void )
{
	PRECACHE_MODEL( "models/v_blaster.mdl" );
	PRECACHE_MODEL( "models/w_blaster.mdl" );
	PRECACHE_MODEL( "models/p_blaster.mdl" );

	PRECACHE_SOUND( "weapons/blaster_shot.wav" );
	PRECACHE_SOUND( "weapons/blaster_charge.wav" );
	PRECACHE_SOUND( "weapons/blaster_ready.wav" );
	PRECACHE_SOUND( "weapons/blaster_beam.wav" );
	PRECACHE_SOUND( "weapons/blaster_fire.wav" );
	PRECACHE_SOUND( "weapons/blaster_ships.wav" );
	PRECACHE_SOUND( "weapons/357_cock1.wav" );
	PRECACHE_SOUND( "weapons/357_reload1.wav" );

#ifndef CLIENT_DLL
	s_iBeamSprite = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	UTIL_PrecacheOther( "blaster_bolt" );
	UTIL_PrecacheOther( "blaster_burn" );
	UTIL_PrecacheOther( "blaster_ship" );
#endif
}

BOOL CBlaster::HasPowerUp( void )
{
#ifdef CLIENT_DLL
	return HUD_HasPowerUp() != 0;
#else
	return m_pPlayer->m_bPowerUp;
#endif
}

BOOL CBlaster::Deploy()
{
	m_bCharging = FALSE;
	s_iChargeSteps = -1;
	return DefaultDeploy( "models/v_blaster.mdl", "models/p_blaster.mdl", BLASTER_DRAW, "python", UseDecrement(), 0 );
}

void CBlaster::Holster( int skiplocal  )
{
	m_fInReload = FALSE;
#ifndef CLIENT_DLL
	if ( m_bCharging )
		STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/blaster_charge.wav" );
#endif
	m_bCharging = FALSE;
	s_iChargeSteps = -1;

	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 1.0;
	m_flTimeWeaponIdle        = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	SendWeaponAnim( BLASTER_HOLSTER, 1, 0 );
}

BOOL CBlaster::CanShoot( int iAmmo )
{
	BOOL bUnderwater = m_pPlayer->pev->waterlevel == 3;
	if ( !bUnderwater && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] >= iAmmo )
		return TRUE;

	PlayEmptySound();
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + ( bUnderwater ? 0.15f : 0.5f );
	return FALSE;
}

void CBlaster::Shot( int iAmmo, float flRefire, const char *pszSound )
{
	Difficulty_SpendAmmo( m_pPlayer, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iAmmo );

	m_pPlayer->m_iWeaponVolume = LOUD_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = BRIGHT_GUN_FLASH;
	m_pPlayer->pev->effects    = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );

	SendWeaponAnim( BLASTER_FIRE1, 1, 0 );

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, pszSound, 0.9, ATTN_NORM );
#endif

	if ( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flNextPrimaryAttack = m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + flRefire;
	m_flTimeWeaponIdle    = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

void CBlaster::PrimaryAttack()
{
	if ( m_bCharging )
		return;
	const BOOL bFire = HasPowerUp();
	if ( !CanShoot( bFire ? BLASTER_FIRE_AMMO : BLASTER_BOLT_AMMO ) )
		return;

	Shot( bFire ? BLASTER_FIRE_AMMO : BLASTER_BOLT_AMMO, bFire ? BLASTER_FIRE_REFIRE : BLASTER_BOLT_REFIRE,
	      bFire ? "weapons/blaster_fire.wav" : "weapons/blaster_shot.wav" );
#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, bFire ? BLASTER_FIRE_ENERGY : 0 );
	Bolts( bFire );
	m_pPlayer->pev->punchangle.x -= bFire ? 5 : 3;
#endif
}

void CBlaster::SecondaryAttack( void )
{
	if ( !HasPowerUp() || !CanShoot( BLASTER_SHIPS_AMMO ) )
		return;
	Shot( BLASTER_SHIPS_AMMO, BLASTER_SHIPS_REFIRE, "weapons/blaster_ships.wav" );
#ifndef CLIENT_DLL
	PowerUpAttack attack( m_pPlayer, BLASTER_SHIPS_ENERGY );
	Ships();
	m_pPlayer->pev->punchangle.x -= 6;
#endif
}

void CBlaster::ItemPostFrame( void )
{
	if ( HasPowerUp() )
	{
		if ( m_bCharging )
		{
			m_bCharging = FALSE;
#ifndef CLIENT_DLL
			STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/blaster_charge.wav" );
#endif
		}
		CBasePlayerWeapon::ItemPostFrame();
		return;
	}

	const BOOL bDown = ( m_pPlayer->pev->button & IN_ATTACK2 ) != 0;
	if ( bDown && !m_bCharging && m_flNextSecondaryAttack <= UTIL_WeaponTimeBase() )
	{
		if ( CanShoot( 1 ) )
		{
			m_bCharging     = TRUE;
			m_bReadyClick   = FALSE;
			m_flChargeStart = gpGlobals->time;
#ifndef CLIENT_DLL
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/blaster_charge.wav", 0.8, ATTN_NORM );
#endif
		}
	}
	else if ( bDown && m_bCharging )
	{
		const float flHeld = gpGlobals->time - m_flChargeStart;
		s_iChargeSteps     = flHeld <= 0 ? 1 : (int)ceilf( 6.0f * min( flHeld, BLASTER_CHARGE_FULL ) / BLASTER_CHARGE_FULL );
		if ( !m_bReadyClick && gpGlobals->time - m_flChargeStart >= BLASTER_CHARGE_TIME )
		{
			m_bReadyClick = TRUE;
#ifndef CLIENT_DLL
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "weapons/blaster_ready.wav", 0.8, ATTN_NORM );
#endif
		}
	}
	else if ( !bDown && m_bCharging )
	{
		m_bCharging    = FALSE;
		s_iChargeSteps = -1;
		if ( gpGlobals->time - m_flChargeStart >= BLASTER_CHARGE_TIME && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 )
		{
			const float flWeaken = 1.0f - (float)min( m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], BLASTER_BEAM_AMMO ) / BLASTER_BEAM_AMMO;
			Shot( BLASTER_BEAM_AMMO, BLASTER_BEAM_REFIRE, "weapons/blaster_beam.wav" );
#ifndef CLIENT_DLL
			STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/blaster_charge.wav" );
			const float flFrac = min( 1.0f, ( gpGlobals->time - m_flChargeStart - BLASTER_CHARGE_TIME ) / ( BLASTER_CHARGE_FULL - BLASTER_CHARGE_TIME ) );
			Beam( flWeaken, BLASTER_BEAM_DAMAGE + flFrac * ( BLASTER_BEAM_DAMAGE_MAX - BLASTER_BEAM_DAMAGE ), flFrac );
			m_pPlayer->pev->punchangle.x -= 9;
#endif
		}
#ifndef CLIENT_DLL
		else
			STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/blaster_charge.wav" );
#endif
	}
	if ( !m_bCharging )
		s_iChargeSteps = -1;
	m_pPlayer->pev->button &= ~IN_ATTACK2;
	CBasePlayerWeapon::ItemPostFrame();
}

#ifndef CLIENT_DLL
void CBlaster::Bolts( BOOL bFire )
{
	const int iCount = 1;
	const float flMax   = CVAR_GET_FLOAT( "sv_maxvelocity" );
	const float flSpeed = ( flMax > 0 && flMax * 0.95f < BLASTER_BOLT_SPEED ) ? flMax * 0.95f : BLASTER_BOLT_SPEED;
	for ( int i = 0; i < iCount; i++ )
	{
		const float flYaw = ( i - ( iCount - 1 ) * 0.5f ) * BLASTER_FIRE_SPREAD;
		UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle + Vector( 0, flYaw, 0 ) );
		Vector vecDir = gpGlobals->v_forward;
		Vector vecSrc = m_pPlayer->GetGunPosition() + vecDir * 16;

		CBlasterBolt *pBolt = (CBlasterBolt *)CBaseEntity::Create( "blaster_bolt", vecSrc, g_vecZero, m_pPlayer->edict() );
		if ( !pBolt )
			continue;
		pBolt->Arm( m_pPlayer, bFire, vecDir * flSpeed );
	}
}

void CBlaster::Beam( float flWeaken, float flDamage, float flFrac )
{
	UTIL_MakeVectors( m_pPlayer->pev->v_angle + m_pPlayer->pev->punchangle );
	Vector vecDir = gpGlobals->v_forward;
	Vector vecSrc = m_pPlayer->GetGunPosition();

	{
		const float flCone = cos( ( BLASTER_AIM_MIN + flFrac * ( BLASTER_AIM_MAX - BLASTER_AIM_MIN ) ) * ( M_PI / 180.0f ) );
		float flBest       = flCone;
		CBaseEntity *pAim  = NULL;
		CBaseEntity *pEnt  = NULL;
		while ( ( pEnt = UTIL_FindEntityInSphere( pEnt, vecSrc, BLASTER_RANGE ) ) != NULL )
		{
			if ( pEnt == m_pPlayer || !BlasterCanHurt( pEnt ) || !BlasterLiving( pEnt ) || !pEnt->IsAlive() )
				continue;
			const Vector vecTo = ( pEnt->Center() - vecSrc ).Normalize();
			const float flDot  = DotProduct( vecTo, vecDir );
			if ( flDot <= flBest )
				continue;
			TraceResult trSee;
			UTIL_TraceLine( vecSrc, pEnt->Center(), dont_ignore_monsters, ENT( m_pPlayer->pev ), &trSee );
			if ( trSee.flFraction < 1.0 && CBaseEntity::Instance( trSee.pHit ) != pEnt )
				continue;
			flBest = flDot;
			pAim   = pEnt;
		}
		if ( pAim )
			vecDir = ( pAim->Center() - vecSrc ).Normalize();
	}
	Vector vecCenter = vecSrc + vecDir * BLASTER_RANGE;
	BOOL bCenter     = FALSE;
	Vector vecEnd       = vecSrc + vecDir * BLASTER_RANGE;

	CBaseEntity *apHit[BLASTER_BEAM_TARGETS] = { NULL };
	int aiSolid[BLASTER_BEAM_TARGETS] = { 0 };
	int iHits = 0;
	for ( int iPass = 0; iPass <= BLASTER_BEAM_TARGETS; iPass++ )
	{
		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecSrc + vecDir * BLASTER_RANGE, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
		vecEnd = tr.vecEndPos;
		if ( !bCenter )
		{
			vecCenter = tr.vecEndPos;
			bCenter   = TRUE;
		}
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if ( tr.flFraction >= 1.0 || !pHit )
			break;
		if ( !BlasterCanHurt( pHit ) || pHit->IsBSPModel() )
		{
			UTIL_DecalTrace( &tr, DECAL_SMALLSCORCH1 + RANDOM_LONG( 0, 2 ) );
			break;
		}
		const BOOL bLiving = BlasterLiving( pHit );
		s_pszKind          = "blaster_charge";
		pHit->TakeDamage( m_pPlayer->pev, m_pPlayer->pev, flDamage * ( 1.0f - flWeaken ), DMG_ENERGYBEAM | DMG_NEVERGIB );
		BlasterSparks( tr.vecEndPos );
		if ( !bLiving || iHits >= BLASTER_BEAM_TARGETS )
			break;
		aiSolid[iHits]   = pHit->pev->solid;
		apHit[iHits++]   = pHit;
		pHit->pev->solid = SOLID_NOT;
		vecSrc           = tr.vecEndPos + vecDir;
	}
	for ( int i = 0; i < iHits; i++ )
		if ( apHit[i] && apHit[i]->pev->solid == SOLID_NOT && apHit[i]->IsAlive() )
			apHit[i]->pev->solid = aiSolid[i];

	if ( bCenter )
	{
		const float flRadius = BLASTER_BLAST_MIN + flFrac * ( BLASTER_BLAST_MAX - BLASTER_BLAST_MIN );
		const float flPower  = flDamage * ( 1.0f - flWeaken ) * BLASTER_BLAST_SHARE;
		CBaseEntity *pNear   = NULL;
		s_pszKind            = "blaster_charge";
		while ( ( pNear = UTIL_FindEntityInSphere( pNear, vecCenter, flRadius ) ) != NULL )
		{
			if ( pNear == m_pPlayer || !BlasterCanHurt( pNear ) || pNear->IsBSPModel() || !pNear->IsAlive() )
				continue;
			bool bDirect = false;
			for ( int i = 0; i < iHits; i++ )
				if ( apHit[i] == pNear )
					bDirect = true;
			if ( bDirect )
				continue;
			const float flDist = ( pNear->Center() - vecCenter ).Length();
			if ( flDist >= flRadius )
				continue;
			TraceResult trWall;
			UTIL_TraceLine( vecCenter, pNear->Center(), ignore_monsters, NULL, &trWall );
			if ( trWall.flFraction < 1.0 )
				continue;
			pNear->TakeDamage( m_pPlayer->pev, m_pPlayer->pev, flPower * ( 1.0f - flDist / flRadius ), DMG_ENERGYBEAM | DMG_NEVERGIB );
		}
		BlasterSparks( vecCenter );
	}

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMENTPOINT );
	WRITE_SHORT( m_pPlayer->entindex() | 0x1000 );
	WRITE_COORD( vecEnd.x );
	WRITE_COORD( vecEnd.y );
	WRITE_COORD( vecEnd.z );
	WRITE_SHORT( s_iBeamSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 5 );
	WRITE_BYTE( 16 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 30 );
	WRITE_BYTE( 20 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

void CBlaster::Ships( void )
{
	for ( int i = 0; i < BLASTER_SHIPS; i++ )
	{
		const float flYaw = ( i - ( BLASTER_SHIPS - 1 ) * 0.5f ) * 35.0f;
		UTIL_MakeVectors( m_pPlayer->pev->v_angle + Vector( 0, flYaw, 0 ) );
		Vector vecDir = gpGlobals->v_forward;
		Vector vecSrc = m_pPlayer->GetGunPosition() + vecDir * 40 + Vector( 0, 0, 12 );
		if ( UTIL_PointContents( vecSrc ) == CONTENTS_SOLID )
			vecSrc = m_pPlayer->GetGunPosition();

		CBlasterShip *pShip = (CBlasterShip *)CBaseEntity::Create( "blaster_ship", vecSrc, UTIL_VecToAngles( vecDir ), m_pPlayer->edict() );
		if ( !pShip )
			continue;
		pShip->m_hOwner  = m_pPlayer;
		if ( i == 1 )
		{
			pShip->m_bTie = TRUE;
			SET_MODEL( ENT( pShip->pev ), "models/blaster_tie.mdl" );
			UTIL_SetSize( pShip->pev, Vector( -18, -18, -16 ), Vector( 18, 18, 16 ) );
		}
		pShip->m_vecWish = vecDir;
		pShip->m_vecDir  = vecDir;
		pShip->pev->velocity = vecDir * BLASTER_SHIP_SPEED;
	}
}
#endif

void CBlaster::Reload( void )
{
}

void CBlaster::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	int iAnim;
	float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0, 1 );
	if ( flRand <= 0.5 )
	{
		iAnim              = BLASTER_IDLE1;
		m_flTimeWeaponIdle = ( 91.0 / 29.0 );
	}
	else if ( flRand <= 0.7 )
	{
		iAnim              = BLASTER_IDLE2;
		m_flTimeWeaponIdle = ( 91.0 / 29.0 );
	}
	else if ( flRand <= 0.9 )
	{
		iAnim              = BLASTER_IDLE3;
		m_flTimeWeaponIdle = ( 91.0 / 29.0 );
	}
	else
	{
		iAnim              = BLASTER_FIDGET;
		m_flTimeWeaponIdle = ( 91.0 / 18.0 );
	}

	SendWeaponAnim( iAnim, UseDecrement() ? 1 : 0, 0 );
}

#endif
