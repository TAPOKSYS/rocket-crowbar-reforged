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
#include "rcr/glock/weapon_glock.h"
#include "ai/nodes.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#else
int HUD_HasPowerUp( void );
#endif
#include "gameplay/gamerules.h"
#ifndef CLIENT_DLL
#include "shake.h"
#include "rcr/testmode/sv_testmode.h"
extern int gmsgGlkDrip;
#endif

#define GLOCK_GIB_REFIRE      0.15f
#define GLOCK_POWER_REFIRE    0.25f
#define GLOCK_ACID_ENERGY     5
#define GLOCK_GAS_ENERGY      8
#define GLOCK_GIB_AMMO        1
#define GLOCK_GIB_SPEED       800.0f
#define GLOCK_GIB_LIFT        40.0f
#define GLOCK_LUMP_GRAVITY    0.15f
#define GLOCK_GIB_BOUNCES     1
#define GLOCK_GIB_LIFE        30.0f
#define GLOCK_GIB_REST_LIFE   3.0f
#define GLOCK_GIB_DAMAGE      30.0f
#define GLOCK_ACIDGIB_DAMAGE  60.0f
#define GLOCK_ACIDGIB_SPLASH  40.0f
#define GLOCK_ACIDGIB_RADIUS  96.0f

#define GLOCK_STICKY_REFIRE      0.35f
#define GLOCK_STICKY_AMMO        2
#define GLOCK_STICKY_IMPACT      25.0f
#define GLOCK_STICKY_FUSE        2.0f
#define GLOCK_STICKY_BURST       50.0f
#define GLOCK_STICKY_BURSTRADIUS 128.0f
#define GLOCK_ACID_IMPACT        35.0f
#define GLOCK_ACID_TICKS         6
#define GLOCK_ACID_TICK          0.5f
#define GLOCK_ACID_TICKDAMAGE    20.0f
#define GLOCK_ACID_RADIUS        64.0f
#define GLOCK_ACID_MOVESPEED     200.0f
#define GLOCK_ACID_MOVEFRACTION  0.75f
#define GLOCK_STICKY_THINK       0.01f
#define GLOCK_STICKY_TELL        0.25f
#define GLOCK_STICKY_SLOW        0.5f

#ifndef CLIENT_DLL
static int s_iGibTrail;

static int GlockColor( BOOL bAcid )
{
	return bAcid ? BLOOD_COLOR_YELLOW : BLOOD_COLOR_RED;
}

static void GlockSplat( const Vector &vecAt, BOOL bAcid, int iScale )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_BLOODSPRITE );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	WRITE_SHORT( g_sModelIndexBloodSpray );
	WRITE_SHORT( g_sModelIndexBloodDrop );
	WRITE_BYTE( GlockColor( bAcid ) );
	WRITE_BYTE( iScale );
	MESSAGE_END();
}

static void GlockDress( CBaseEntity *pLump, BOOL bAcid )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( pLump->entindex() );
	WRITE_SHORT( s_iGibTrail );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 4 );
	WRITE_BYTE( bAcid ? 90 : 200 );
	WRITE_BYTE( bAcid ? 255 : 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 200 );
	MESSAGE_END();

	if ( bAcid )
	{
		pLump->pev->renderfx    = kRenderFxGlowShell;
		pLump->pev->rendercolor = Vector( 90, 255, 0 );
		pLump->pev->renderamt   = 16;
	}
}

static BOOL GlockCanHurt( CBaseEntity *pEntity )
{
	return pEntity->pev->takedamage != DAMAGE_NO && !( pEntity->pev->effects & EF_NODRAW ) && !TestMode_BlocksEffects( pEntity );
}

static BOOL GlockSees( const Vector &vecFrom, CBaseEntity *pEntity )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, pEntity->Center(), ignore_monsters, NULL, &tr );
	return tr.flFraction >= 1.0 || tr.pHit == pEntity->edict();
}

