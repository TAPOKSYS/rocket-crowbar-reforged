#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "rcr/shotgun/numbers.h"
#include "rcr/shotgun/sv_flight.h"

static BOOL SgFlight_IsSmall( entvars_t *pev )
{
	return pev->maxs.x <= SG_SMALL_HALF;
}

static void SgFlight_Grow( entvars_t *pev );

Vector SgFlight_Spot( const Vector &vecAt, edict_t *pShooter )
{
	TraceResult tr;
	UTIL_TraceLine( vecAt, vecAt - Vector( 0, 0, SG_DIVE_BODY ), ignore_monsters, pShooter, &tr );
	return tr.vecEndPos + Vector( 0, 0, 1 );
}

void SgFlight_Aim( entvars_t *pev )
{
	if ( pev->velocity.Length2D() > 1.0f )
		pev->angles = Vector( 0, UTIL_VecToYaw( pev->velocity ) + 180, 0 );
}

void SgFlight_Stand( entvars_t *pev, const char *pszModel )
{
	const Vector vecMins = pev->mins, vecMaxs = pev->maxs;
	SET_MODEL( ENT( pev ), pszModel );
	UTIL_SetSize( pev, vecMins, vecMaxs );
}

void SgFlight_Start( entvars_t *pev )
{
	const BOOL bCentred = FClassnameIs( pev, "shotgun_sci" );
	pev->fuser4 = gpGlobals->time;
	pev->scale  = SG_SMALL_SCALE;
	const float flBottom = bCentred ? -SG_DIVE_BODY - SG_SMALL_HALF : 0;
	UTIL_SetSize( pev, Vector( -SG_SMALL_HALF, -SG_SMALL_HALF, flBottom ),
	              Vector( SG_SMALL_HALF, SG_SMALL_HALF, flBottom + SG_SMALL_HALF * 2 ) );
	UTIL_SetOrigin( pev, pev->origin );
	SgFlight_Grow( pev );
	pev->vuser4   = pev->origin;
	pev->iuser4   = pev->movetype;
	pev->movetype = MOVETYPE_NOCLIP;
}

static void SgFlight_Grow( entvars_t *pev )
{
	const Vector vecSmallMins = pev->mins, vecSmallMaxs = pev->maxs;
	const Vector vecAt = pev->origin;
	if ( FClassnameIs( pev, "shotgun_sci" ) )
		UTIL_SetSize( pev, Vector( -16, -16, -SG_DIVE_BODY - 16 ), Vector( 16, 16, -SG_DIVE_BODY + 16 ) );
	else
		UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) );

	static const Vector s_vecWays[] = {
		Vector( 0, 0, 1 ), Vector( 1, 0, 0 ), Vector( -1, 0, 0 ), Vector( 0, 1, 0 ), Vector( 0, -1, 0 ),
		Vector( 0.7f, 0.7f, 0 ), Vector( -0.7f, 0.7f, 0 ), Vector( 0.7f, -0.7f, 0 ), Vector( -0.7f, -0.7f, 0 ),
		Vector( 0, 0, -1 ) };
	edict_t *pEdict = ENT( pev );
	const Vector vecLift( 0, 0, FClassnameIs( pev, "shotgun_sci" ) ? -SG_DIVE_BODY : 1 );
	for ( int iFar = 0; iFar <= 40; iFar += 4 )
	{
		for ( int i = 0; i < ARRAYSIZE( s_vecWays ); i++ )
		{
			const Vector vecSpot = vecAt + s_vecWays[i] * (float)iFar;
			TraceResult tr;
			if ( iFar )
			{
				UTIL_TraceLine( vecAt + vecLift, vecSpot + vecLift, ignore_monsters, pEdict, &tr );
				if ( tr.flFraction < 1.0f || tr.fStartSolid )
					continue;
			}
			TRACE_MONSTER_HULL( pEdict, vecSpot, vecSpot, dont_ignore_monsters, pEdict, &tr );
			if ( !tr.fStartSolid && !tr.fAllSolid )
			{
				pev->scale = 0;
				UTIL_SetOrigin( pev, vecSpot );
				if ( iFar )
					pev->flags &= ~FL_ONGROUND;
				return;
			}
			if ( !iFar )
				break;
		}
	}
	UTIL_SetSize( pev, vecSmallMins, vecSmallMaxs );
	UTIL_SetOrigin( pev, vecAt );
	pev->scale = 0.5f;
}

