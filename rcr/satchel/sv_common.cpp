#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "rcr/satchel/sv_common.h"
#include "rcr/satchel/sv_cult.h"
#include "rcr/satchel/numbers.h"

#define CRAWL_STEP  20.0f
#define CRAWL_CLIMB 220.0f
#define CRAWL_LIFT  14.0f

CBasePlayer *Satchel_LivingPlayer( edict_t *pEdict )
{
	if ( !pEdict || FNullEnt( pEdict ) )
		return NULL;
	CBaseEntity *pEnt = UTIL_PlayerByIndex( ENTINDEX( pEdict ) );
	if ( !pEnt || FStringNull( pEnt->pev->netname ) || !pEnt->IsAlive() || ( (CBasePlayer *)pEnt )->IsObserver() )
		return NULL;
	return (CBasePlayer *)pEnt;
}

bool Satchel_IsEnemy( CBaseEntity *pOwner, CBaseEntity *pOther )
{
	if ( !pOwner || !pOther || pOwner == pOther || !pOther->IsPlayer() || !pOther->IsAlive() )
		return false;
	if ( pOther->pev->solid == SOLID_NOT || ( pOther->pev->effects & EF_NODRAW ) )
		return false;
	if ( Cult_Allied( pOwner->edict(), pOther->edict() ) )
		return false;
	return g_pGameRules->PlayerRelationship( pOwner, pOther ) != GR_TEAMMATE;
}

static bool HullClear( CBaseEntity *pSelf, const Vector &from, const Vector &to, TraceResult &tr )
{
	UTIL_TraceHull( from, to, ignore_monsters, head_hull, pSelf->edict(), &tr );
	return !tr.fStartSolid && !tr.fAllSolid && tr.flFraction >= 1.0f;
}

static bool WayOpen( CBaseEntity *pSelf, const Vector &dir, float flFar )
{
	TraceResult tr;
	const Vector from = pSelf->pev->origin + Vector( 0, 0, CRAWL_LIFT + 4 );
	if ( HullClear( pSelf, from, from + dir * flFar, tr ) )
		return true;
	const Vector up = from + Vector( 0, 0, CRAWL_STEP );
	return HullClear( pSelf, up, up + dir * flFar, tr );
}

Vector Satchel_Round( CBaseEntity *pSelf, const Vector &vecGoal, SatchelSteer *pSteer )
{
	const Vector pos = pSelf->pev->origin;
	Vector dir( vecGoal.x - pos.x, vecGoal.y - pos.y, 0 );
	const float flFar = dir.Length();
	if ( flFar < 1.0f )
		return vecGoal;
	dir = dir * ( 1.0f / flFar );

	const float flLook = min< float >( pSteer->iSide ? 140.0f : 64.0f, flFar );
	if ( ( !pSteer->iSide || gpGlobals->time >= pSteer->flUntil ) && WayOpen( pSelf, dir, flLook ) )
	{
		pSteer->iSide = 0;
		return vecGoal;
	}

	const float flBase = atan2( dir.y, dir.x );
	if ( !pSteer->iSide )
	{
		pSteer->iSide = RANDOM_LONG( 0, 1 ) ? 1 : -1;
		for ( int k = 1; k <= 5; k++ )
		{
			const float a = flBase + k * pSteer->iSide * M_PI / 6;
			const float b = flBase - k * pSteer->iSide * M_PI / 6;
			if ( WayOpen( pSelf, Vector( cos( a ), sin( a ), 0 ), 72 ) )
				break;
			if ( WayOpen( pSelf, Vector( cos( b ), sin( b ), 0 ), 72 ) )
			{
				pSteer->iSide = -pSteer->iSide;
				break;
			}
		}
		pSteer->flUntil = gpGlobals->time + 0.5f;
	}

	for ( int k = 1; k <= 11; k++ )
	{
		const float a = flBase + k * pSteer->iSide * M_PI / 6;
		const Vector side( cos( a ), sin( a ), 0 );
		if ( WayOpen( pSelf, side, 48 ) )
		{
			Vector vecAt = pos + side * 100;
			vecAt.z      = vecGoal.z;
			return vecAt;
		}
	}
	return vecGoal;
}