static void GlockSplash( const Vector &vecCenter, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage,
                         float flRadius, CBaseEntity *pSkip, int bitsDamageType )
{
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, flRadius ) ) != NULL )
	{
		if ( pEntity == pSkip || !GlockCanHurt( pEntity ) || !GlockSees( vecCenter, pEntity ) )
			continue;
		float flAmount = flDamage * ( 1.0f - ( pEntity->Center() - vecCenter ).Length() / flRadius );
		if ( flAmount > 0 )
			pEntity->TakeDamage( pevInflictor, pevAttacker, flAmount, bitsDamageType );
	}
}

static void GlockDirectHit( CBaseEntity *pEntity, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage,
                            TraceResult tr, const Vector &vecDir, int bitsDamageType )
{
	if ( tr.pHit != pEntity->edict() )
	{
		tr.iHitgroup = HITGROUP_GENERIC;
		tr.vecEndPos = pevInflictor->origin;
	}
	ClearMultiDamage();
	pEntity->TraceAttack( pevAttacker, flDamage, vecDir, &tr, bitsDamageType );
	ApplyMultiDamage( pevInflictor, pevAttacker );
}

class CGlockGib : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void EXPORT LifeThink( void );
	void Finish( CBaseEntity *pDirect );
	entvars_t *Attacker( void ) { return (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev; }

	EHANDLE m_hShooter;
	BOOL m_bAcid;
	int m_iBounces;
};

LINK_ENTITY_TO_CLASS( glock_gib, CGlockGib );

void CGlockGib::Precache( void )
{
	PRECACHE_MODEL( "models/hgibs.mdl" );
	PRECACHE_SOUND( "debris/bustflesh1.wav" );
	s_iGibTrail = PRECACHE_MODEL( "sprites/smoke.spr" );
}

void CGlockGib::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "glock_gib" );
	pev->movetype  = MOVETYPE_BOUNCE;
	pev->solid     = SOLID_BBOX;
	pev->gravity   = GLOCK_LUMP_GRAVITY;
	pev->friction  = 0.3;

	SET_MODEL( ENT( pev ), "models/hgibs.mdl" );
	pev->body = RANDOM_LONG( 1, 5 );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );
	pev->angles    = Vector( RANDOM_FLOAT( -90, 90 ), RANDOM_FLOAT( 0, 360 ), RANDOM_FLOAT( 0, 360 ) );
	pev->avelocity = Vector( RANDOM_FLOAT( -600, 600 ), RANDOM_FLOAT( -600, 600 ), RANDOM_FLOAT( -600, 600 ) );

	m_iBounces = GLOCK_GIB_BOUNCES;
	SetTouch( &CGlockGib::HitTouch );
	SetThink( &CGlockGib::LifeThink );
	pev->nextthink = gpGlobals->time + GLOCK_GIB_LIFE;
}

void CGlockGib::LifeThink( void )
{
	Finish( NULL );
}

void CGlockGib::Finish( CBaseEntity *pDirect )
{
	SetTouch( NULL );
	SetThink( NULL );
	GlockSplat( pev->origin, m_bAcid, m_bAcid ? 18 : 10 );
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "debris/bustflesh1.wav", 0.8, ATTN_NORM );
	if ( m_bAcid )
		GlockSplash( pev->origin, pev, Attacker(), GLOCK_ACIDGIB_SPLASH, GLOCK_ACIDGIB_RADIUS, pDirect, DMG_ACID | DMG_NEVERGIB );
	UTIL_Remove( this );
}

void CGlockGib::HitTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	pev->owner = NULL;

	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	TraceResult tr = UTIL_GetGlobalTrace();

	if ( !pOther->IsBSPModel() && GlockCanHurt( pOther ) )
	{
		GlockDirectHit( pOther, pev, Attacker(), m_bAcid ? GLOCK_ACIDGIB_DAMAGE : GLOCK_GIB_DAMAGE, tr,
		                pev->velocity.Normalize(), ( m_bAcid ? DMG_ACID : DMG_CLUB ) | DMG_NEVERGIB );
		Finish( pOther );
		return;
	}

	UTIL_BloodDecalTrace( &tr, GlockColor( m_bAcid ) );

	if ( m_iBounces > 0 )
	{
		m_iBounces--;
		GlockSplat( pev->origin, m_bAcid, 6 );
		pev->nextthink = gpGlobals->time + GLOCK_GIB_REST_LIFE;
		return;
	}

	if ( GlockCanHurt( pOther ) )
		pOther->TakeDamage( pev, Attacker(), m_bAcid ? GLOCK_ACIDGIB_DAMAGE : GLOCK_GIB_DAMAGE, m_bAcid ? DMG_ACID : DMG_CLUB );
	Finish( pOther );
}