BOOL SgFlight_Through( entvars_t *pev, const Vector &vecMove )
{
	const float flAge = gpGlobals->time - pev->fuser4;
	const float flLength = vecMove.Length();
	if ( flAge < 0 || flAge >= SG_PASS_TIME || flLength < 0.1f )
		return FALSE;

	edict_t *pEdict = ENT( pev );
	const Vector vecDir = vecMove * ( 1.0f / flLength );
	TraceResult tr;
	TRACE_MONSTER_HULL( pEdict, pev->origin, pev->origin + vecDir * ( flLength + 4 ), ignore_monsters, pEdict, &tr );
	if ( tr.fStartSolid || tr.fAllSolid || tr.flFraction >= 1.0f )
		return FALSE;

	const Vector vecNormal = tr.vecPlaneNormal;
	Vector vecLevel( vecDir.x, vecDir.y, 0 );
	if ( vecLevel.Length() < 0.3f )
		return FALSE;
	vecLevel = vecLevel.Normalize();
	const float flCos = -DotProduct( vecLevel, vecNormal );
	if ( fabs( vecNormal.z ) > 0.7f || flCos < 0.3f )
		return FALSE;

	const Vector vecSize = pev->maxs - pev->mins;
	const float flMax = ( SG_PASS_THICK + fabs( vecNormal.x ) * vecSize.x + fabs( vecNormal.y ) * vecSize.y ) / flCos + 2;
	const Vector vecContact = tr.vecEndPos;
	const Vector vecMiddle = ( pev->mins + pev->maxs ) * 0.5f;

	for ( float flDist = 4; flDist <= flMax; flDist += 2 )
	{
		const Vector vecSpot = vecContact + vecLevel * flDist;
		TraceResult trSpot;
		TRACE_MONSTER_HULL( pEdict, vecSpot, vecSpot, dont_ignore_monsters, pEdict, &trSpot );
		if ( trSpot.fStartSolid || trSpot.fAllSolid )
			continue;
		const int iContents = UTIL_PointContents( vecSpot + vecMiddle );
		if ( iContents == CONTENTS_SOLID || iContents == CONTENTS_SKY )
			continue;
		TraceResult trWay;
		UTIL_TraceLine( vecContact + vecMiddle, vecSpot + vecMiddle, dont_ignore_monsters, pEdict, &trWay );
		if ( trWay.pHit && ( trWay.pHit->v.flags & ( FL_CLIENT | FL_MONSTER ) ) )
			return FALSE;
		UTIL_SetOrigin( pev, vecSpot );
		pev->flags &= ~FL_ONGROUND;
		return TRUE;
	}
	return FALSE;
}

static BOOL SgFlight_IsFree( entvars_t *pev, const Vector &vecAt )
{
	TraceResult tr;
	TRACE_MONSTER_HULL( ENT( pev ), vecAt, vecAt, dont_ignore_monsters, ENT( pev ), &tr );
	if ( tr.fStartSolid || tr.fAllSolid )
		return FALSE;
	const int iContents = UTIL_PointContents( vecAt + ( pev->mins + pev->maxs ) * 0.5f );
	return iContents != CONTENTS_SOLID && iContents != CONTENTS_SKY;
}

static BOOL SgFlight_Wide( entvars_t *pev, const Vector &vecFloor )
{
	static const Vector s_vecAround[] = { Vector( 10, 0, 0 ), Vector( -10, 0, 0 ), Vector( 0, 10, 0 ), Vector( 0, -10, 0 ) };
	int iHeld = 0;
	for ( int i = 0; i < ARRAYSIZE( s_vecAround ); i++ )
	{
		const Vector vecAt = vecFloor + s_vecAround[i];
		TraceResult tr;
		UTIL_TraceLine( vecAt + Vector( 0, 0, 4 ), vecAt - Vector( 0, 0, 18 ), ignore_monsters, ENT( pev ), &tr );
		if ( tr.fStartSolid || tr.flFraction < 1.0f )
			iHeld++;
	}
	return iHeld >= 3;
}

