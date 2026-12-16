
#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "items/item_evolution.h"
#include "core/player.h"
#include "ai/monsters.h"
#include "gameplay/gamerules.h"
#include "weapons/weapon_base.h"
#include "weapons/weapon_damage.h"
#include "rcr/egon/sv_egon.h"
#include "rcr/egon/sv_killname.h"

#define CLOT_SPEED   1500.0f
#define CLOT_DAMAGE  35.0f
#define CLOT_SPLASH  15.0f
#define CLOT_RADIUS  100.0f
#define RAD_TICKS    3
#define RAD_DAMAGE   5.0f

#define SHRINK_SPEED  1200.0f
#define SHRINK_TIME   8.0f
#define SHRINK_SCALE  0.35f
#define SHRINK_GRACE  0.6f
#define SQUASH_DIST   40.0f
#define SQUASH_HEIGHT 56.0f

#define BOMB_RANGE  2048.0f
#define BOMB_WAIT   0.5f
#define BOMB_FUSE   6.0f
#define BOMB_SPEED  320.0f
#define BOMB_NEAR   90.0f
#define BOMB_RADIUS 300.0f
#define BOMB_DAMAGE 300.0f

#define NUKE_START_SPEED 500.0f
#define NUKE_SPEED       1000.0f
#define NUKE_TURN        6.0f
#define NUKE_ARM         1.0f
#define NUKE_LIFE        15.0f
#define NUKE_RADIUS      1200.0f
#define NUKE_DAMAGE      400.0f
#define NUKE_WALL_RADIUS 600.0f
#define NUKE_WALL_PART   0.35f

static int s_sSmoke, s_sRing, s_sBeam, s_sBoom, s_sBigBoom;

static CBaseEntity *Shooter( entvars_t *pev )
{
	if ( !pev->euser4 || pev->euser4->free )
		return NULL;
	return CBaseEntity::Instance( pev->euser4 );
}

static CBasePlayer *Victim( CBaseEntity *pTarget, entvars_t *pevShooter )
{
	if ( !pTarget || pTarget->pev == pevShooter || !pTarget->IsPlayer() )
		return NULL;
	if ( !pTarget->IsAlive() || pTarget->pev->deadflag != DEAD_NO || pTarget->pev->takedamage == DAMAGE_NO )
		return NULL;
	if ( pTarget->pev->solid == SOLID_NOT || ( pTarget->pev->effects & EF_NODRAW ) )
		return NULL;
	CBaseEntity *pShooter = pevShooter ? CBaseEntity::Instance( pevShooter ) : NULL;
	if ( pShooter && g_pGameRules->PlayerRelationship( pShooter, pTarget ) == GR_TEAMMATE )
		return NULL;
	return (CBasePlayer *)pTarget;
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

static void Explosion( const Vector &vecOrigin, int iSprite, int iScale )
{
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_SHORT( iSprite );
	WRITE_BYTE( iScale );
	WRITE_BYTE( 15 );
	WRITE_BYTE( TE_EXPLFLAG_NONE );
	MESSAGE_END();
}

static void Trail( int iEntity, int iLife, int iWidth, int r, int g, int b )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( iEntity );
	WRITE_SHORT( s_sSmoke );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( 200 );
	MESSAGE_END();
}

static void KillTrail( int iEntity )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_KILLBEAM );
	WRITE_SHORT( iEntity );
	MESSAGE_END();
}

static CBaseEntity *FindOwn( const char *szClass, edict_t *pPlayer, BOOL bVictim )
{
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, szClass ) ) != NULL )
	{
		if ( ( bVictim ? pEntity->pev->euser3 : pEntity->pev->euser4 ) == pPlayer && !( pEntity->pev->flags & FL_KILLME ) )
			return pEntity;
	}
	return NULL;
}

class CRlRadiation : public CBaseEntity
{
  public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT RadiationThink( void );
	void Stop( void );
	int m_iTicks;
	float m_flWeaken;
};
LINK_ENTITY_TO_CLASS( rl_radiation, CRlRadiation );

void CRlRadiation::Stop( void )
{
	CBaseEntity *pVictim = pev->euser3 && !pev->euser3->free ? CBaseEntity::Instance( pev->euser3 ) : NULL;
	if ( pVictim )
		pVictim->pev->renderfx = pev->iuser1;
	UTIL_Remove( this );
}