class CGlockSticky : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT StickTouch( CBaseEntity *pOther );
	void EXPORT AttachedThink( void );
	void Burst( void );
	void Gas( void );
	void GasOne( CBaseEntity *pEntity );
	void Slow( void );
	void Release( void );
	entvars_t *Attacker( void ) { return (CBaseEntity *)m_hShooter ? m_hShooter->pev : pev; }

	EHANDLE m_hShooter;
	EHANDLE m_hHost;
	BOOL m_bAcid;
	float m_flWeaken;
	BOOL m_bOnWorld;
	BOOL m_bOnLiving;
	Vector m_vecOffset;
	Vector m_vecOut;
	float m_flHostYaw;
	float m_flNextStep;
	float m_flNextPuff;
	int m_iTicks;
	BOOL m_bSlowed;
	float m_flSavedSpeed;
	float m_flNextTell;
};

LINK_ENTITY_TO_CLASS( glock_sticky, CGlockSticky );

void CGlockSticky::Precache( void )
{
	PRECACHE_MODEL( "models/stickygib.mdl" );
	PRECACHE_SOUND( "debris/bustflesh1.wav" );
	PRECACHE_SOUND( "debris/bustflesh2.wav" );
	PRECACHE_SOUND( "squeek/sqk_blast1.wav" );
	s_iGibTrail = PRECACHE_MODEL( "sprites/smoke.spr" );
}

void CGlockSticky::Spawn( void )
{
	Precache();
	pev->classname = MAKE_STRING( "glock_sticky" );
	pev->movetype  = MOVETYPE_BOUNCE;
	pev->solid     = SOLID_BBOX;
	pev->gravity   = GLOCK_LUMP_GRAVITY;
	pev->friction  = 0.3;

	SET_MODEL( ENT( pev ), "models/stickygib.mdl" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );
	pev->angles    = Vector( RANDOM_FLOAT( -90, 90 ), RANDOM_FLOAT( 0, 360 ), RANDOM_FLOAT( 0, 360 ) );
	pev->avelocity = Vector( RANDOM_FLOAT( -600, 600 ), RANDOM_FLOAT( -600, 600 ), RANDOM_FLOAT( -600, 600 ) );

	SetTouch( &CGlockSticky::StickTouch );
	SetThink( &CGlockSticky::SUB_Remove );
	pev->nextthink = gpGlobals->time + GLOCK_GIB_LIFE;
}

void CGlockSticky::StickTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;

	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	BOOL bBrush = pOther->IsBSPModel();
	if ( !bBrush && !GlockCanHurt( pOther ) )
		return;

	TraceResult tr      = UTIL_GetGlobalTrace();
	Vector vecFlight    = pev->velocity.Normalize();
	m_vecOut            = -vecFlight;
	m_bOnWorld          = ENTINDEX( pOther->edict() ) == 0;
	m_bOnLiving         = !bBrush && ( pOther->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) && pOther->IsAlive();

	SetTouch( NULL );
	pev->movetype  = MOVETYPE_NONE;
	pev->solid     = SOLID_NOT;
	pev->velocity  = g_vecZero;
	pev->avelocity = g_vecZero;
	UTIL_SetOrigin( pev, pev->origin );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_KILLBEAM );
	WRITE_SHORT( entindex() );
	MESSAGE_END();

	if ( !m_bOnWorld )
	{
		m_hHost     = pOther;
		m_vecOffset = pev->origin - pOther->pev->origin;
		m_flHostYaw = pOther->pev->angles.y;
	}

	if ( bBrush )
		UTIL_BloodDecalTrace( &tr, GlockColor( m_bAcid ) );

	GlockSplat( pev->origin, m_bAcid, 10 );
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "debris/bustflesh2.wav", 0.8, ATTN_NORM );

	m_iTicks       = 0;
	m_flNextStep   = gpGlobals->time + ( m_bAcid ? GLOCK_ACID_TICK : GLOCK_STICKY_FUSE );
	m_flNextPuff   = gpGlobals->time;
	SetThink( &CGlockSticky::AttachedThink );
	pev->nextthink = gpGlobals->time + GLOCK_STICKY_THINK;

	if ( GlockCanHurt( pOther ) )
		GlockDirectHit( pOther, pev, Attacker(), ( m_bAcid ? GLOCK_ACID_IMPACT : GLOCK_STICKY_IMPACT ) * ( 1.0f - m_flWeaken ), tr,
		                vecFlight, ( m_bAcid ? DMG_ACID : DMG_CLUB ) | DMG_NEVERGIB );
	if ( m_bOnLiving && !pOther->IsAlive() )
		UTIL_Remove( this );
	else
		Slow();
}

