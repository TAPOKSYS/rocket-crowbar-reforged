#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "shake.h"
#include "core/cbase.h"
#include "items/item_evolution.h"
#include "core/player.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "rcr/hornetgun/sv_freeze.h"
#include "rcr/effects/sv_effects.h"

#include <string.h>

#define HGUN_GREN_RADIUS      256.0f
#define HGUN_GREN_FALLOFF     2.5f
#define HGUN_GREN_DAMAGE_EDGE 30.0f
#define HGUN_GREN_DAMAGE_ADD  240.0f
#define HGUN_GREN_THRESH_EDGE 90.0f
#define HGUN_GREN_THRESH_ADD  810.0f
#define HGUN_GREN_TIME_EDGE   3.0f
#define HGUN_GREN_TIME_ADD    27.0f
#define HGUN_GREN_SPEED       500.0f
#define HGUN_GREN_BOOST       100.0f
#define HGUN_GREN_FUSE        5.0f
#define HGUN_GREN_PROXIMITY   64.0f

static int s_iBeam, s_iRing, s_iFlare, s_iBurst, s_iTrail;

void Hgun_PrecacheIce( void )
{
	UTIL_PrecacheOther( "rcr_ice_bug" );
	PRECACHE_MODEL( "models/freezegren.mdl" );
	s_iBeam  = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	s_iRing  = PRECACHE_MODEL( "sprites/shockwave.spr" );
	s_iFlare = PRECACHE_MODEL( "sprites/freezef.spr" );
	s_iBurst = PRECACHE_MODEL( "sprites/freezedet.spr" );
	s_iTrail = PRECACHE_MODEL( "sprites/smoke.spr" );
	PRECACHE_SOUND( "weapons/gauss2.wav" );
	PRECACHE_SOUND( "weapons/grenade_hit1.wav" );
	PRECACHE_SOUND( "debris/glass1.wav" );
	UTIL_PrecacheOther( "rcr_freeze_grenade" );
}

BOOL Hgun_CanFreeze( CBaseEntity *pVictim, entvars_t *pevAttacker )
{
	if ( !pVictim || pVictim->pev->takedamage == DAMAGE_NO || !( pVictim->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
		return FALSE;
	if ( !pVictim->IsAlive() || pVictim->pev->health <= 0 || TestMode_BlocksEffects( pVictim ) )
		return FALSE;
	if ( pVictim->IsPlayer() && pVictim->pev != pevAttacker &&
	     !g_pGameRules->FPlayerCanTakeDamage( (CBasePlayer *)pVictim, CBaseEntity::Instance( pevAttacker ) ) )
		return FALSE;
	return TRUE;
}

class CHgunFreeze : public CBaseEntity
{
  public:
	void Start( CBaseEntity *pVictim );
	void EXPORT HoldThink( void );
	void Thaw( void );

	EHANDLE m_hVictim;
	float m_flEnd;
	int m_iUserId;
	float m_flFrameRate;
	BOOL m_bFaded;
};

LINK_ENTITY_TO_CLASS( rcr_freeze, CHgunFreeze );

void CHgunFreeze::Start( CBaseEntity *pVictim )
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;
	pev->effects  = EF_NODRAW;
	pev->owner    = pVictim->edict();
	m_hVictim     = pVictim;
	m_iUserId     = pVictim->IsPlayer() ? GETPLAYERUSERID( pVictim->edict() ) : 0;
	m_flFrameRate = pVictim->pev->framerate;
	m_bFaded      = FALSE;
	m_flEnd       = gpGlobals->time;

	pVictim->pev->velocity.x = pVictim->pev->velocity.y = 0;
	pVictim->pev->renderfx    = kRenderFxGlowShell;
	pVictim->pev->rendercolor = Vector( 150, 200, 255 );
	pVictim->pev->renderamt   = 28;
	EMIT_SOUND( ENT( pVictim->pev ), CHAN_ITEM, "debris/glass1.wav", 0.8, ATTN_NORM );

	SetThink( &CHgunFreeze::HoldThink );
	pev->nextthink = gpGlobals->time;
}

void CHgunFreeze::HoldThink( void )
{
	CBaseEntity *pVictim = m_hVictim;
	if ( !pVictim || !pVictim->IsAlive() || pVictim->pev->health <= 0 || gpGlobals->time >= m_flEnd || TestMode_BlocksEffects( pVictim ) ||
	     ( m_iUserId && GETPLAYERUSERID( pVictim->edict() ) != m_iUserId ) )
	{
		Thaw();
		return;
	}

	if ( pVictim->IsPlayer() )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)pVictim;
		pPlayer->pev->flags |= FL_FROZEN;
		Fx_Tile( pPlayer, DMG_FREEZE );
		if ( !m_bFaded )
		{
			m_bFaded = TRUE;
			UTIL_ScreenFade( pPlayer, Vector( 90, 150, 255 ), 0.3f, 0, 70, FFADE_OUT | FFADE_STAYOUT );
		}
	}
	else
	{
		pVictim->pev->velocity  = g_vecZero;
		pVictim->pev->framerate = 0;
		pVictim->pev->nextthink = max( (float)pVictim->pev->nextthink, gpGlobals->time + 0.2f );
	}
	pev->nextthink = gpGlobals->time;
}

