
#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "items/item_evolution.h"
#include "core/player.h"
#include "ai/monsters.h"
#include "ai/soundent.h"
#include "gameplay/gamerules.h"
#include "shake.h"
#include "weapons/weapon_base.h"
#include "weapons/weapon_damage.h"
#include "weapons/projectile_grenade.h"
#include "rcr/grenade/sv_grenade.h"
#include "rcr/grenade/sv_launch.h"
#include "rcr/grenade/sv_register.h"
#include "rcr/effects/sv_effects.h"

extern int gmsgFlashRing;
#include "rcr/grenade/sv_killname.h"

#define FLASH_RADIUS 1000.0f
#define FLASH_FADE   0.5f
#define FLASH_TIME   3.0f

#define LAUNCH_RADIUS 300.0f
#define LAUNCH_SPEED  900.0f

#define STICKY_RADIUS 500.0f
#define STICKY_TIME   5.0f
#define STICKY_DAMAGE 100.0f
#define STICKY_FLIGHT 10.0f

#define GRAVITY_RADIUS 900.0f
#define GRAVITY_TIME   8.0f
#define GRAVITY_DAMAGE 90.0f
#define GRAVITY_RISE   55.0f
#define GRAVITY_KILL   8.0f

#define PULL_ACCEL     1400.0f
#define PULL_MAX_SPEED 700.0f
#define PULL_HOP       220.0f
#define PULL_LIFT      700.0f

static int s_sSmoke, s_sRing, s_sFlash, s_sGlow, s_sTele;

static cvar_t s_cvarSelf = { "rcr_grenade_self", "1" };

void Grenade_Register( void )
{
	CVAR_REGISTER( &s_cvarSelf );
}

static BOOL SelfHarm( void )
{
	return CVAR_GET_FLOAT( "rcr_grenade_self" ) != 0;
}

static CBaseEntity *Thrower( entvars_t *pev )
{
	if ( !pev->euser4 || pev->euser4->free )
		return NULL;
	return CBaseEntity::Instance( pev->euser4 );
}

static BOOL IsVictim( CBaseEntity *pTarget, entvars_t *pevSelf, int iFlags )
{
	if ( !pTarget || pTarget->pev == pevSelf || !( pTarget->pev->flags & iFlags ) || TestMode_BlocksEffects( pTarget ) )
		return FALSE;
	if ( !pTarget->IsAlive() || pTarget->pev->deadflag != DEAD_NO )
		return FALSE;
	if ( pTarget->pev->takedamage == DAMAGE_NO || pTarget->pev->solid == SOLID_NOT || ( pTarget->pev->effects & EF_NODRAW ) )
		return FALSE;

	CBaseEntity *pThrower = Thrower( pevSelf );
	if ( pThrower )
	{
		if ( pTarget == pThrower )
		{
			if ( !SelfHarm() )
				return FALSE;
		}
		else if ( pTarget->IsPlayer() && g_pGameRules->PlayerRelationship( pThrower, pTarget ) == GR_TEAMMATE )
			return FALSE;
	}
	return TRUE;
}

static BOOL CanSee( entvars_t *pevSelf, const Vector &vecFrom, const Vector &vecTo, CBaseEntity *pTarget )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, vecTo, ignore_monsters, ENT( pevSelf ), &tr );
	return tr.flFraction >= 1.0f || tr.pHit == pTarget->edict();
}

static void Light( const Vector &vecOrigin, int iRadius, int r, int g, int b, int iLife )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_DLIGHT );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_BYTE( iRadius / 10 );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( iLife );
	WRITE_BYTE( 10 );
	MESSAGE_END();
}

static void Sprite( const Vector &vecOrigin, int iSprite, int iScale )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_SPRITE );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_SHORT( iSprite );
	WRITE_BYTE( iScale );
	WRITE_BYTE( 255 );
	MESSAGE_END();
}