void CGlockSticky::Slow( void )
{
	CBaseEntity *pHost = m_hHost;
	if ( !m_bOnLiving || !pHost || !( pHost->pev->flags & FL_CLIENT ) || !pHost->IsAlive() )
		return;

	if ( !m_bSlowed )
	{
		m_bSlowed      = TRUE;
		m_flSavedSpeed = pHost->pev->maxspeed;
		CBaseEntity *pOther = NULL;
		while ( ( pOther = UTIL_FindEntityByClassname( pOther, "glock_sticky" ) ) != NULL )
		{
			CGlockSticky *pLump = (CGlockSticky *)pOther;
			if ( pLump != this && pLump->m_bSlowed && (CBaseEntity *)pLump->m_hHost == pHost )
			{
				m_flSavedSpeed = pLump->m_flSavedSpeed;
				break;
			}
		}
		if ( m_flSavedSpeed <= 0 )
			m_flSavedSpeed = CVAR_GET_FLOAT( "sv_maxspeed" );
	}

	const float flSlow = m_flSavedSpeed * GLOCK_STICKY_SLOW;
	if ( pHost->pev->maxspeed != flSlow )
		g_engfuncs.pfnSetClientMaxspeed( pHost->edict(), flSlow );

	if ( pHost->IsPlayer() && m_flNextTell <= gpGlobals->time )
	{
		m_flNextTell = gpGlobals->time + GLOCK_STICKY_TELL;
		UTIL_ScreenFade( pHost, m_bAcid ? Vector( 60, 220, 0 ) : Vector( 200, 10, 10 ), 0.3f, GLOCK_STICKY_TELL + 0.15f,
		                 m_bAcid ? 55 : 60, FFADE_IN );
		MESSAGE_BEGIN( MSG_ONE, gmsgGlkDrip, NULL, pHost->pev );
		WRITE_BYTE( m_bAcid ? 2 : 1 );
		MESSAGE_END();
	}
}

void CGlockSticky::Release( void )
{
	if ( !m_bSlowed )
		return;
	m_bSlowed = FALSE;

	CBaseEntity *pHost = m_hHost;
	if ( !pHost || !( pHost->pev->flags & FL_CLIENT ) )
		return;
	CBaseEntity *pOther = NULL;
	while ( ( pOther = UTIL_FindEntityByClassname( pOther, "glock_sticky" ) ) != NULL )
	{
		CGlockSticky *pLump = (CGlockSticky *)pOther;
		if ( pLump != this && pLump->m_bSlowed && (CBaseEntity *)pLump->m_hHost == pHost && !( pLump->pev->flags & FL_KILLME ) )
			return;
	}
	if ( pHost->pev->maxspeed == m_flSavedSpeed * GLOCK_STICKY_SLOW )
		g_engfuncs.pfnSetClientMaxspeed( pHost->edict(), m_flSavedSpeed );
}