void CHgunFreeze::Thaw( void )
{
	CBaseEntity *pVictim = m_hVictim;
	if ( pVictim && ( !m_iUserId || GETPLAYERUSERID( pVictim->edict() ) == m_iUserId ) )
	{
		const BOOL bOurGlow = pVictim->pev->renderfx == kRenderFxGlowShell;
		if ( pVictim->IsPlayer() )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)pVictim;
			pPlayer->pev->flags &= ~FL_FROZEN;
			if ( m_bFaded )
				UTIL_ScreenFade( pPlayer, Vector( 90, 150, 255 ), 0.5f, 0, 0, FFADE_IN );
			if ( bOurGlow )
				pPlayer->SetPowerUp( pPlayer->m_bPowerUp );
		}
		else
		{
			pVictim->pev->framerate = m_flFrameRate;
			if ( bOurGlow )
			{
				pVictim->pev->renderfx    = kRenderFxNone;
				pVictim->pev->rendercolor = g_vecZero;
				pVictim->pev->renderamt   = 0;
			}
		}
	}
	SetThink( NULL );
	UTIL_Remove( this );
}

void Hgun_Freeze( CBaseEntity *pVictim, float flTime )
{
	if ( TestMode_BlocksEffects( pVictim ) )
		return;
	CHgunFreeze *pFreeze = NULL;
	CBaseEntity *pOther  = NULL;
	while ( ( pOther = UTIL_FindEntityByClassname( pOther, "rcr_freeze" ) ) != NULL )
	{
		if ( (CBaseEntity *)( (CHgunFreeze *)pOther )->m_hVictim == pVictim && !( pOther->pev->flags & FL_KILLME ) )
		{
			pFreeze = (CHgunFreeze *)pOther;
			break;
		}
	}
	if ( !pFreeze )
	{
		pFreeze = (CHgunFreeze *)CBaseEntity::Create( "rcr_freeze", pVictim->pev->origin, g_vecZero, pVictim->edict() );
		if ( !pFreeze )
			return;
		pFreeze->Start( pVictim );
	}
	pFreeze->m_flEnd += flTime;
}

void Hgun_FreezeDamage( CBaseEntity *pVictim, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage,
                        float flThreshold, float flTime, TraceResult *ptr, const Vector &vecDir )
{
	const BOOL bFreezable = Hgun_CanFreeze( pVictim, pevAttacker );
	if ( !pVictim || pVictim->pev->takedamage == DAMAGE_NO )
		return;

	EHANDLE hVictim;
	hVictim = pVictim;
	if ( ptr )
	{
		ClearMultiDamage();
		pVictim->TraceAttack( pevAttacker, flDamage, vecDir, ptr, DMG_FREEZE | DMG_NEVERGIB );
		ApplyMultiDamage( pevInflictor, pevAttacker );
	}
	else
		pVictim->TakeDamage( pevInflictor, pevAttacker, flDamage, DMG_FREEZE | DMG_NEVERGIB );

	pVictim = hVictim;
	if ( bFreezable && pVictim && pVictim->IsAlive() && pVictim->pev->health > 0 && pVictim->pev->health <= flThreshold )
	{
		Hgun_Freeze( pVictim, flTime );
		PowerUp_AttackHit( pVictim, pevInflictor, pevAttacker );
	}
}