void CRlRadiation::RadiationThink( void )
{
	CBaseEntity *pVictim = pev->euser3 && !pev->euser3->free ? CBaseEntity::Instance( pev->euser3 ) : NULL;
	if ( !pVictim || !pVictim->IsAlive() || TestMode_BlocksEffects( pVictim ) )
	{
		Stop();
		return;
	}
	CBaseEntity *pShooter = Shooter( pev );
	Light( pVictim->pev->origin, 120, 60, 255, 40, 5 );
	CEgonKillName name( pev, "egon_clot" );
	pVictim->TakeDamage( pev, pShooter ? pShooter->pev : pev, RAD_DAMAGE * ( 1.0f - m_flWeaken ), DMG_RADIATION );
	if ( --m_iTicks <= 0 || !pVictim->IsAlive() )
	{
		Stop();
		return;
	}
	pev->nextthink = gpGlobals->time + 1.0f;
}

static void Irradiate( CBasePlayer *pVictim, edict_t *pShooter, float flWeaken )
{
	if ( TestMode_BlocksEffects( pVictim ) )
		return;
	CRlRadiation *pRad = (CRlRadiation *)FindOwn( "rl_radiation", pVictim->edict(), TRUE );
	if ( !pRad )
	{
		pRad                 = GetClassPtr( (CRlRadiation *)NULL );
		pRad->pev->classname = MAKE_STRING( "rl_radiation" );
		pRad->pev->euser3    = pVictim->edict();
		pRad->pev->iuser1    = pVictim->pev->renderfx;
		pRad->SetThink( &CRlRadiation::RadiationThink );
		pRad->pev->nextthink = gpGlobals->time + 1.0f;
		pVictim->pev->renderfx    = kRenderFxGlowShell;
		pVictim->pev->rendercolor = Vector( 60, 255, 40 );
		pVictim->pev->renderamt   = 20;
	}
	pRad->pev->euser4 = pShooter;
	pRad->m_iTicks    = RAD_TICKS;
	pRad->m_flWeaken  = flWeaken;
}

class CRlShrink : public CBaseEntity
{
  public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT ShrinkThink( void );
	void Restore_Victim( void );
	void RunBomb( CBasePlayer *pVictim );
	void Boom( CBasePlayer *pVictim );
	CBaseEntity *Squasher( CBasePlayer *pVictim );

	BOOL m_bBomb;
	float m_flBorn;
	float m_flEnd;
	float m_flMaxSpeed;
	float m_flWeaken;
};
LINK_ENTITY_TO_CLASS( rl_shrink, CRlShrink );

void CRlShrink::Restore_Victim( void )
{
	if ( pev->euser3 && !pev->euser3->free )
	{
		entvars_t *pevVictim = VARS( pev->euser3 );
		pevVictim->scale     = 0;
		g_engfuncs.pfnSetPhysicsKeyValue( pev->euser3, "shr", "0" );
		if ( m_bBomb )
		{
			g_engfuncs.pfnSetClientMaxspeed( pev->euser3, m_flMaxSpeed );
			KillTrail( ENTINDEX( pev->euser3 ) );
		}
	}
	UTIL_Remove( this );
}

CBaseEntity *CRlShrink::Squasher( CBasePlayer *pVictim )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pOther = UTIL_PlayerByIndex( i );
		if ( !pOther || pOther == pVictim || !pOther->IsAlive() || pOther->pev->solid == SOLID_NOT )
			continue;
		if ( pOther->pev->scale > 0 && pOther->pev->scale < 1.0f )
			continue;
		const Vector vecTo = pOther->pev->origin - pVictim->pev->origin;
		if ( vecTo.Length2D() > SQUASH_DIST || fabs( vecTo.z ) > SQUASH_HEIGHT )
			continue;
		if ( g_pGameRules->PlayerRelationship( pVictim, pOther ) == GR_TEAMMATE )
			continue;
		return pOther;
	}
	return NULL;
}