static void Ring( const Vector &vecOrigin, float flRadius, int r, int g, int b )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z + flRadius * 3 );
	WRITE_SHORT( s_sRing );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 24 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( 220 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

class CRlGrenade : public CGrenade
{
  public:
	int ObjectCaps( void ) { return CGrenade::ObjectCaps() | FCAP_DONT_SAVE; }
	void Spawn( void );
	void Launch( entvars_t *pevOwner, Vector vecVelocity, float flTime, int iKind );

	void EXPORT FlightThink( void );
	void EXPORT StickTouch( CBaseEntity *pOther );
	void EXPORT StickyThink( void );
	void EXPORT GravityThink( void );
	void EXPORT KillTouch( CBaseEntity *pOther );

	void Flash( void );
	void Throw_Up( void );
	void StartSticky( void );
	void StartGravity( void );
	void Pull( float flRadius, int iFlags, CBaseEntity *pCentre );
	void Annihilate( CBaseEntity *pTarget );
	void Blast( float flDamage );

	int m_iKind;
	EHANDLE m_hStuck;
	BOOL m_bOnEntity;
	Vector m_vecOffset;
	float m_flEnd;
	float m_flLastPull;
	float m_flNextShow;
};
LINK_ENTITY_TO_CLASS( rl_grenade, CRlGrenade );

void CRlGrenade::Spawn( void )
{
	pev->classname = MAKE_STRING( "grenade" );
	pev->movetype  = MOVETYPE_BOUNCE;
	pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pev ), "models/rl_w_grenade.mdl" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	pev->gravity       = 0.5;
	pev->friction      = 0.8;
	m_fRegisteredSound = FALSE;
}

void CRlGrenade::Launch( entvars_t *pevOwner, Vector vecVelocity, float flTime, int iKind )
{
	static const int s_trail[4][3] = { { 255, 255, 255 }, { 80, 255, 120 }, { 255, 140, 0 }, { 170, 90, 255 } };

	m_iKind       = iKind;
	pev->owner    = ENT( pevOwner );
	pev->euser4   = ENT( pevOwner );
	pev->velocity = vecVelocity;
	pev->angles   = UTIL_VecToAngles( vecVelocity );
	pev->sequence = RANDOM_LONG( 3, 6 );
	pev->framerate = 1.0;
	pev->dmgtime   = gpGlobals->time + flTime;

	if ( iKind == RL_GRENADE_STICKY )
	{
		m_flEnd = gpGlobals->time + STICKY_FLIGHT;
		SetTouch( &CRlGrenade::StickTouch );
	}
	else
	{
		if ( flTime < 0.1f )
			pev->velocity = g_vecZero;
		SetTouch( &CGrenade::BounceTouch );
	}
	SetThink( &CRlGrenade::FlightThink );
	pev->nextthink = gpGlobals->time + ( flTime < 0.1f ? 0.0f : 0.1f );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( entindex() );
	WRITE_SHORT( s_sSmoke );
	WRITE_BYTE( 8 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( s_trail[iKind][0] );
	WRITE_BYTE( s_trail[iKind][1] );
	WRITE_BYTE( s_trail[iKind][2] );
	WRITE_BYTE( 200 );
	MESSAGE_END();
}

void CRlGrenade::FlightThink( void )
{
	if ( !IsInWorld() )
	{
		UTIL_Remove( this );
		return;
	}

	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + 0.1f;

	if ( pev->waterlevel != 0 && pev->movetype != MOVETYPE_FLY )
	{
		pev->velocity  = pev->velocity * 0.5;
		pev->framerate = 0.2;
	}

	if ( m_iKind == RL_GRENADE_STICKY )
	{
		if ( m_flEnd <= gpGlobals->time )
			StartSticky();
		return;
	}

	if ( m_iKind == RL_GRENADE_GRAVITY && pev->dmgtime - 0.75f < gpGlobals->time && ( pev->flags & FL_ONGROUND ) )
	{
		pev->movetype = MOVETYPE_FLY;
		pev->velocity = Vector( 0, 0, GRAVITY_RISE * 1.3333334f );
		pev->flags &= ~FL_ONGROUND;
		pev->origin.z += 1.0;
		UTIL_SetOrigin( pev, pev->origin );
		SetTouch( NULL );
		pev->framerate = 3.0;
	}

	if ( pev->dmgtime > gpGlobals->time )
		return;

	if ( m_iKind == RL_GRENADE_FLASH )
		Flash();
	else if ( m_iKind == RL_GRENADE_LAUNCH )
		Throw_Up();
	else
		StartGravity();
}

void CRlGrenade::Flash( void )
{
	const Vector vecOrigin = pev->origin + Vector( 0, 0, 8 );
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );
		if ( !IsVictim( pPlayer, pev, FL_CLIENT | FL_FAKECLIENT ) )
			continue;
		const Vector vecEyes = pPlayer->pev->origin + pPlayer->pev->view_ofs;
		if ( ( vecEyes - vecOrigin ).Length() > FLASH_RADIUS || !CanSee( pev, vecOrigin, vecEyes, pPlayer ) )
			continue;
		UTIL_ScreenFade( pPlayer, Vector( 255, 255, 255 ), FLASH_FADE, FLASH_TIME - FLASH_FADE, 255, FFADE_IN );
		pPlayer->pev->fuser4 = gpGlobals->time + FLASH_TIME;
		if ( pPlayer->pev->flags & FL_CLIENT )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgFlashRing, NULL, pPlayer->pev );
			MESSAGE_END();
		}
	}

	Light( vecOrigin, 800, 255, 255, 255, 4 );
	Sprite( vecOrigin, s_sFlash, 40 );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/electro4.wav", 1.0, ATTN_NORM );
	UTIL_Remove( this );
}