static void SgFlight_Solid( entvars_t *pev )
{
	pev->movetype = pev->iuser4;
	pev->flags &= ~FL_ONGROUND;
	if ( SgFlight_IsFree( pev, pev->origin ) )
		return;

	Vector vecLevel( pev->velocity.x, pev->velocity.y, 0 );
	vecLevel = vecLevel.Normalize();
	for ( int iFar = 4; iFar <= (int)SG_PASS_THICK + 32; iFar += 4 )
	{
		for ( int iUp = 0; iUp <= 36; iUp += 12 )
		{
			const Vector vecSpot = pev->origin + vecLevel * (float)iFar + Vector( 0, 0, iUp );
			if ( SgFlight_IsFree( pev, vecSpot ) )
			{
				UTIL_SetOrigin( pev, vecSpot );
				return;
			}
		}
	}
	pev->velocity.x = pev->velocity.y = 0;
	UTIL_SetOrigin( pev, pev->vuser4 );
}

static void SgFlight_Ghost( entvars_t *pev )
{
	if ( gpGlobals->time - pev->fuser4 >= SG_PASS_TIME )
	{
		SgFlight_Solid( pev );
		return;
	}

	const float flGravity = CVAR_GET_FLOAT( "sv_gravity" ) * ( pev->gravity ? pev->gravity : 1.0f );
	pev->velocity.z -= flGravity * gpGlobals->frametime;

	const Vector vecMiddle = ( pev->mins + pev->maxs ) * 0.5f;
	Vector vecNext = pev->origin + pev->velocity * gpGlobals->frametime;
	TraceResult tr;

	UTIL_TraceLine( pev->origin + vecMiddle, vecNext + vecMiddle, dont_ignore_monsters, ENT( pev ), &tr );
	if ( tr.pHit && tr.pHit != pev->owner && ( tr.pHit->v.flags & ( FL_CLIENT | FL_MONSTER ) ) )
	{
		SgFlight_Solid( pev );
		return;
	}

	if ( pev->velocity.z < 0 )
	{
		const Vector vecFoot( vecMiddle.x, vecMiddle.y, pev->mins.z );
		UTIL_TraceLine( pev->origin + vecFoot + Vector( 0, 0, 1 ), vecNext + vecFoot, ignore_monsters, ENT( pev ), &tr );
		if ( tr.fStartSolid )
			pev->velocity.z = 0;
		else if ( tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f && SgFlight_Wide( pev, tr.vecEndPos ) )
		{
			UTIL_SetOrigin( pev, tr.vecEndPos - vecFoot + Vector( 0, 0, 1 ) );
			SgFlight_Solid( pev );
			return;
		}
	}
	else
	{
		const Vector vecHead( vecMiddle.x, vecMiddle.y, pev->maxs.z );
		UTIL_TraceLine( pev->origin + vecHead, vecNext + vecHead, ignore_monsters, ENT( pev ), &tr );
		if ( !tr.fStartSolid && tr.flFraction < 1.0f && tr.vecPlaneNormal.z < -0.7f )
			pev->velocity.z = 0;
	}

	vecNext = pev->origin + pev->velocity * gpGlobals->frametime;
	const int iContents = UTIL_PointContents( vecNext + vecMiddle );
	if ( iContents == CONTENTS_SKY || ( iContents == CONTENTS_SOLID && ( vecNext - pev->vuser4 ).Length() > (int)SG_PASS_THICK + 32 ) )
	{
		pev->velocity.x = pev->velocity.y = 0;
		UTIL_SetOrigin( pev, pev->vuser4 );
		SgFlight_Solid( pev );
		return;
	}
	if ( SgFlight_IsFree( pev, pev->origin ) )
		pev->vuser4 = pev->origin;
}

void SgFlight_Frame( void )
{
	static const char *const s_szThrown[] = { "shotgun_sci", "shotgun_runner" };
	for ( int i = 0; i < ARRAYSIZE( s_szThrown ); i++ )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, s_szThrown[i] ) ) != NULL )
		{
			entvars_t *pev = pEntity->pev;
			if ( ( pev->flags & FL_KILLME ) || pev->solid == SOLID_NOT || ( pev->effects & EF_NODRAW ) )
				continue;
			const BOOL bGhost = pev->movetype == MOVETYPE_NOCLIP;
			if ( bGhost )
				SgFlight_Ghost( pev );
			if ( SgFlight_IsSmall( pev ) )
			{
				const float flAge = gpGlobals->time - pev->fuser4;
				if ( flAge >= SG_PASS_TIME )
					SgFlight_Grow( pev );
				else
					pev->scale = SG_SMALL_SCALE + ( 1.0f - SG_SMALL_SCALE ) * flAge / SG_PASS_TIME;
			}
			if ( !bGhost && !( pev->flags & FL_ONGROUND ) )
				SgFlight_Through( pev, pev->velocity * gpGlobals->frametime );
		}
	}
}