void CRlShrink::ShrinkThink( void )
{
	CBaseEntity *pEntity = pev->euser3 && !pev->euser3->free ? CBaseEntity::Instance( pev->euser3 ) : NULL;
	if ( !pEntity || !pEntity->IsAlive() || TestMode_BlocksEffects( pEntity ) )
	{
		Restore_Victim();
		return;
	}
	CBasePlayer *pVictim = (CBasePlayer *)pEntity;
	pVictim->pev->scale  = SHRINK_SCALE;
	if ( pVictim->m_flNextAttack < UTIL_WeaponTimeBase() + 0.2f )
		pVictim->m_flNextAttack = UTIL_WeaponTimeBase() + 0.2f;

	if ( m_bBomb )
	{
		RunBomb( pVictim );
		return;
	}

	if ( m_flEnd <= gpGlobals->time )
	{
		Restore_Victim();
		return;
	}
	pev->nextthink = gpGlobals->time + 0.05f;

	if ( gpGlobals->time - m_flBorn < SHRINK_GRACE )
		return;
	CBaseEntity *pSquasher = Squasher( pVictim );
	if ( pSquasher )
	{
		EMIT_SOUND( ENT( pVictim->pev ), CHAN_ITEM, "common/bodysplat.wav", 1.0, ATTN_NORM );
		pVictim->pev->armorvalue = 0;
		CEgonKillName name( pSquasher->pev, "egon_stomp" );
		pVictim->TakeDamage( pSquasher->pev, pSquasher->pev, 50000, DMG_CRUSH | DMG_ALWAYSGIB );
		Restore_Victim();
	}
}

void CRlShrink::RunBomb( CBasePlayer *pVictim )
{
	pev->nextthink = gpGlobals->time + 0.01f;
	if ( gpGlobals->time - m_flBorn < BOMB_WAIT )
		return;

	CBaseEntity *pShooter = Shooter( pev );
	CBaseEntity *pBest    = NULL;
	float flBest          = 99999.0f;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pOther = UTIL_PlayerByIndex( i );
		if ( pOther == pVictim || !Victim( pOther, pShooter ? pShooter->pev : NULL ) )
			continue;
		const float flDist = ( pOther->pev->origin - pVictim->pev->origin ).Length();
		if ( flDist < flBest )
		{
			flBest = flDist;
			pBest  = pOther;
		}
	}

	if ( flBest < BOMB_NEAR || gpGlobals->time - m_flBorn > BOMB_FUSE )
	{
		Boom( pVictim );
		return;
	}
	if ( !pBest )
		return;

	Vector vecDir = pBest->pev->origin - pVictim->pev->origin;
	vecDir.z      = 0;
	vecDir        = vecDir.Normalize();
	pVictim->pev->velocity.x = vecDir.x * BOMB_SPEED;
	pVictim->pev->velocity.y = vecDir.y * BOMB_SPEED;
}

void CRlShrink::Boom( CBasePlayer *pVictim )
{
	const Vector vecOrigin = pVictim->pev->origin;
	CBaseEntity *pShooter  = Shooter( pev );
	entvars_t *pevAttacker = pShooter ? pShooter->pev : pev;

	Restore_Victim();
	pev->classname = MAKE_STRING( "egon" );
	Explosion( vecOrigin, s_sBoom, 40 );
	CEgonKillName name( pev, "egon_bomb" );
	::RadiusDamage( vecOrigin, pev, pevAttacker, BOMB_DAMAGE * ( 1.0f - m_flWeaken ), BOMB_RADIUS, CLASS_NONE, DMG_BLAST );
	if ( m_flWeaken <= 0 && pVictim->IsAlive() )
		pVictim->TakeDamage( pev, pevAttacker, 50000, DMG_BLAST | DMG_ALWAYSGIB );
}