void CGlockSticky::AttachedThink( void )
{
	pev->nextthink = gpGlobals->time + GLOCK_STICKY_THINK;

	if ( !m_bOnWorld )
	{
		CBaseEntity *pHost = m_hHost;
		if ( TestMode_BlocksEffects( pHost ) )
		{
			Release();
			UTIL_Remove( this );
			return;
		}
		BOOL bGone         = !pHost || ( pHost->pev->effects & EF_NODRAW );

		if ( bGone || ( m_bOnLiving && !pHost->IsAlive() ) )
		{
			Release();
			if ( m_bAcid )
				UTIL_Remove( this );
			else
				Burst();
			return;
		}

		float flTurn = ( pHost->pev->angles.y - m_flHostYaw ) * ( M_PI / 180.0 );
		Vector vecAt( m_vecOffset.x * cos( flTurn ) - m_vecOffset.y * sin( flTurn ),
		              m_vecOffset.x * sin( flTurn ) + m_vecOffset.y * cos( flTurn ), m_vecOffset.z );
		UTIL_SetOrigin( pev, pHost->pev->origin + vecAt );
		Slow();
	}

	if ( m_bAcid && m_flNextPuff <= gpGlobals->time )
	{
		m_flNextPuff = gpGlobals->time + 0.25;
		GlockSplat( pev->origin + Vector( RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( 0, 24 ) ), TRUE, 8 );
	}

	if ( m_flNextStep > gpGlobals->time )
		return;

	if ( !m_bAcid )
	{
		Burst();
		return;
	}

	m_flNextStep += GLOCK_ACID_TICK;
	Gas();
	if ( ++m_iTicks >= GLOCK_ACID_TICKS )
	{
		Release();
		UTIL_Remove( this );
	}
}

void CGlockSticky::Burst( void )
{
	SetThink( NULL );
	Release();
	Vector vecCenter   = pev->origin + m_vecOut * 4;
	CBaseEntity *pHost = m_hHost;

	GlockSplat( vecCenter, FALSE, 30 );
	GlockSplat( vecCenter + Vector( 0, 0, 20 ), FALSE, 20 );
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "squeek/sqk_blast1.wav", 1, ATTN_NORM );

	if ( m_bOnLiving && pHost && pHost->IsAlive() && GlockCanHurt( pHost ) )
		pHost->TakeDamage( pev, Attacker(), GLOCK_STICKY_BURST * ( 1.0f - m_flWeaken ), DMG_CLUB );
	else
		pHost = NULL;

	GlockSplash( vecCenter, pev, Attacker(), GLOCK_STICKY_BURST * ( 1.0f - m_flWeaken ), GLOCK_STICKY_BURSTRADIUS, pHost, DMG_CLUB );
	UTIL_Remove( this );
}

void CGlockSticky::GasOne( CBaseEntity *pEntity )
{
	float flAmount = GLOCK_ACID_TICKDAMAGE * ( 1.0f - m_flWeaken );
	if ( pEntity->pev->velocity.Length() > GLOCK_ACID_MOVESPEED )
		flAmount *= GLOCK_ACID_MOVEFRACTION;
	pEntity->TakeDamage( pev, Attacker(), flAmount, DMG_NERVEGAS | DMG_NEVERGIB );
}

void CGlockSticky::Gas( void )
{
	if ( pev->waterlevel >= 2 || UTIL_PointContents( pev->origin ) == CONTENTS_WATER )
		return;

	Vector vecCenter   = pev->origin + m_vecOut * 4;
	CBaseEntity *pHost = m_bOnLiving ? (CBaseEntity *)m_hHost : NULL;

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecCenter, GLOCK_ACID_RADIUS ) ) != NULL )
	{
		if ( pEntity == pHost || !( pEntity->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
			continue;
		if ( !GlockCanHurt( pEntity ) || !pEntity->IsAlive() || pEntity->pev->waterlevel >= 2 )
			continue;
		if ( GlockSees( vecCenter, pEntity ) )
			GasOne( pEntity );
	}

	if ( pHost && pHost->IsAlive() && GlockCanHurt( pHost ) && pHost->pev->waterlevel < 2 )
		GasOne( pHost );
}

const char *Glock_KillName( entvars_t *pevInflictor )
{
	if ( !pevInflictor )
		return NULL;
	BOOL bGib = FClassnameIs( pevInflictor, "glock_gib" );
	if ( !bGib && !FClassnameIs( pevInflictor, "glock_sticky" ) )
		return NULL;
	CBaseEntity *pLump = CBaseEntity::Instance( pevInflictor );
	if ( !pLump )
		return "9mmhandgun";
	if ( bGib )
		return ( (CGlockGib *)pLump )->m_bAcid ? "pistol_acid" : "pistol_blood";
	return ( (CGlockSticky *)pLump )->m_bAcid ? "pistol_acidsticky" : "pistol_sticky";
}
#endif

enum glock_e
{
	GLOCK_IDLE1 = 0,
	GLOCK_IDLE2,
	GLOCK_IDLE3,
	GLOCK_SHOOT,
	GLOCK_SHOOT_EMPTY,
	GLOCK_RELOAD,
	GLOCK_RELOAD_NOT_EMPTY,
	GLOCK_DRAW,
	GLOCK_HOLSTER,
	GLOCK_ADD_SILENCER
};

LINK_ENTITY_TO_CLASS( weapon_glock, CGlock );
LINK_ENTITY_TO_CLASS( weapon_9mmhandgun, CGlock );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_9mmhandgun, 300 );
#endif