void CRlGrenade::Throw_Up( void )
{
	const Vector vecOrigin = pev->origin + Vector( 0, 0, 8 );
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pEntity = UTIL_PlayerByIndex( i );
		if ( !IsVictim( pEntity, pev, FL_CLIENT | FL_FAKECLIENT ) )
			continue;
		if ( ( pEntity->Center() - vecOrigin ).Length() > LAUNCH_RADIUS || !CanSee( pev, vecOrigin, pEntity->Center(), pEntity ) )
			continue;
		CBasePlayer *pPlayer  = (CBasePlayer *)pEntity;
		pPlayer->pev->velocity.z = LAUNCH_SPEED;
		pPlayer->pev->flags &= ~FL_ONGROUND;
		pPlayer->SetLaunched( Thrower( pev ) );
	}

	Ring( vecOrigin, LAUNCH_RADIUS, 80, 255, 120 );
	Light( vecOrigin, 300, 80, 255, 120, 4 );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/mortarhit.wav", 1.0, ATTN_NORM );
	UTIL_Remove( this );
}

void CRlGrenade::StickTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->euser4 || TestMode_BlocksEffects( pOther ) )
		return;
	const BOOL bBody = ( pOther->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) != 0;
	if ( !bBody && !pOther->IsBSPModel() )
		return;

	if ( pOther->edict() != INDEXENT( 0 ) )
	{
		m_hStuck    = pOther;
		m_bOnEntity = TRUE;
		m_vecOffset = pev->origin - pOther->pev->origin;
	}
	StartSticky();
}

void CRlGrenade::StartSticky( void )
{
	SetTouch( NULL );
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;
	pev->owner    = NULL;
	pev->velocity = g_vecZero;
	pev->framerate = 0;
	m_flEnd       = gpGlobals->time + STICKY_TIME;
	m_flLastPull  = gpGlobals->time;
	m_flNextShow  = gpGlobals->time;
	SetThink( &CRlGrenade::StickyThink );
	pev->nextthink = gpGlobals->time + 0.01f;
	CSoundEnt::InsertSound( bits_SOUND_DANGER, pev->origin, 500, STICKY_TIME );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/mine_activate.wav", 1.0, ATTN_NORM );
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "debris/beamstart2.wav", 1.0, ATTN_NORM );
}