static void Shrink( CBasePlayer *pVictim, edict_t *pShooter, BOOL bBomb, float flWeaken )
{
	if ( TestMode_BlocksEffects( pVictim ) )
		return;
	CRlShrink *pShrink = (CRlShrink *)FindOwn( "rl_shrink", pVictim->edict(), TRUE );
	if ( pShrink && pShrink->m_bBomb )
		return;
	if ( !pShrink )
	{
		pShrink                 = GetClassPtr( (CRlShrink *)NULL );
		pShrink->pev->classname = MAKE_STRING( "rl_shrink" );
		pShrink->pev->euser3    = pVictim->edict();
		pShrink->m_flBorn       = gpGlobals->time;
		pShrink->m_bBomb        = FALSE;
		pShrink->SetThink( &CRlShrink::ShrinkThink );
		pShrink->pev->nextthink = gpGlobals->time + 0.01f;
		pVictim->pev->scale     = SHRINK_SCALE;
		g_engfuncs.pfnSetPhysicsKeyValue( pVictim->edict(), "shr", "1" );
		EMIT_SOUND( ENT( pVictim->pev ), CHAN_ITEM, "debris/beamstart8.wav", 1.0, ATTN_NORM );
	}
	pShrink->pev->euser4 = pShooter;
	pShrink->m_flEnd     = gpGlobals->time + SHRINK_TIME * ( 1.0f - flWeaken );
	pShrink->m_flWeaken  = bBomb ? flWeaken : 0;
	if ( bBomb )
	{
		pShrink->m_bBomb      = TRUE;
		pShrink->m_flBorn     = gpGlobals->time;
		pShrink->m_flMaxSpeed = pVictim->pev->maxspeed;
		g_engfuncs.pfnSetClientMaxspeed( pVictim->edict(), 1.0f );
		Trail( pVictim->entindex(), 65, 10, 255, 0, 0 );
	}
}

class CRlEgonShot : public CBaseEntity
{
  public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT ShotTouch( CBaseEntity *pOther );
	void EXPORT ShotThink( void );
	BOOL m_bShrinker;
	float m_flEnd;
	float m_flWeaken;
};
LINK_ENTITY_TO_CLASS( rl_egon_shot, CRlEgonShot );

void CRlEgonShot::ShotThink( void )
{
	if ( !IsInWorld() || m_flEnd <= gpGlobals->time || pev->waterlevel == 3 )
	{
		KillTrail( entindex() );
		UTIL_Remove( this );
		return;
	}
	Light( pev->origin, 120, m_bShrinker ? 80 : 60, m_bShrinker ? 160 : 255, m_bShrinker ? 255 : 40, 2 );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRlEgonShot::ShotTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->euser4 || ( pOther->pev->solid == SOLID_TRIGGER ) )
		return;
	SetTouch( NULL );
	SetThink( NULL );
	KillTrail( entindex() );

	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	CBaseEntity *pShooter  = Shooter( pev );
	entvars_t *pevShooter  = pShooter ? pShooter->pev : NULL;
	entvars_t *pevAttacker = pShooter ? pShooter->pev : pev;
	const Vector vecOrigin = pev->origin;
	CBasePlayer *pVictim   = Victim( pOther, pevShooter );
	pev->solid             = SOLID_NOT;

	if ( m_bShrinker )
	{
		if ( pVictim && pShooter )
			Shrink( pVictim, pShooter->edict(), FALSE, m_flWeaken );
		Light( vecOrigin, 200, 80, 160, 255, 4 );
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/electro6.wav", 0.8, ATTN_NORM );
		UTIL_Remove( this );
		return;
	}

	pev->classname = MAKE_STRING( "egon" );
	CEgonKillName name( pev, "egon_clot" );
	float flTake = DAMAGE_NO;
	if ( pOther->pev->takedamage )
	{
		pOther->TakeDamage( pev, pevAttacker, CLOT_DAMAGE * ( 1.0f - m_flWeaken ), DMG_ENERGYBEAM );
		flTake                  = pOther->pev->takedamage;
		pOther->pev->takedamage = DAMAGE_NO;
	}
	pev->origin = pev->origin - pev->velocity.Normalize() * 4;
	::RadiusDamage( pev->origin, pev, pevAttacker, CLOT_SPLASH * ( 1.0f - m_flWeaken ), CLOT_RADIUS, CLASS_NONE, DMG_ENERGYBEAM );
	if ( pOther->pev->takedamage == DAMAGE_NO && flTake != DAMAGE_NO )
		pOther->pev->takedamage = flTake;
	if ( pVictim && pShooter && pVictim->IsAlive() )
		Irradiate( pVictim, pShooter->edict(), m_flWeaken );

	Explosion( vecOrigin, s_sRing, 4 );
	Light( vecOrigin, 160, 60, 255, 40, 4 );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/electro4.wav", 0.6, ATTN_NORM );
	UTIL_Remove( this );
}