void CGlock::Spawn()
{
	pev->classname = MAKE_STRING( "weapon_9mmhandgun" );
	Precache();
	m_iId = WEAPON_GLOCK;
	SET_MODEL( ENT( pev ), "models/w_9mmhandgun.mdl" );

	m_iDefaultAmmo = GLOCK_DEFAULT_GIVE;

	FallInit();
}

void CGlock::Precache( void )
{
	PRECACHE_MODEL( "models/v_9mmhandgun.mdl" );
	PRECACHE_MODEL( "models/w_9mmhandgun.mdl" );
	PRECACHE_MODEL( "models/p_9mmhandgun.mdl" );

	m_iShell = PRECACHE_MODEL( "models/shell.mdl" );

	PRECACHE_SOUND( "items/9mmclip1.wav" );
	PRECACHE_SOUND( "items/9mmclip2.wav" );

	PRECACHE_SOUND( "weapons/pl_gun1.wav" );
	PRECACHE_SOUND( "weapons/pl_gun2.wav" );
	PRECACHE_SOUND( "weapons/pl_gun3.wav" );

	m_usFireGlock1 = PRECACHE_EVENT( 1, "events/glock1.sc" );
	m_usFireGlock2 = PRECACHE_EVENT( 1, "events/glock2.sc" );

#ifndef CLIENT_DLL
	UTIL_PrecacheOther( "glock_gib" );
	UTIL_PrecacheOther( "glock_sticky" );
#endif
}

int CGlock::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = "9mm";
	p->iMaxAmmo1 = WEAPON_GET_MAX_AMMO( "9mm", _9MM_MAX_CARRY );
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = GLOCK_MAX_CLIP;
	p->iSlot     = 1;
	p->iPosition = 0;
	p->iFlags    = 0;
	p->iId = m_iId = WEAPON_GLOCK;
	p->iWeight     = GLOCK_WEIGHT;

	return 1;
}

BOOL CGlock::Deploy()
{
	return DefaultDeploy( "models/v_9mmhandgun.mdl", "models/p_9mmhandgun.mdl", GLOCK_DRAW, "onehanded",  0 );
}

void CGlock::PrimaryAttack( void )
{
	if ( m_iClip < GLOCK_GIB_AMMO )
	{
		if ( m_fFireOnEmpty )
		{
			PlayEmptySound();
			m_flNextPrimaryAttack = GetNextAttackDelay( 0.2 );
		}

		return;
	}

	Throw( "glock_gib", GLOCK_GIB_AMMO, GLOCK_GIB_REFIRE );
}

void CGlock::SecondaryAttack( void )
{
	if ( m_iClip < GLOCK_STICKY_AMMO && ( m_iClip <= 0 || m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] > 0 ) )
	{
		Reload();
		PlayEmptySound();
		m_flNextSecondaryAttack = UTIL_WeaponTimeBase() + 0.2;
		return;
	}

	Throw( "glock_sticky", GLOCK_STICKY_AMMO, GLOCK_STICKY_REFIRE );
}