void Hgun_RayEffect( const Vector &vecStart, const Vector &vecEnd, float flStrength )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecStart.x );
	WRITE_COORD( vecStart.y );
	WRITE_COORD( vecStart.z );
	WRITE_COORD( vecEnd.x );
	WRITE_COORD( vecEnd.y );
	WRITE_COORD( vecEnd.z );
	WRITE_SHORT( s_iBeam );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 2 );
	WRITE_BYTE( (int)( 6 + 24 * flStrength ) );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 220 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 220 );
	WRITE_BYTE( 0 );
	MESSAGE_END();

	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecEnd );
	WRITE_BYTE( TE_GLOWSPRITE );
	WRITE_COORD( vecEnd.x );
	WRITE_COORD( vecEnd.y );
	WRITE_COORD( vecEnd.z );
	WRITE_SHORT( s_iFlare );
	WRITE_BYTE( 3 );
	WRITE_BYTE( (int)( 4 + 12 * flStrength ) );
	WRITE_BYTE( 220 );
	MESSAGE_END();
}

const char *Hornetgun_KillName( const char *pszClass )
{
	return !strcmp( pszClass, "rcr_freeze_grenade" ) ? "weapon_hornetgun" : NULL;
}

class CHgunFreezeGrenade : public CBaseEntity
{
  public:
	void Spawn( void );
	void EXPORT StickTouch( CBaseEntity *pOther );
	void EXPORT FuseThink( void );
	void Detonate( void );

	EHANDLE m_hThrower;
	EHANDLE m_hStuckTo;
	Vector m_vecOffset;
	BOOL m_bStuck;
	float m_flFuse;
	float m_flWeaken;
};

LINK_ENTITY_TO_CLASS( rcr_freeze_grenade, CHgunFreezeGrenade );

void CHgunFreezeGrenade::Spawn( void )
{
	pev->movetype = MOVETYPE_BOUNCE;
	pev->solid    = SOLID_BBOX;
	pev->gravity  = 0.5;
	pev->friction = 0.3;
	SET_MODEL( ENT( pev ), "models/freezegren.mdl" );
	pev->skin = 3;
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	pev->renderfx    = kRenderFxGlowShell;
	pev->rendercolor = Vector( 180, 180, 255 );
	pev->renderamt   = 24;

	m_bStuck = FALSE;
	m_flFuse = gpGlobals->time + HGUN_GREN_FUSE;
	SetTouch( &CHgunFreezeGrenade::StickTouch );
	SetThink( &CHgunFreezeGrenade::FuseThink );
	pev->nextthink = gpGlobals->time;
}

void CHgunFreezeGrenade::StickTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	if ( pOther->pev->flags & ( FL_CLIENT | FL_MONSTER ) )
	{
		m_hStuckTo  = pOther;
		m_vecOffset = pev->origin - pOther->pev->origin;
		pev->owner  = pOther->edict();
	}
	m_bStuck      = TRUE;
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;
	pev->velocity = pev->avelocity = g_vecZero;
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "weapons/grenade_hit1.wav", 0.8, ATTN_NORM );
	SetTouch( NULL );
}

void CHgunFreezeGrenade::FuseThink( void )
{
	pev->nextthink  = gpGlobals->time + 0.05;
	CBaseEntity *pThrower = m_hThrower;
	if ( !pThrower )
	{
		UTIL_Remove( this );
		return;
	}
	if ( gpGlobals->time >= m_flFuse )
	{
		Detonate();
		return;
	}
	if ( !m_bStuck )
	{
		if ( pev->velocity.Length() > 1 )
			pev->angles = UTIL_VecToAngles( pev->velocity );
		return;
	}

	CBaseEntity *pCarrier = m_hStuckTo;
	if ( pCarrier && pCarrier->IsAlive() )
		UTIL_SetOrigin( pev, pCarrier->pev->origin + m_vecOffset );

	CBaseEntity *pNear = NULL;
	while ( ( pNear = UTIL_FindEntityInSphere( pNear, pev->origin, HGUN_GREN_PROXIMITY ) ) != NULL )
	{
		if ( pNear == pThrower || pNear == pCarrier || !Hgun_CanFreeze( pNear, pThrower->pev ) )
			continue;
		TraceResult tr;
		UTIL_TraceLine( pev->origin, pNear->Center(), ignore_monsters, ENT( pev ), &tr );
		if ( tr.flFraction >= 1.0 || tr.pHit == pNear->edict() )
		{
			Detonate();
			return;
		}
	}
}