static void FireShot( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, BOOL bShrinker, float flWeaken )
{
	CRlEgonShot *pShot = GetClassPtr( (CRlEgonShot *)NULL );
	pShot->pev->classname = MAKE_STRING( "rl_egon_shot" );
	pShot->pev->movetype  = MOVETYPE_FLYMISSILE;
	pShot->pev->solid     = SOLID_BBOX;
	SET_MODEL( ENT( pShot->pev ), "sprites/xspark4.spr" );
	pShot->pev->rendermode  = kRenderTransAdd;
	pShot->pev->renderamt   = 255;
	pShot->pev->rendercolor = bShrinker ? Vector( 80, 160, 255 ) : Vector( 60, 255, 40 );
	pShot->pev->scale       = bShrinker ? 0.5f : 0.35f;
	pShot->pev->framerate   = 10;
	UTIL_SetSize( pShot->pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pShot->pev, vecSrc );
	pShot->pev->owner    = pShooter->edict();
	pShot->pev->euser4   = pShooter->edict();
	pShot->pev->velocity = vecDir * ( bShrinker ? SHRINK_SPEED : CLOT_SPEED );
	pShot->m_bShrinker   = bShrinker;
	pShot->m_flWeaken    = flWeaken;
	pShot->m_flEnd       = gpGlobals->time + 5.0f;
	pShot->SetTouch( &CRlEgonShot::ShotTouch );
	pShot->SetThink( &CRlEgonShot::ShotThink );
	pShot->pev->nextthink = gpGlobals->time + 0.05f;
	if ( bShrinker )
		Trail( pShot->entindex(), 3, 6, 80, 160, 255 );
	else
		Trail( pShot->entindex(), 3, 8, 60, 255, 40 );
}

class CRlNuke : public CBaseEntity
{
  public:
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT NukeTouch( CBaseEntity *pOther );
	void EXPORT NukeThink( void );
	void GiveViewBack( void );
	void Detonate_Nuke( void );
	float m_flBorn;
	float m_flLast;
	int m_iViewModel;
	float m_flWeaken;
};
LINK_ENTITY_TO_CLASS( rl_nuke, CRlNuke );

void CRlNuke::GiveViewBack( void )
{
	if ( !pev->euser4 || pev->euser4->free )
		return;
	SET_VIEW( pev->euser4, pev->euser4 );
	entvars_t *pevShooter = VARS( pev->euser4 );
	if ( !pevShooter->viewmodel && pevShooter->deadflag == DEAD_NO )
		pevShooter->viewmodel = m_iViewModel;
}

void CRlNuke::NukeThink( void )
{
	CBaseEntity *pEntity = Shooter( pev );
	if ( !pEntity || !pEntity->IsAlive() || !IsInWorld() || gpGlobals->time - m_flBorn > NUKE_LIFE ||
	     ( gpGlobals->time - m_flBorn > NUKE_ARM && ( pEntity->pev->button & IN_ATTACK ) ) )
	{
		Detonate_Nuke();
		return;
	}
	pev->nextthink = gpGlobals->time + 0.05f;

	CBasePlayer *pPilot = (CBasePlayer *)pEntity;
	if ( pPilot->m_flNextAttack < UTIL_WeaponTimeBase() + 0.3f )
		pPilot->m_flNextAttack = UTIL_WeaponTimeBase() + 0.3f;

	float flStep = gpGlobals->time - m_flLast;
	m_flLast     = gpGlobals->time;
	float flBlend = NUKE_TURN * flStep;
	if ( flBlend > 1.0f )
		flBlend = 1.0f;

	UTIL_MakeVectors( pPilot->pev->v_angle );
	Vector vecFlight = pev->velocity.Normalize();
	Vector vecNew    = vecFlight + ( gpGlobals->v_forward - vecFlight ) * flBlend;
	if ( vecNew.Length() < 0.1f )
		vecNew = gpGlobals->v_up;
	float flSpeed = pev->velocity.Length() + NUKE_SPEED * flStep;
	if ( flSpeed > NUKE_SPEED )
		flSpeed = NUKE_SPEED;
	pev->velocity = vecNew.Normalize() * flSpeed;
	pev->angles   = UTIL_VecToAngles( pev->velocity );
	Light( pev->origin, 200, 255, 160, 60, 2 );
}

