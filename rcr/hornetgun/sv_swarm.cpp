#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "rcr/hornetgun/sv_freeze.h"
#include "rcr/hornetgun/sv_swarm.h"

#define HGUN_BUG_TIME     5.0f
#define HGUN_BUG_SPEED    650.0f
#define HGUN_BUG_TURN     0.3f
#define HGUN_BUG_STEP     0.05f
#define HGUN_BUG_SPREAD   0.18f
#define HGUN_BUG_STRAIGHT 0.15f
#define HGUN_BUG_LIFE     5.0f
#define HGUN_SWARM_NEAR   256.0f
#define HGUN_SWARM_RANGE  2048.0f
#define HGUN_SWARM_CONE   0.866f
#define HGUN_SWARM_MAX    6

static int s_iTrail, s_iPuff;

class CHgunIceBug : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT FlyThink( void );
	void Burst( const Vector &vecAt );

	EHANDLE m_hThrower;
	EHANDLE m_hTarget;
	Vector m_vecLast;
	float m_flHomeAt;
	float m_flDieAt;
	float m_flSteerAt;
};

LINK_ENTITY_TO_CLASS( rcr_ice_bug, CHgunIceBug );

void CHgunIceBug::Precache( void )
{
	PRECACHE_MODEL( "models/hornet.mdl" );
	s_iTrail = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	s_iPuff  = PRECACHE_MODEL( "sprites/freezef.spr" );
	PRECACHE_SOUND( "hornet/ag_buzz1.wav" );
	PRECACHE_SOUND( "hornet/ag_hornethit1.wav" );
}

void CHgunIceBug::Spawn( void )
{
	pev->movetype = MOVETYPE_NOCLIP;
	pev->solid    = SOLID_NOT;
	SET_MODEL( ENT( pev ), "models/hornet.mdl" );
	UTIL_SetOrigin( pev, pev->origin );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );

	pev->framerate   = 1;
	pev->animtime    = gpGlobals->time;
	pev->renderfx    = kRenderFxGlowShell;
	pev->rendercolor = Vector( 150, 200, 255 );
	pev->renderamt   = 8;

	m_vecLast   = pev->origin;
	m_flHomeAt  = gpGlobals->time + HGUN_BUG_STRAIGHT;
	m_flDieAt   = gpGlobals->time + HGUN_BUG_LIFE;
	m_flSteerAt = 0;
	SetThink( &CHgunIceBug::FlyThink );
	pev->nextthink = gpGlobals->time;
}

void CHgunIceBug::Burst( const Vector &vecAt )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_GLOWSPRITE );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	WRITE_SHORT( s_iPuff );
	WRITE_BYTE( 2 );
	WRITE_BYTE( 4 );
	WRITE_BYTE( 200 );
	MESSAGE_END();
	SetThink( NULL );
	UTIL_Remove( this );
}

void CHgunIceBug::FlyThink( void )
{
	CBaseEntity *pThrower = m_hThrower;
	if ( !pThrower || gpGlobals->time >= m_flDieAt )
	{
		Burst( pev->origin );
		return;
	}
	pev->nextthink = gpGlobals->time;

	Vector vecFrom  = m_vecLast;
	edict_t *pSkip  = pThrower->edict();
	for ( int i = 0; i < 3; i++ )
	{
		TraceResult tr;
		UTIL_TraceLine( vecFrom, pev->origin, dont_ignore_monsters, pSkip, &tr );
		if ( tr.flFraction >= 1.0 )
			break;
		CBaseEntity *pHit = FNullEnt( tr.pHit ) ? NULL : CBaseEntity::Instance( tr.pHit );
		if ( pHit && ( pHit->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
		{
			if ( Hgun_CanFreeze( pHit, pThrower->pev ) && pHit != pThrower )
			{
				Hgun_Freeze( pHit, HGUN_BUG_TIME );
				EMIT_SOUND( ENT( pHit->pev ), CHAN_BODY, "hornet/ag_hornethit1.wav", 0.8, ATTN_NORM );
				Burst( tr.vecEndPos );
				return;
			}
			vecFrom = tr.vecEndPos;
			pSkip   = tr.pHit;
			continue;
		}
		Burst( tr.vecEndPos );
		return;
	}
	m_vecLast = pev->origin;

	if ( gpGlobals->time < m_flHomeAt || gpGlobals->time < m_flSteerAt )
		return;
	m_flSteerAt = gpGlobals->time + HGUN_BUG_STEP;

	CBaseEntity *pTarget = m_hTarget;
	if ( !pTarget || !Hgun_CanFreeze( pTarget, pThrower->pev ) )
		return;
	const Vector vecWant = ( pTarget->Center() - pev->origin ).Normalize();
	const Vector vecDir  = ( pev->velocity.Normalize() * ( 1 - HGUN_BUG_TURN ) + vecWant * HGUN_BUG_TURN ).Normalize();
	pev->velocity        = vecDir * HGUN_BUG_SPEED;
	pev->angles          = UTIL_VecToAngles( vecDir );
}

static BOOL SwarmWants( CBaseEntity *pEntity, CBasePlayer *pPlayer, const Vector &vecEye )
{
	if ( pEntity == pPlayer || ( pEntity->pev->effects & EF_NODRAW ) || !Hgun_CanFreeze( pEntity, pPlayer->pev ) )
		return FALSE;
	const int iClass = pEntity->Classify();
	if ( iClass == CLASS_PLAYER_BIOWEAPON || iClass == CLASS_ALIEN_BIOWEAPON )
		return FALSE;
	TraceResult tr;
	UTIL_TraceLine( vecEye, pEntity->Center(), ignore_monsters, pPlayer->edict(), &tr );
	return tr.flFraction >= 1.0 || tr.pHit == pEntity->edict();
}

static CBaseEntity *MainTarget( CBasePlayer *pPlayer, const Vector &vecSrc, const Vector &vecAim )
{
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + vecAim * HGUN_SWARM_RANGE, dont_ignore_monsters, pPlayer->edict(), &tr );
	if ( !FNullEnt( tr.pHit ) )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		if ( pHit && SwarmWants( pHit, pPlayer, vecSrc ) )
			return pHit;
	}

	CBaseEntity *pBest = NULL, *pEntity = NULL;
	float flBest = HGUN_SWARM_CONE;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecSrc, HGUN_SWARM_RANGE ) ) != NULL )
	{
		const float flDot = DotProduct( ( pEntity->Center() - vecSrc ).Normalize(), vecAim );
		if ( flDot > flBest && SwarmWants( pEntity, pPlayer, vecSrc ) )
		{
			flBest = flDot;
			pBest  = pEntity;
		}
	}
	return pBest;
}