void CHgunFreezeGrenade::Detonate( void )
{
	SetTouch( NULL );
	SetThink( NULL );
	const Vector vecSrc = pev->origin + Vector( 0, 0, 8 );

	for ( int i = 0; i < 2; i++ )
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
		WRITE_BYTE( i ? TE_BEAMDISK : TE_BEAMCYLINDER );
		WRITE_COORD( vecSrc.x );
		WRITE_COORD( vecSrc.y );
		WRITE_COORD( vecSrc.z );
		WRITE_COORD( vecSrc.x );
		WRITE_COORD( vecSrc.y );
		WRITE_COORD( vecSrc.z + HGUN_GREN_RADIUS * 2.5 );
		WRITE_SHORT( s_iRing );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 3 );
		WRITE_BYTE( i ? 1 : 24 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 200 );
		WRITE_BYTE( 200 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( i ? 80 : 230 );
		WRITE_BYTE( 0 );
		MESSAGE_END();
	}
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSrc );
	WRITE_BYTE( TE_SPRITE );
	WRITE_COORD( vecSrc.x );
	WRITE_COORD( vecSrc.y );
	WRITE_COORD( vecSrc.z + 16 );
	WRITE_SHORT( s_iBurst );
	WRITE_BYTE( 8 );
	WRITE_BYTE( 250 );
	MESSAGE_END();
	UTIL_EmitAmbientSound( ENT( 0 ), vecSrc, "weapons/gauss2.wav", 1.0, 0.8, 0, RANDOM_LONG( 110, 120 ) );

	CBaseEntity *pThrower = m_hThrower;
	entvars_t *pevAttacker = pThrower ? pThrower->pev : pev;
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecSrc, HGUN_GREN_RADIUS ) ) != NULL )
	{
		if ( pEntity->pev->takedamage == DAMAGE_NO || ( pEntity->pev->effects & EF_NODRAW ) )
			continue;
		const Vector vecSpot = pEntity->Center();
		const float flDist   = ( vecSpot - vecSrc ).Length();
		if ( flDist > HGUN_GREN_RADIUS )
			continue;
		TraceResult tr;
		UTIL_TraceLine( vecSrc, vecSpot, ignore_monsters, ENT( pev ), &tr );
		if ( tr.flFraction < 1.0 && tr.pHit != pEntity->edict() )
			continue;
		const float flNear = 1.0f - pow( flDist / HGUN_GREN_RADIUS, HGUN_GREN_FALLOFF );
		const float flPart = 1.0f - m_flWeaken;
		Hgun_FreezeDamage( pEntity, pev, pevAttacker, ( HGUN_GREN_DAMAGE_EDGE + HGUN_GREN_DAMAGE_ADD * flNear ) * flPart,
		                   ( HGUN_GREN_THRESH_EDGE + HGUN_GREN_THRESH_ADD * flNear ) * flPart,
		                   ( HGUN_GREN_TIME_EDGE + HGUN_GREN_TIME_ADD * flNear ) * flPart, NULL, g_vecZero );
	}
	UTIL_Remove( this );
}

void Hgun_ThrowGrenade( CBasePlayer *pPlayer, float flWeaken )
{
	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	CHgunFreezeGrenade *pGrenade = (CHgunFreezeGrenade *)CBaseEntity::Create( "rcr_freeze_grenade", pPlayer->GetGunPosition(), g_vecZero, pPlayer->edict() );
	if ( !pGrenade )
		return;
	pGrenade->m_hThrower     = pPlayer;
	pGrenade->m_flWeaken     = flWeaken;
	pGrenade->pev->velocity  = gpGlobals->v_forward * HGUN_GREN_SPEED;
	pGrenade->pev->velocity.z += HGUN_GREN_BOOST;
	pGrenade->pev->angles    = UTIL_VecToAngles( pGrenade->pev->velocity );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( pGrenade->entindex() );
	WRITE_SHORT( s_iTrail );
	WRITE_BYTE( 6 );
	WRITE_BYTE( 6 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 220 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 140 );
	MESSAGE_END();
}