void CRlNuke::NukeTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner || pOther->pev->solid == SOLID_TRIGGER )
		return;
	Detonate_Nuke();
}

void CRlNuke::Detonate_Nuke( void )
{
	SetTouch( NULL );
	SetThink( NULL );
	GiveViewBack();
	KillTrail( entindex() );
	STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
	pev->solid = SOLID_NOT;

	const Vector vecOrigin = pev->origin - pev->velocity.Normalize() * 16;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}

	Explosion( vecOrigin, s_sBigBoom, 250 );
	for ( int i = 0; i < 4; i++ )
		Explosion( vecOrigin + Vector( RANDOM_FLOAT( -200, 200 ), RANDOM_FLOAT( -200, 200 ), RANDOM_FLOAT( 0, 160 ) ), s_sBoom, 120 );
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z + NUKE_RADIUS );
	WRITE_SHORT( s_sRing );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 6 );
	WRITE_BYTE( 64 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 120 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
	Light( vecOrigin, 2000, 255, 220, 160, 15 );
	UTIL_ScreenShake( vecOrigin, 16.0, 150.0, 2.0, NUKE_RADIUS * 1.5f );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/mortarhit.wav", 1.0, 0.3 );

	CBaseEntity *pShooter  = Shooter( pev );
	entvars_t *pevAttacker = pShooter ? pShooter->pev : pev;
	pev->classname         = MAKE_STRING( "egon" );
	CEgonKillName name( pev, "egon_nuke" );

	CBaseEntity *pTarget = NULL;
	while ( ( pTarget = UTIL_FindEntityInSphere( pTarget, vecOrigin, NUKE_RADIUS ) ) != NULL )
	{
		if ( pTarget == this || pTarget->pev->takedamage == DAMAGE_NO )
			continue;
		const float flDist = ( pTarget->Center() - vecOrigin ).Length();
		if ( flDist >= NUKE_RADIUS )
			continue;
		float flDamage = NUKE_DAMAGE * ( 1.0f - flDist / NUKE_RADIUS ) * ( 1.0f - m_flWeaken );
		TraceResult tr;
		UTIL_TraceLine( vecOrigin, pTarget->Center(), ignore_monsters, edict(), &tr );
		if ( tr.flFraction < 1.0f && tr.pHit != pTarget->edict() )
		{
			if ( flDist > NUKE_WALL_RADIUS )
				continue;
			flDamage *= NUKE_WALL_PART;
		}
		pTarget->TakeDamage( pev, pevAttacker, flDamage, DMG_BLAST | DMG_RADIATION );
	}
	UTIL_Remove( this );
}

void RlEgon_FireNuke( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken )
{
	if ( FindOwn( "rl_nuke", pShooter->edict(), FALSE ) )
		return;
	CRlNuke *pNuke         = GetClassPtr( (CRlNuke *)NULL );
	PowerUp_TrackAttack( pNuke );
	pNuke->pev->classname  = MAKE_STRING( "rl_nuke" );
	pNuke->pev->movetype   = MOVETYPE_FLY;
	pNuke->pev->solid      = SOLID_BBOX;
	SET_MODEL( ENT( pNuke->pev ), "models/rpgrocket.mdl" );
	UTIL_SetSize( pNuke->pev, Vector( -4, -4, -4 ), Vector( 4, 4, 4 ) );
	UTIL_SetOrigin( pNuke->pev, vecSrc );
	pNuke->pev->owner    = pShooter->edict();
	pNuke->pev->euser4   = pShooter->edict();
	pNuke->pev->velocity = vecDir * NUKE_START_SPEED;
	pNuke->pev->angles   = UTIL_VecToAngles( pNuke->pev->velocity );
	pNuke->m_flBorn      = gpGlobals->time;
	pNuke->m_flWeaken    = flWeaken;
	pNuke->m_flLast      = gpGlobals->time;
	pNuke->m_iViewModel  = pShooter->pev->viewmodel;
	pNuke->SetTouch( &CRlNuke::NukeTouch );
	pNuke->SetThink( &CRlNuke::NukeThink );
	pNuke->pev->nextthink = gpGlobals->time + 0.05f;
	Trail( pNuke->entindex(), 20, 8, 255, 160, 60 );
	EMIT_SOUND( ENT( pNuke->pev ), CHAN_VOICE, "weapons/rocket1.wav", 1.0, 0.5 );

	if ( !( pShooter->pev->flags & FL_FAKECLIENT ) )
	{
		SET_VIEW( pShooter->edict(), pNuke->edict() );
		pShooter->pev->viewmodel = 0;
	}
}