void Hgun_ReleaseBug( CBasePlayer *pPlayer, int iBug, int iBugs )
{
	UTIL_MakeVectors( pPlayer->pev->v_angle + pPlayer->pev->punchangle );
	const Vector vecAim = gpGlobals->v_forward, vecRight = gpGlobals->v_right, vecUp = gpGlobals->v_up;
	const Vector vecSrc = pPlayer->GetGunPosition();

	CBaseEntity *apTarget[HGUN_SWARM_MAX];
	float aflDist[HGUN_SWARM_MAX];
	int iTargets = 0;
	CBaseEntity *pMain = MainTarget( pPlayer, vecSrc, vecAim );
	if ( pMain )
	{
		apTarget[0] = pMain;
		aflDist[0]  = -1;
		iTargets    = 1;
		CBaseEntity *pNear = NULL;
		while ( ( pNear = UTIL_FindEntityInSphere( pNear, pMain->Center(), HGUN_SWARM_NEAR ) ) != NULL )
		{
			const float flDist = ( pNear->Center() - pMain->Center() ).Length();
			if ( pNear == pMain || flDist > HGUN_SWARM_NEAR || !SwarmWants( pNear, pPlayer, pMain->Center() ) )
				continue;
			int i = iTargets < HGUN_SWARM_MAX ? iTargets++ : HGUN_SWARM_MAX;
			for ( ; i > 1 && flDist < aflDist[i - 1]; i-- )
			{
				if ( i < HGUN_SWARM_MAX )
				{
					apTarget[i] = apTarget[i - 1];
					aflDist[i]  = aflDist[i - 1];
				}
			}
			if ( i < HGUN_SWARM_MAX )
			{
				apTarget[i] = pNear;
				aflDist[i]  = flDist;
			}
		}
	}

	const Vector vecStart = vecSrc + vecAim * 8;
	CHgunIceBug *pBug = (CHgunIceBug *)CBaseEntity::Create( "rcr_ice_bug", vecStart, g_vecZero, pPlayer->edict() );
	if ( !pBug )
		return;
	pBug->m_vecLast  = vecSrc;
	pBug->m_hThrower = pPlayer;
	if ( iTargets )
		pBug->m_hTarget = apTarget[iBug % iTargets];

	const float flTurn = iBug * 2 * M_PI / iBugs;
	const Vector vecDir = ( vecAim + vecRight * ( cos( flTurn ) * HGUN_BUG_SPREAD ) +
	                        vecUp * ( sin( flTurn ) * HGUN_BUG_SPREAD ) ).Normalize();
	pBug->pev->velocity = vecDir * HGUN_BUG_SPEED;
	pBug->pev->angles   = UTIL_VecToAngles( vecDir );

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( pBug->entindex() );
	WRITE_SHORT( s_iTrail );
	WRITE_BYTE( 4 );
	WRITE_BYTE( 2 );
	WRITE_BYTE( 150 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 150 );
	MESSAGE_END();
	if ( iBug == 0 )
		EMIT_SOUND( ENT( pPlayer->pev ), CHAN_ITEM, "hornet/ag_buzz1.wav", 1.0, ATTN_NORM );
}