bool Satchel_Fly( CBaseEntity *pSelf, Vector &vecVelocity, float flTime )
{
	entvars_t *pev = pSelf->pev;
	vecVelocity.z -= 800 * flTime;
	const Vector lift( 0, 0, CRAWL_LIFT + 4 );
	TraceResult tr;
	UTIL_TraceHull( pev->origin + lift, pev->origin + lift + vecVelocity * flTime, ignore_monsters, head_hull,
	                pSelf->edict(), &tr );
	if ( !tr.fStartSolid && !tr.fAllSolid )
		UTIL_SetOrigin( pev, tr.vecEndPos - lift );
	return !tr.fStartSolid && !tr.fAllSolid && tr.flFraction >= 1.0f;
}

Vector Satchel_CrabThrow( CBaseEntity *pOwner )
{
	return gpGlobals->v_forward * CRAB_THROW_SPEED + Vector( 0, 0, CRAB_THROW_UP ) + pOwner->pev->velocity;
}

bool Satchel_Crawl( CBaseEntity *pSelf, const Vector &vecGoal, float flSpeed, float flTime, float *pflFall, float flLedge )
{
	entvars_t *pev    = pSelf->pev;
	const Vector lift = Vector( 0, 0, CRAWL_LIFT + 4 );
	Vector pos        = pev->origin;
	Vector dir( vecGoal.x - pos.x, vecGoal.y - pos.y, 0 );
	const float flFar = dir.Length();
	bool bFree        = true;
	TraceResult tr;

	if ( flFar > 1.0f )
	{
		dir            = dir * ( 1.0f / flFar );
		const float fl = min< float >( flSpeed * flTime, flFar );
		const Vector step = dir * fl;
		if ( HullClear( pSelf, pos + lift, pos + lift + step, tr ) )
			pos = pos + step;
		else if ( HullClear( pSelf, pos + lift, pos + lift + Vector( 0, 0, CRAWL_STEP ), tr ) &&
		          HullClear( pSelf, pos + lift + Vector( 0, 0, CRAWL_STEP ), pos + lift + Vector( 0, 0, CRAWL_STEP ) + step, tr ) )
			pos = pos + step + Vector( 0, 0, CRAWL_STEP );
		else if ( vecGoal.z > pos.z + 24 &&
		          ( flLedge == 0 || HullClear( pSelf, pos + lift + Vector( 0, 0, flLedge ),
		                                       pos + lift + Vector( 0, 0, flLedge ) + dir * 24, tr ) ) &&
		          HullClear( pSelf, pos + lift, pos + lift + Vector( 0, 0, CRAWL_CLIMB * flTime ), tr ) )
		{
			pos.z += CRAWL_CLIMB * flTime;
			*pflFall = 0;
			UTIL_SetOrigin( pev, pos );
			pev->angles.y = UTIL_VecToYaw( dir );
			return true;
		}
		else
			bFree = false;
		pev->angles.y = UTIL_VecToYaw( dir );
	}

	*pflFall += 800 * flTime;
	const float flDown = *pflFall * flTime + CRAWL_STEP;
	UTIL_TraceHull( pos + lift, pos + lift - Vector( 0, 0, flDown ), ignore_monsters, head_hull, pSelf->edict(), &tr );
	if ( !tr.fStartSolid && !tr.fAllSolid )
	{
		if ( tr.flFraction < 1.0f )
		{
			pos      = tr.vecEndPos - lift;
			*pflFall = 0;
		}
		else
			pos.z -= flDown - CRAWL_STEP;
	}
	else
		*pflFall = 0;

	UTIL_SetOrigin( pev, pos );
	return bFree;
}