void RlEgon_FireClot( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken )
{
	FireShot( pShooter, vecSrc, vecDir, FALSE, flWeaken );
}

void RlEgon_FireShrinker( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken )
{
	FireShot( pShooter, vecSrc, vecDir, TRUE, flWeaken );
}

BOOL RlEgon_Bomb( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken )
{
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecDir * BOMB_RANGE, dont_ignore_monsters, pShooter->edict(), &tr );
	CBasePlayer *pVictim = Victim( CBaseEntity::Instance( tr.pHit ), pShooter->pev );
	if ( !pVictim )
		return FALSE;
	CRlShrink *pShrink = (CRlShrink *)FindOwn( "rl_shrink", pVictim->edict(), TRUE );
	if ( pShrink && pShrink->m_bBomb )
		return FALSE;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMENTPOINT );
	WRITE_SHORT( pShooter->entindex() | 0x1000 );
	WRITE_COORD( pVictim->pev->origin.x );
	WRITE_COORD( pVictim->pev->origin.y );
	WRITE_COORD( pVictim->pev->origin.z );
	WRITE_SHORT( s_sBeam );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 4 );
	WRITE_BYTE( 30 );
	WRITE_BYTE( 20 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 0 );
	MESSAGE_END();

	Shrink( pVictim, pShooter->edict(), TRUE, flWeaken );
	return TRUE;
}

void RlEgon_Precache( void )
{
	PRECACHE_MODEL( "sprites/xspark4.spr" );
	PRECACHE_MODEL( "models/rpgrocket.mdl" );
	s_sSmoke   = PRECACHE_MODEL( "sprites/smoke.spr" );
	s_sRing    = PRECACHE_MODEL( "sprites/shockwave.spr" );
	s_sBeam    = PRECACHE_MODEL( "sprites/lgtning.spr" );
	s_sBoom    = PRECACHE_MODEL( "sprites/zerogxplode.spr" );
	s_sBigBoom = PRECACHE_MODEL( "sprites/fexplo1.spr" );
	PRECACHE_SOUND( "weapons/gauss2.wav" );
	PRECACHE_SOUND( "weapons/rocketfire1.wav" );
	PRECACHE_SOUND( "weapons/rocket1.wav" );
	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "weapons/electro6.wav" );
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
	PRECACHE_SOUND( "debris/beamstart8.wav" );
	PRECACHE_SOUND( "common/bodysplat.wav" );
}

void RlEgon_RemoveAll( edict_t *pPlayer )
{
	CBaseEntity *pEntity;
	while ( ( pEntity = FindOwn( "rl_shrink", pPlayer, TRUE ) ) != NULL )
		( (CRlShrink *)pEntity )->Restore_Victim();
	while ( ( pEntity = FindOwn( "rl_radiation", pPlayer, TRUE ) ) != NULL )
		( (CRlRadiation *)pEntity )->Stop();
	pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, "rl_shrink" ) ) != NULL )
	{
		if ( pEntity->pev->euser4 == pPlayer )
			pEntity->pev->euser4 = NULL;
	}
	while ( ( pEntity = FindOwn( "rl_radiation", pPlayer, FALSE ) ) != NULL )
		( (CRlRadiation *)pEntity )->Stop();
	while ( ( pEntity = FindOwn( "rl_egon_shot", pPlayer, FALSE ) ) != NULL )
		UTIL_Remove( pEntity );
	while ( ( pEntity = FindOwn( "rl_nuke", pPlayer, FALSE ) ) != NULL )
	{
		( (CRlNuke *)pEntity )->GiveViewBack();
		UTIL_Remove( pEntity );
	}
}