void CRlGrenade::StickyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.02f;

	CBaseEntity *pStuck = NULL;
	if ( m_bOnEntity )
	{
		pStuck = m_hStuck;
		const BOOL bBody = pStuck && ( pStuck->pev->flags & ( FL_CLIENT | FL_MONSTER ) );
		if ( !pStuck || ( pStuck->pev->effects & EF_NODRAW ) || ( bBody && !pStuck->IsAlive() ) ||
		     TestMode_BlocksEffects( pStuck ) )
		{
			m_bOnEntity   = FALSE;
			pStuck        = NULL;
			pev->movetype = MOVETYPE_TOSS;
		}
		else
			UTIL_SetOrigin( pev, pStuck->pev->origin + m_vecOffset );
	}

	if ( m_flEnd <= gpGlobals->time )
	{
		Blast( STICKY_DAMAGE );
		return;
	}

	if ( pStuck )
		Fx_Tile( pStuck, FX_PULL );
	if ( gpGlobals->time - m_flLastPull >= 0.05f )
		Pull( STICKY_RADIUS, FL_CLIENT | FL_FAKECLIENT, pStuck );

	if ( m_flNextShow <= gpGlobals->time )
	{
		m_flNextShow = gpGlobals->time + 0.5f;
		Light( pev->origin, 200, 255, 140, 0, 3 );
		Sprite( pev->origin, s_sGlow, 8 );
	}
}

void CRlGrenade::StartGravity( void )
{
	pev->velocity = g_vecZero;
	pev->movetype = MOVETYPE_FLY;
	pev->owner    = NULL;
	pev->solid    = SOLID_TRIGGER;
	UTIL_SetSize( pev, Vector( -8, -8, -8 ), Vector( 8, 8, 8 ) );
	UTIL_SetOrigin( pev, pev->origin );
	pev->framerate = 2.0;
	m_flEnd        = gpGlobals->time + GRAVITY_TIME;
	m_flLastPull   = gpGlobals->time;
	m_flNextShow   = gpGlobals->time;
	SetTouch( &CRlGrenade::KillTouch );
	SetThink( &CRlGrenade::GravityThink );
	pev->nextthink = gpGlobals->time + 0.05f;
	CSoundEnt::InsertSound( bits_SOUND_DANGER, pev->origin, 500, GRAVITY_TIME );
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "debris/beamstart7.wav", 1.0, ATTN_NORM );
}

void CRlGrenade::GravityThink( void )
{
	StudioFrameAdvance();
	pev->nextthink = gpGlobals->time + 0.05f;

	if ( m_flEnd <= gpGlobals->time )
	{
		Blast( GRAVITY_DAMAGE );
		return;
	}

	Pull( GRAVITY_RADIUS, FL_CLIENT | FL_FAKECLIENT | FL_MONSTER, NULL );

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, 64 ) ) != NULL )
	{
		if ( !IsVictim( pEntity, pev, FL_CLIENT | FL_FAKECLIENT | FL_MONSTER ) )
			continue;
		BOOL bTouches = TRUE;
		for ( int i = 0; i < 3; i++ )
		{
			if ( pev->origin[i] < pEntity->pev->absmin[i] - GRAVITY_KILL || pev->origin[i] > pEntity->pev->absmax[i] + GRAVITY_KILL )
				bTouches = FALSE;
		}
		if ( bTouches && CanSee( pev, pev->origin, pEntity->Center(), pEntity ) )
			Annihilate( pEntity );
	}

	if ( m_flNextShow <= gpGlobals->time )
	{
		m_flNextShow = gpGlobals->time + 0.4f;
		Sprite( pev->origin, s_sTele, 8 );
		Light( pev->origin, 250, 170, 90, 255, 5 );
	}
}

void CRlGrenade::KillTouch( CBaseEntity *pOther )
{
	if ( IsVictim( pOther, pev, FL_CLIENT | FL_FAKECLIENT | FL_MONSTER ) )
		Annihilate( pOther );
}

void CRlGrenade::Annihilate( CBaseEntity *pTarget )
{
	CBaseEntity *pThrower = Thrower( pev );
	CGrenadeKillName name( pev, "grenade_gravity" );
	pTarget->TakeDamage( pev, pThrower ? pThrower->pev : pev, 50000, DMG_BLAST | DMG_ALWAYSGIB );
}