void CGlock::Throw( const char *pszLump, int iCost, float flRefire )
{
	const int iAmmo      = min( m_iClip, iCost );
	const float flWeaken = 1.0f - (float)iAmmo / iCost;
	Difficulty_SpendClip( m_pPlayer, m_iClip, m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType], iAmmo );

	m_pPlayer->pev->effects = (int)( m_pPlayer->pev->effects ) | EF_MUZZLEFLASH;
	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	m_pPlayer->m_iWeaponVolume = NORMAL_GUN_VOLUME;
	m_pPlayer->m_iWeaponFlash  = NORMAL_GUN_FLASH;

	SendWeaponAnim( m_iClip > 0 ? GLOCK_SHOOT : GLOCK_SHOOT_EMPTY, 1 );

#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON, "weapons/pl_gun3.wav", 0.9, ATTN_NORM );

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	Vector vecVelocity = gpGlobals->v_forward * GLOCK_GIB_SPEED;
	vecVelocity.z += GLOCK_GIB_LIFT;

	PowerUpAttack attack( m_pPlayer, strcmp( pszLump, "glock_gib" ) == 0 ? GLOCK_ACID_ENERGY : GLOCK_GAS_ENERGY );
	CBaseEntity *pLump = CBaseEntity::Create( (char *)pszLump, m_pPlayer->GetGunPosition(), g_vecZero, m_pPlayer->edict() );
	if ( pLump )
	{
		BOOL bAcid = m_pPlayer->m_bPowerUp;
		if ( FClassnameIs( pLump->pev, "glock_gib" ) )
		{
			( (CGlockGib *)pLump )->m_hShooter = m_pPlayer;
			( (CGlockGib *)pLump )->m_bAcid    = bAcid;
		}
		else
		{
			( (CGlockSticky *)pLump )->m_hShooter = m_pPlayer;
			( (CGlockSticky *)pLump )->m_bAcid    = bAcid;
			( (CGlockSticky *)pLump )->m_flWeaken = flWeaken;
		}
		pLump->pev->velocity = vecVelocity;
		GlockDress( pLump, bAcid );
	}
#endif

#ifdef CLIENT_DLL
	const BOOL bPowerUp = HUD_HasPowerUp() != 0;
#else
	const BOOL bPowerUp = m_pPlayer->m_bPowerUp;
#endif
	if ( bPowerUp )
		flRefire = min( flRefire, GLOCK_POWER_REFIRE );
	m_flNextPrimaryAttack = m_flNextSecondaryAttack = GetNextAttackDelay( flRefire );

	if ( !m_iClip && m_pPlayer->m_rgAmmo[m_iPrimaryAmmoType] <= 0 )
		m_pPlayer->SetSuitUpdate( "!HEV_AMO0", FALSE, 0 );

	m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
}

void CGlock::Reload( void )
{
	if ( m_pPlayer->ammo_9mm <= 0 )
		return;

	int iResult = DefaultReload( GLOCK_MAX_CLIP, m_iClip > 0 ? GLOCK_RELOAD_NOT_EMPTY : GLOCK_RELOAD, 0.75 );
	if ( iResult )
	{
		m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + UTIL_SharedRandomFloat( m_pPlayer->random_seed, 10, 15 );
	}
}

void CGlock::WeaponIdle( void )
{
	ResetEmptySound();

	m_pPlayer->GetAutoaimVector( AUTOAIM_10DEGREES );

	if ( m_flTimeWeaponIdle > UTIL_WeaponTimeBase() )
		return;

	if ( m_iClip != 0 )
	{
		int iAnim;
		float flRand = UTIL_SharedRandomFloat( m_pPlayer->random_seed, 0.0, 1.0 );

		if ( flRand <= 0.3 + 0 * 0.75 )
		{
			iAnim              = GLOCK_IDLE3;
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 49.0 / 16;
		}
		else if ( flRand <= 0.6 + 0 * 0.875 )
		{
			iAnim              = GLOCK_IDLE1;
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 60.0 / 16.0;
		}
		else
		{
			iAnim              = GLOCK_IDLE2;
			m_flTimeWeaponIdle = UTIL_WeaponTimeBase() + 40.0 / 16.0;
		}
		SendWeaponAnim( iAnim, 1 );
	}
}