void CRlGrenade::Pull( float flRadius, int iFlags, CBaseEntity *pCentre )
{
	float flStep = gpGlobals->time - m_flLastPull;
	if ( flStep > 0.1f )
		flStep = 0.1f;
	m_flLastPull = gpGlobals->time;

	CBaseEntity *pThrower = Thrower( pev );
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, flRadius ) ) != NULL )
	{
		if ( pEntity == pCentre || !IsVictim( pEntity, pev, iFlags ) )
			continue;
		Fx_Tile( pEntity, FX_PULL );
		Vector vecTo       = pev->origin - pEntity->Center();
		const float flDist = vecTo.Length();
		if ( flDist < 1.0f )
			continue;
		const float flClose = flDist < flRadius ? 1.0f - flDist / flRadius : 0.0f;

		Vector vecVelocity = pEntity->pev->velocity + vecTo * ( PULL_ACCEL * ( 1.0f + flClose ) * flStep / flDist );
		if ( pEntity->pev->flags & FL_ONGROUND )
		{
			if ( flDist > 40.0f )
			{
				if ( vecVelocity.z < PULL_HOP )
					vecVelocity.z = PULL_HOP;
				pEntity->pev->flags &= ~FL_ONGROUND;
			}
		}
		else
			vecVelocity.z += PULL_LIFT * flStep;

		const float flSpeed = vecVelocity.Length();
		if ( flSpeed > PULL_MAX_SPEED )
			vecVelocity = vecVelocity * ( PULL_MAX_SPEED / flSpeed );
		if ( pThrower && vecVelocity != pEntity->pev->velocity )
			PowerUp_AttackHit( pEntity, pev, pThrower->pev );
		pEntity->pev->velocity = vecVelocity;
	}
}

void CRlGrenade::Blast( float flDamage )
{
	STOP_SOUND( ENT( pev ), CHAN_VOICE, m_iKind == RL_GRENADE_STICKY ? "debris/beamstart2.wav" : "debris/beamstart7.wav" );
	SetTouch( NULL );
	pev->dmg   = flDamage;
	pev->solid = SOLID_NOT;

	CBaseEntity *pThrower = Thrower( pev );
	float flTakeDamage    = DAMAGE_NO;
	const BOOL bSpare = pThrower && !SelfHarm();
	if ( bSpare )
	{
		flTakeDamage              = pThrower->pev->takedamage;
		pThrower->pev->takedamage = DAMAGE_NO;
	}
	pev->owner = pThrower ? pThrower->edict() : NULL;
	CGrenadeKillName name( pev, m_iKind == RL_GRENADE_STICKY ? "grenade_sticky" : "grenade_gravity" );
	Detonate();
	if ( bSpare )
		pThrower->pev->takedamage = flTakeDamage;
}

void RlGrenade_Precache( void )
{
	PRECACHE_MODEL( "models/rl_w_grenade.mdl" );
	s_sSmoke = PRECACHE_MODEL( "sprites/smoke.spr" );
	s_sRing  = PRECACHE_MODEL( "sprites/shockwave.spr" );
	s_sFlash = PRECACHE_MODEL( "sprites/animglow01.spr" );
	s_sGlow  = PRECACHE_MODEL( "sprites/xflare1.spr" );
	s_sTele  = PRECACHE_MODEL( "sprites/b-tele1.spr" );
	Launch_Precache();
	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "rcr/flashring.wav" );
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
	PRECACHE_SOUND( "weapons/mine_activate.wav" );
	PRECACHE_SOUND( "debris/beamstart2.wav" );
	PRECACHE_SOUND( "debris/beamstart7.wav" );
}

void RlGrenade_Throw( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float flTime, int iKind )
{
	CRlGrenade *pGrenade = GetClassPtr( (CRlGrenade *)NULL );
	PowerUp_TrackAttack( pGrenade );
	pGrenade->Spawn();
	UTIL_SetOrigin( pGrenade->pev, vecStart );
	pGrenade->Launch( pevOwner, vecVelocity, flTime, iKind );
}

void RlGrenade_RemoveAll( edict_t *pThrower )
{
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, "grenade" ) ) != NULL )
	{
		if ( pEntity->pev->euser4 == pThrower )
			UTIL_Remove( pEntity );
	}
}
