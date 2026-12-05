/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   This source code contains proprietary and confidential information of
 *   Valve LLC and its suppliers.  Access to this code is restricted to
 *   persons who have executed a written SDK license with Valve.  Any access,
 *   use or distribution of this code by or to any unlicensed person is illegal.
 *
 ****/

#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/nodes.h"
#include "ai/monsters.h"
#include "ai/monster_scheduler.h"
#include "core/animation.h"
#include "core/saverestore.h"
#include "weapons/weapon_base.h"
#include "gameplay/scripted.h"
#include "ai/squadmonster.h"
#include "core/decals.h"
#include "ai/soundent.h"
#include "gameplay/gamerules.h"
#include "ai/defaultai.h"
#include "ai/schedule.h"
#include "systems/crash_handler.h"

void CBaseMonster ::RouteClear( void )
{
	RouteNew();
	m_movementGoal     = MOVEGOAL_NONE;
	m_movementActivity = ACT_IDLE;
	Forget( bits_MEMORY_MOVE_FAILED );
}

void CBaseMonster ::RouteNew( void )
{
	memset( m_Route, 0, sizeof( m_Route ) );
	m_iRouteIndex = 0;
}

BOOL CBaseMonster ::FRouteClear( void )
{
	if ( m_Route[m_iRouteIndex].iType == 0 || m_movementGoal == MOVEGOAL_NONE )
		return TRUE;

	return FALSE;
}

BOOL CBaseMonster ::FRefreshRoute( void )
{
	CBaseEntity *pPathCorner;
	int i;
	BOOL returnCode;

	RouteNew();

	returnCode = FALSE;

	switch ( m_movementGoal )
	{
	case MOVEGOAL_PATHCORNER:
	{
		pPathCorner = m_pGoalEnt;
		i           = 0;

		while ( pPathCorner && i < ROUTE_SIZE )
		{
			m_Route[i].iType       = bits_MF_TO_PATHCORNER;
			m_Route[i].vecLocation = pPathCorner->pev->origin;

			pPathCorner = pPathCorner->GetNextTarget();

			if ( !pPathCorner )
				m_Route[i].iType |= bits_MF_IS_GOAL;

			i++;
		}
	}
		returnCode = TRUE;
		break;

	case MOVEGOAL_ENEMY:
		returnCode = BuildRoute( m_vecEnemyLKP, bits_MF_TO_ENEMY, m_hEnemy );
		break;

	case MOVEGOAL_LOCATION:
		returnCode = BuildRoute( m_vecMoveGoal, bits_MF_TO_LOCATION, NULL );
		break;

	case MOVEGOAL_TARGETENT:
		if ( m_hTargetEnt != NULL )
		{
			returnCode = BuildRoute( m_hTargetEnt->pev->origin, bits_MF_TO_TARGETENT, m_hTargetEnt );
		}
		break;

	case MOVEGOAL_NODE:
		returnCode = FGetNodeRoute( m_vecMoveGoal );
		break;
	}

	return returnCode;
}

BOOL CBaseMonster::MoveToEnemy( Activity movementAct, float waitTime )
{
	m_movementActivity = movementAct;
	m_moveWaitTime     = waitTime;

	m_movementGoal = MOVEGOAL_ENEMY;
	return FRefreshRoute();
}

BOOL CBaseMonster::MoveToLocation( Activity movementAct, float waitTime, const Vector &goal )
{
	m_movementActivity = movementAct;
	m_moveWaitTime     = waitTime;

	m_movementGoal = MOVEGOAL_LOCATION;
	m_vecMoveGoal  = goal;
	return FRefreshRoute();
}

BOOL CBaseMonster::MoveToTarget( Activity movementAct, float waitTime )
{
	m_movementActivity = movementAct;
	m_moveWaitTime     = waitTime;

	m_movementGoal = MOVEGOAL_TARGETENT;
	return FRefreshRoute();
}

BOOL CBaseMonster::MoveToNode( Activity movementAct, float waitTime, const Vector &goal )
{
	m_movementActivity = movementAct;
	m_moveWaitTime     = waitTime;

	m_movementGoal = MOVEGOAL_NODE;
	m_vecMoveGoal  = goal;
	return FRefreshRoute();
}

#ifdef _DEBUG
void DrawRoute( entvars_t *pev, WayPoint_t *m_Route, int m_iRouteIndex, int r, int g, int b )
{
	int i;

	if ( m_Route[m_iRouteIndex].iType == 0 )
	{
		ALERT( at_aiconsole, "Can't draw route!\n" );
		return;
	}


	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( pev->origin.x );
	WRITE_COORD( pev->origin.y );
	WRITE_COORD( pev->origin.z );
	WRITE_COORD( m_Route[m_iRouteIndex].vecLocation.x );
	WRITE_COORD( m_Route[m_iRouteIndex].vecLocation.y );
	WRITE_COORD( m_Route[m_iRouteIndex].vecLocation.z );

	WRITE_SHORT( g_sModelIndexLaser );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 10 );
	WRITE_BYTE( 1 );
	WRITE_BYTE( 16 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 10 );
	MESSAGE_END();

	for ( i = m_iRouteIndex; i < ROUTE_SIZE - 1; i++ )
	{
		if ( ( m_Route[i].iType & bits_MF_IS_GOAL ) || ( m_Route[i + 1].iType == 0 ) )
			break;

		MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
		WRITE_BYTE( TE_BEAMPOINTS );
		WRITE_COORD( m_Route[i].vecLocation.x );
		WRITE_COORD( m_Route[i].vecLocation.y );
		WRITE_COORD( m_Route[i].vecLocation.z );
		WRITE_COORD( m_Route[i + 1].vecLocation.x );
		WRITE_COORD( m_Route[i + 1].vecLocation.y );
		WRITE_COORD( m_Route[i + 1].vecLocation.z );
		WRITE_SHORT( g_sModelIndexLaser );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 10 );
		WRITE_BYTE( 1 );
		WRITE_BYTE( 8 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( r );
		WRITE_BYTE( g );
		WRITE_BYTE( b );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 10 );
		MESSAGE_END();

	}
}
#endif

int ShouldSimplify( int routeType )
{
	routeType &= ~bits_MF_IS_GOAL;

	if ( ( routeType == bits_MF_TO_PATHCORNER ) || ( routeType & bits_MF_DONT_SIMPLIFY ) )
		return FALSE;
	return TRUE;
}

void CBaseMonster ::RouteSimplify( CBaseEntity *pTargetEnt )
{
	int i, count, outCount;
	Vector vecStart;
	WayPoint_t outRoute[ROUTE_SIZE * 4];

	count = 0;

	for ( i = m_iRouteIndex; i < ROUTE_SIZE; i++ )
	{
		if ( !m_Route[i].iType )
			break;
		else
			count++;
		if ( m_Route[i].iType & bits_MF_IS_GOAL )
			break;
	}
	if ( count < 2 )
	{
		return;
	}

	g_CrashHandler.LogCustom( "ROUTE_SIMP: [%3d] %-20s -> RouteSimplify count=%d target=%s",
	                          entindex(), STRING( pev->classname ), count,
	                          pTargetEnt ? STRING( pTargetEnt->pev->classname ) : "null" );

	outCount = 0;
	vecStart = pev->origin;
	for ( i = 0; i < count - 1; i++ )
	{
		if ( outCount >= (int)( ARRAYSIZE( outRoute ) - 4 ) )
			break;

		if ( m_iRouteIndex + i >= ROUTE_SIZE || m_iRouteIndex + i + 1 >= ROUTE_SIZE )
			break;

		if ( !ShouldSimplify( m_Route[m_iRouteIndex + i].iType ) )
		{
			outRoute[outCount] = m_Route[m_iRouteIndex + i];
		}
		else if ( CheckLocalMove( vecStart, m_Route[m_iRouteIndex + i + 1].vecLocation, pTargetEnt, NULL ) == LOCALMOVE_VALID )
		{
			continue;
		}
		else
		{
			Vector vecTest, vecSplit;

			vecTest = ( m_Route[m_iRouteIndex + i + 1].vecLocation + m_Route[m_iRouteIndex + i].vecLocation ) * 0.5;

			vecSplit = ( m_Route[m_iRouteIndex + i].vecLocation + vecStart ) * 0.5;

			int iType = ( m_Route[m_iRouteIndex + i].iType | bits_MF_TO_DETOUR ) & ~bits_MF_NOT_TO_MASK;
			if ( CheckLocalMove( vecStart, vecTest, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				outRoute[outCount].iType       = iType;
				outRoute[outCount].vecLocation = vecTest;
			}
			else if ( CheckLocalMove( vecSplit, vecTest, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				outRoute[outCount].iType           = iType;
				outRoute[outCount].vecLocation     = vecSplit;
				outCount++;
				outRoute[outCount].iType           = iType;
				outRoute[outCount].vecLocation     = vecTest;
			}
			else
			{
				outRoute[outCount] = m_Route[m_iRouteIndex + i];
			}
		}
		vecStart = outRoute[outCount].vecLocation;
		outCount++;
	}

	if ( outCount < (int)( ARRAYSIZE( outRoute ) - 2 ) && ( m_iRouteIndex + i ) < ROUTE_SIZE )
	{
		outRoute[outCount] = m_Route[m_iRouteIndex + i];
		outCount++;
	}

	if ( outCount < (int)ARRAYSIZE( outRoute ) )
	{
		outRoute[outCount].iType = 0;
	}

	m_iRouteIndex = 0;
	for ( i = 0; i < ROUTE_SIZE && i < outCount; i++ )
	{
		m_Route[i] = outRoute[i];
	}

	if ( i < ROUTE_SIZE )
		m_Route[i].iType = 0;
}

void CBaseMonster ::AdvanceRoute( float distance )
{

	if ( m_iRouteIndex == ROUTE_SIZE - 1 )
	{
		if ( !FRefreshRoute() )
		{
			ALERT( at_aiconsole, "Can't Refresh Route!!\n" );
		}
	}
	else
	{
		if ( !( m_Route[m_iRouteIndex].iType & bits_MF_IS_GOAL ) )
		{
			if ( ( m_Route[m_iRouteIndex].iType & ~bits_MF_NOT_TO_MASK ) == bits_MF_TO_PATHCORNER )
				m_pGoalEnt = m_pGoalEnt->GetNextTarget();

			if ( ( m_Route[m_iRouteIndex].iType & bits_MF_TO_NODE ) == bits_MF_TO_NODE && ( m_Route[m_iRouteIndex + 1].iType & bits_MF_TO_NODE ) == bits_MF_TO_NODE )
			{

				int iSrcNode  = WorldGraph.FindNearestNode( m_Route[m_iRouteIndex].vecLocation, this );
				int iDestNode = WorldGraph.FindNearestNode( m_Route[m_iRouteIndex + 1].vecLocation, this );

				int iLink;
				WorldGraph.HashSearch( iSrcNode, iDestNode, iLink );

				if ( iLink >= 0 && iLink < WorldGraph.m_cLinks && WorldGraph.m_pLinkPool && WorldGraph.m_pLinkPool[iLink].m_pLinkEnt != NULL )
				{
					if ( WorldGraph.HandleLinkEnt( iSrcNode, WorldGraph.m_pLinkPool[iLink].m_pLinkEnt, m_afCapability, CGraph::NODEGRAPH_DYNAMIC ) )
					{
						entvars_t *pevDoor = WorldGraph.m_pLinkPool[iLink].m_pLinkEnt;
						if ( pevDoor )
						{
							m_flMoveWaitFinished = OpenDoorAndWait( pevDoor );
						}
					}
				}
			}
			m_iRouteIndex++;
		}
		else
		{
			if ( distance < m_flGroundSpeed * 0.2  )
			{
				MovementComplete();
			}
		}
	}
}

int CBaseMonster ::RouteClassify( int iMoveFlag )
{
	int movementGoal;

	movementGoal = MOVEGOAL_NONE;

	if ( iMoveFlag & bits_MF_TO_TARGETENT )
		movementGoal = MOVEGOAL_TARGETENT;
	else if ( iMoveFlag & bits_MF_TO_ENEMY )
		movementGoal = MOVEGOAL_ENEMY;
	else if ( iMoveFlag & bits_MF_TO_PATHCORNER )
		movementGoal = MOVEGOAL_PATHCORNER;
	else if ( iMoveFlag & bits_MF_TO_NODE )
		movementGoal = MOVEGOAL_NODE;
	else if ( iMoveFlag & bits_MF_TO_LOCATION )
		movementGoal = MOVEGOAL_LOCATION;

	return movementGoal;
}

BOOL CBaseMonster ::BuildRoute( const Vector &vecGoal, int iMoveFlag, CBaseEntity *pTarget )
{
	float flDist;
	Vector vecApex;
	int iLocalMove;

	g_CrashHandler.LogCustom( "BUILD_ROUTE: [%3d] %-20s -> BuildRoute goal=(%.1f, %.1f, %.1f), flag=%d, target=%s",
	                          entindex(), STRING( pev->classname ), vecGoal.x, vecGoal.y, vecGoal.z, iMoveFlag,
	                          pTarget ? STRING( pTarget->pev->classname ) : "null" );

	RouteNew();
	m_movementGoal = RouteClassify( iMoveFlag );

	m_Route[0].vecLocation = vecGoal;
	m_Route[0].iType       = iMoveFlag | bits_MF_IS_GOAL;

	iLocalMove = CheckLocalMove( pev->origin, vecGoal, pTarget, &flDist );

	if ( iLocalMove == LOCALMOVE_VALID )
	{
		return TRUE;
	}
	else if ( iLocalMove != LOCALMOVE_INVALID_DONT_TRIANGULATE && FTriangulate( pev->origin, vecGoal, flDist, pTarget, &vecApex ) )
	{
		m_Route[0].vecLocation = vecApex;
		m_Route[0].iType       = ( iMoveFlag | bits_MF_TO_DETOUR );

		m_Route[1].vecLocation = vecGoal;
		m_Route[1].iType       = iMoveFlag | bits_MF_IS_GOAL;











		RouteSimplify( pTarget );
		return TRUE;
	}

	if ( FGetNodeRoute( vecGoal ) )
	{
		m_vecMoveGoal = vecGoal;
		RouteSimplify( pTarget );
		return TRUE;
	}

	return FALSE;
}

void CBaseMonster ::InsertWaypoint( Vector vecLocation, int afMoveFlags )
{
	int i, type;

	type = afMoveFlags | ( m_Route[m_iRouteIndex].iType & ~bits_MF_NOT_TO_MASK );

	for ( i = ROUTE_SIZE - 1; i > 0; i-- )
		m_Route[i] = m_Route[i - 1];

	m_Route[m_iRouteIndex].vecLocation = vecLocation;
	m_Route[m_iRouteIndex].iType       = type;
}

BOOL CBaseMonster ::FTriangulate( const Vector &vecStart, const Vector &vecEnd, float flDist, CBaseEntity *pTargetEnt, Vector *pApex )
{
	Vector vecDir;
	Vector vecForward;
	Vector vecLeft;
	Vector vecRight;
	Vector vecTop;
	Vector vecBottom;
	Vector vecFarSide;
	int i;
	float sizeX, sizeZ;

	sizeX = pev->size.x;
	if ( sizeX < 24.0 )
		sizeX = 24.0;
	else if ( sizeX > 48.0 )
		sizeX = 48.0;
	sizeZ = pev->size.z;

	vecForward = ( vecEnd - vecStart ).Normalize();

	Vector vecDirUp( 0, 0, 1 );
	vecDir = CrossProduct( vecForward, vecDirUp );


	vecLeft  = pev->origin + ( vecForward * ( flDist + sizeX ) ) - vecDir * ( sizeX * 3 );
	vecRight = pev->origin + ( vecForward * ( flDist + sizeX ) ) + vecDir * ( sizeX * 3 );
	if ( pev->movetype == MOVETYPE_FLY )
	{
		vecTop    = pev->origin + ( vecForward * flDist ) + ( vecDirUp * sizeZ * 3 );
		vecBottom = pev->origin + ( vecForward * flDist ) - ( vecDirUp * sizeZ * 3 );
	}

	vecFarSide = m_Route[m_iRouteIndex].vecLocation;

	vecDir = vecDir * sizeX * 2;
	if ( pev->movetype == MOVETYPE_FLY )
		vecDirUp = vecDirUp * sizeZ * 2;

	for ( i = 0; i < 8; i++ )
	{
		if ( CheckLocalMove( pev->origin, vecRight, pTargetEnt, NULL ) == LOCALMOVE_VALID )
		{
			if ( CheckLocalMove( vecRight, vecFarSide, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				if ( pApex )
				{
					*pApex = vecRight;
				}

				return TRUE;
			}
		}
		if ( CheckLocalMove( pev->origin, vecLeft, pTargetEnt, NULL ) == LOCALMOVE_VALID )
		{
			if ( CheckLocalMove( vecLeft, vecFarSide, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				if ( pApex )
				{
					*pApex = vecLeft;
				}

				return TRUE;
			}
		}

		if ( pev->movetype == MOVETYPE_FLY )
		{
			if ( CheckLocalMove( pev->origin, vecTop, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				if ( CheckLocalMove( vecTop, vecFarSide, pTargetEnt, NULL ) == LOCALMOVE_VALID )
				{
					if ( pApex )
					{
						*pApex = vecTop;
					}

					return TRUE;
				}
			}
#if 1
			if ( CheckLocalMove( pev->origin, vecBottom, pTargetEnt, NULL ) == LOCALMOVE_VALID )
			{
				if ( CheckLocalMove( vecBottom, vecFarSide, pTargetEnt, NULL ) == LOCALMOVE_VALID )
				{
					if ( pApex )
					{
						*pApex = vecBottom;
					}

					return TRUE;
				}
			}
#endif
		}

		vecRight = vecRight + vecDir;
		vecLeft  = vecLeft - vecDir;
		if ( pev->movetype == MOVETYPE_FLY )
		{
			vecTop    = vecTop + vecDirUp;
			vecBottom = vecBottom - vecDirUp;
		}
	}

	return FALSE;
}

#define DIST_TO_CHECK 200

void CBaseMonster ::Move( float flInterval )
{
	float flWaypointDist;
	float flCheckDist;
	float flDist;
	Vector vecDir;
	Vector vecApex;
	CBaseEntity *pTargetEnt;

	if ( FRouteClear() )
	{
		if ( m_movementGoal == MOVEGOAL_NONE || !FRefreshRoute() )
		{
			ALERT( at_aiconsole, "Tried to move with no route!\n" );
			TaskFail();
			return;
		}
	}

	if ( m_iRouteIndex < 0 || m_iRouteIndex >= ROUTE_SIZE )
	{
		TaskFail();
		return;
	}

	if ( m_flMoveWaitFinished > gpGlobals->time )
		return;

	pTargetEnt = NULL;

	vecDir         = ( m_Route[m_iRouteIndex].vecLocation - pev->origin ).Normalize();
	flWaypointDist = ( m_Route[m_iRouteIndex].vecLocation - pev->origin ).Length2D();

	MakeIdealYaw( m_Route[m_iRouteIndex].vecLocation );
	ChangeYaw( pev->yaw_speed );

	if ( flWaypointDist < DIST_TO_CHECK )
	{
		flCheckDist = flWaypointDist;
	}
	else
	{
		flCheckDist = DIST_TO_CHECK;
	}

	if ( ( m_Route[m_iRouteIndex].iType & ( ~bits_MF_NOT_TO_MASK ) ) == bits_MF_TO_ENEMY )
	{
		pTargetEnt = m_hEnemy;
	}
	else if ( ( m_Route[m_iRouteIndex].iType & ~bits_MF_NOT_TO_MASK ) == bits_MF_TO_TARGETENT )
	{
		pTargetEnt = m_hTargetEnt;
	}

	flDist = 0;
	if ( CheckLocalMove( pev->origin, pev->origin + vecDir * flCheckDist, pTargetEnt, &flDist ) != LOCALMOVE_VALID )
	{
		CBaseEntity *pBlocker;

		Stop();
		pBlocker = CBaseEntity::Instance( gpGlobals->trace_ent );
		if ( pBlocker )
		{
			DispatchBlocked( edict(), pBlocker->edict() );
		}

		if ( pBlocker && m_moveWaitTime > 0 && pBlocker->IsMoving() && !pBlocker->IsPlayer() && ( gpGlobals->time - m_flMoveWaitFinished ) > 3.0 )
		{
			if ( flDist < m_flGroundSpeed )
			{
				m_flMoveWaitFinished = gpGlobals->time + m_moveWaitTime;
				return;
			}
		}
		else
		{
			if ( FTriangulate( pev->origin, m_Route[m_iRouteIndex].vecLocation, flDist, pTargetEnt, &vecApex ) )
			{
				InsertWaypoint( vecApex, bits_MF_TO_DETOUR );
				RouteSimplify( pTargetEnt );
			}
			else
			{
				Stop();
				if ( m_moveWaitTime > 0 && !( m_afMemory & bits_MEMORY_MOVE_FAILED ) )
				{
					FRefreshRoute();
					if ( FRouteClear() )
					{
						TaskFail();
					}
					else
					{
						if ( ( gpGlobals->time - m_flMoveWaitFinished ) < 0.2 )
							Remember( bits_MEMORY_MOVE_FAILED );

						m_flMoveWaitFinished = gpGlobals->time + 0.1;
					}
				}
				else
				{
					TaskFail();
					ALERT( at_aiconsole, "%s Failed to move (%d)!\n", STRING( pev->classname ), HasMemory( bits_MEMORY_MOVE_FAILED ) );
				}
				return;
			}
		}
	}

	if ( ShouldAdvanceRoute( flWaypointDist ) )
	{
		AdvanceRoute( flWaypointDist );
	}

	if ( m_flMoveWaitFinished > gpGlobals->time )
	{
		Stop();
		return;
	}

	if ( flCheckDist < m_flGroundSpeed * flInterval )
	{
		flInterval = flCheckDist / m_flGroundSpeed;
	}
	MoveExecute( pTargetEnt, vecDir, flInterval );

	if ( MovementIsComplete() )
	{
		Stop();
		RouteClear();
	}
}

BOOL CBaseMonster::ShouldAdvanceRoute( float flWaypointDist )
{
	if ( flWaypointDist <= MONSTER_CUT_CORNER_DIST )
	{
		return TRUE;
	}

	return FALSE;
}

void CBaseMonster::MoveExecute( CBaseEntity *pTargetEnt, const Vector &vecDir, float flInterval )
{
	if ( m_IdealActivity != m_movementActivity )
		m_IdealActivity = m_movementActivity;

	float flTotal = m_flGroundSpeed * pev->framerate * flInterval;
	float flStep;
	while ( flTotal > 0.001 )
	{
		flStep = min( 16.0f, flTotal );
		UTIL_MoveToOrigin( ENT( pev ), m_Route[m_iRouteIndex].vecLocation, flStep, MOVE_NORMAL );
		flTotal -= flStep;
	}
}

void CBaseMonster ::MovementComplete( void )
{
	switch ( m_iTaskStatus )
	{
	case TASKSTATUS_NEW:
	case TASKSTATUS_RUNNING:
		m_iTaskStatus = TASKSTATUS_RUNNING_TASK;
		break;

	case TASKSTATUS_RUNNING_MOVEMENT:
		TaskComplete();
		break;

	case TASKSTATUS_RUNNING_TASK:
		ALERT( at_error, "Movement completed twice!\n" );
		break;

	case TASKSTATUS_COMPLETE:
		break;
	}
	m_movementGoal = MOVEGOAL_NONE;
}

int CBaseMonster::TaskIsRunning( void )
{
	if ( m_iTaskStatus != TASKSTATUS_COMPLETE &&
	     m_iTaskStatus != TASKSTATUS_RUNNING_MOVEMENT )
		return 1;

	return 0;
}



BOOL CBaseMonster ::FindCover( Vector vecThreat, Vector vecViewOffset, float flMinDist, float flMaxDist )
{
	int i;
	int iMyHullIndex;
	int iMyNode;
	int iThreatNode;
	float flDist;
	Vector vecLookersOffset;
	TraceResult tr;

	if ( !flMaxDist )
	{
		flMaxDist = 784;
	}

	if ( flMinDist > 0.5 * flMaxDist )
	{
#if _DEBUG
		ALERT( at_console, "FindCover MinDist (%.0f) too close to MaxDist (%.0f)\n", flMinDist, flMaxDist );
#endif
		flMinDist = 0.5 * flMaxDist;
	}

	if ( !WorldGraph.m_fGraphPresent || !WorldGraph.m_fGraphPointersSet || WorldGraph.m_cNodes <= 0 || !WorldGraph.m_pNodes )
	{
		ALERT( at_aiconsole, "Graph not ready for findcover!\n" );
		return FALSE;
	}

	if ( WorldGraph.m_iLastCoverSearch < 0 || WorldGraph.m_iLastCoverSearch >= WorldGraph.m_cNodes )
	{
		WorldGraph.m_iLastCoverSearch = 0;
	}

	iMyNode      = WorldGraph.FindNearestNode( pev->origin, this );
	iThreatNode  = WorldGraph.FindNearestNode( vecThreat, this );
	iMyHullIndex = WorldGraph.HullIndex( this );

	if ( iMyNode == NO_NODE )
	{
		ALERT( at_aiconsole, "FindCover() - %s has no nearest node!\n", STRING( pev->classname ) );
		return FALSE;
	}
	if ( iThreatNode == NO_NODE )
	{
		iThreatNode = iMyNode;
	}

	vecLookersOffset = vecThreat + vecViewOffset;

	for ( i = 0; i < WorldGraph.m_cNodes; i++ )
	{
		int nodeNumber = ( i + WorldGraph.m_iLastCoverSearch ) % WorldGraph.m_cNodes;

		CNode &node                   = WorldGraph.Node( nodeNumber );
		WorldGraph.m_iLastCoverSearch = nodeNumber + 1;

		flDist = ( pev->origin - node.m_vecOrigin ).Length();

		if ( flDist >= flMinDist && flDist < flMaxDist )
		{
			UTIL_TraceLine( node.m_vecOrigin + vecViewOffset, vecLookersOffset, ignore_monsters, ignore_glass, ENT( pev ), &tr );

			if ( tr.flFraction != 1.0 )
			{
				if ( ( iMyNode == iThreatNode ) || WorldGraph.PathLength( iMyNode, nodeNumber, iMyHullIndex, m_afCapability ) <= WorldGraph.PathLength( iThreatNode, nodeNumber, iMyHullIndex, m_afCapability ) )
				{
					if ( FValidateCover( node.m_vecOrigin ) && MoveToLocation( ACT_RUN, 0, node.m_vecOrigin ) )
					{













						return TRUE;
					}
				}
			}
		}
	}
	return FALSE;
}

BOOL CBaseMonster ::BuildNearestRoute( Vector vecThreat, Vector vecViewOffset, float flMinDist, float flMaxDist )
{
	int i;
	int iMyHullIndex;
	int iMyNode;
	float flDist;
	Vector vecLookersOffset;
	TraceResult tr;

	if ( !flMaxDist )
	{
		flMaxDist = 784;
	}

	if ( flMinDist > 0.5 * flMaxDist )
	{
#if _DEBUG
		ALERT( at_console, "FindCover MinDist (%.0f) too close to MaxDist (%.0f)\n", flMinDist, flMaxDist );
#endif
		flMinDist = 0.5 * flMaxDist;
	}

	if ( !WorldGraph.m_fGraphPresent || !WorldGraph.m_fGraphPointersSet || !WorldGraph.m_fRoutingComplete || !WorldGraph.m_pRouteInfo || !WorldGraph.m_pNodes || WorldGraph.m_cNodes <= 0 )
	{
		ALERT( at_aiconsole, "Graph not ready for BuildNearestRoute!\n" );
		return FALSE;
	}

	if ( WorldGraph.m_iLastCoverSearch < 0 || WorldGraph.m_iLastCoverSearch >= WorldGraph.m_cNodes )
	{
		WorldGraph.m_iLastCoverSearch = 0;
	}

	iMyNode      = WorldGraph.FindNearestNode( pev->origin, this );
	iMyHullIndex = WorldGraph.HullIndex( this );

	if ( iMyNode == NO_NODE )
	{
		ALERT( at_aiconsole, "BuildNearestRoute() - %s has no nearest node!\n", STRING( pev->classname ) );
		return FALSE;
	}

	vecLookersOffset = vecThreat + vecViewOffset;

	for ( i = 0; i < WorldGraph.m_cNodes; i++ )
	{
		int nodeNumber = ( i + WorldGraph.m_iLastCoverSearch ) % WorldGraph.m_cNodes;

		CNode &node                   = WorldGraph.Node( nodeNumber );
		WorldGraph.m_iLastCoverSearch = nodeNumber + 1;

		if ( WorldGraph.NextNodeInRoute( iMyNode, nodeNumber, iMyHullIndex, 0 ) != iMyNode )
		{
			flDist = ( vecThreat - node.m_vecOrigin ).Length();

			if ( flDist > flMinDist && flDist < flMaxDist )
			{
				UTIL_TraceLine( node.m_vecOrigin + pev->view_ofs, vecLookersOffset, ignore_monsters, edict(), &tr );

				if ( tr.flFraction == 1.0 )
				{
					if ( BuildRoute( node.m_vecOrigin, bits_MF_TO_LOCATION, NULL ) )
					{
						flMaxDist     = flDist;
						m_vecMoveGoal = node.m_vecOrigin;
						return TRUE;
					}
				}
			}
		}
	}

	return FALSE;
}


BOOL CBaseMonster ::FGetNodeRoute( Vector vecDest )
{
	int iPath[MAX_PATH_SIZE] = {0};
	int iSrcNode, iDestNode;
	int iResult;
	int i;
	int iNumToCopy;

	if ( !WorldGraph.m_fGraphPresent || !WorldGraph.m_fGraphPointersSet || WorldGraph.m_cNodes <= 0 || !WorldGraph.m_pNodes )
	{
		return FALSE;
	}

	iSrcNode  = WorldGraph.FindNearestNode( pev->origin, this );
	iDestNode = WorldGraph.FindNearestNode( vecDest, this );

	if ( iSrcNode == -1 )
	{
		return FALSE;
	}
	else if ( iDestNode == -1 )
	{
		return FALSE;
	}

	int iNodeHull = WorldGraph.HullIndex( this );
	iResult       = WorldGraph.FindShortestPath( iPath, iSrcNode, iDestNode, iNodeHull, m_afCapability );

	if ( !iResult )
	{
#if 1
		ALERT( at_aiconsole, "No Path from %d to %d!\n", iSrcNode, iDestNode );
		return FALSE;
#else
		BOOL bRoutingSave             = WorldGraph.m_fRoutingComplete;
		WorldGraph.m_fRoutingComplete = FALSE;
		iResult                       = WorldGraph.FindShortestPath( iPath, iSrcNode, iDestNode, iNodeHull, m_afCapability );
		WorldGraph.m_fRoutingComplete = bRoutingSave;
		if ( !iResult )
		{
			ALERT( at_aiconsole, "No Path from %d to %d!\n", iSrcNode, iDestNode );
			return FALSE;
		}
		else
		{
			ALERT( at_aiconsole, "Routing is inconsistent!" );
		}
#endif
	}


	if ( iResult > 0 && iResult < ROUTE_SIZE && iResult <= MAX_PATH_SIZE )
	{
		iNumToCopy = iResult;
	}
	else if ( iResult > 0 )
	{
		iNumToCopy = min( ROUTE_SIZE, MAX_PATH_SIZE );
	}
	else
	{
		return FALSE;
	}

	for ( i = 0; i < iNumToCopy; i++ )
	{
		if ( i < MAX_PATH_SIZE && iPath[i] >= 0 && iPath[i] < WorldGraph.m_cNodes && WorldGraph.m_pNodes )
		{
			m_Route[i].vecLocation = WorldGraph.m_pNodes[iPath[i]].m_vecOrigin;
			m_Route[i].iType       = bits_MF_TO_NODE;
		}
		else
		{
			return FALSE;
		}
	}

	if ( iNumToCopy < ROUTE_SIZE )
	{
		m_Route[iNumToCopy].vecLocation = vecDest;
		m_Route[iNumToCopy].iType       = bits_MF_TO_LOCATION | bits_MF_IS_GOAL;
	}

	return TRUE;
}

int CBaseMonster ::FindHintNode( void )
{
	int i;
	TraceResult tr;

	if ( !WorldGraph.m_fGraphPresent || !WorldGraph.m_fGraphPointersSet || WorldGraph.m_cNodes <= 0 || !WorldGraph.m_pNodes )
	{
		ALERT( at_aiconsole, "find_hintnode: graph not ready!\n" );
		return NO_NODE;
	}

	if ( WorldGraph.m_iLastActiveIdleSearch >= WorldGraph.m_cNodes )
	{
		WorldGraph.m_iLastActiveIdleSearch = 0;
	}

	for ( i = 0; i < WorldGraph.m_cNodes; i++ )
	{
		int nodeNumber = ( i + WorldGraph.m_iLastActiveIdleSearch ) % WorldGraph.m_cNodes;
		CNode &node    = WorldGraph.Node( nodeNumber );

		if ( node.m_sHintType )
		{
			if ( FValidateHintType( node.m_sHintType ) )
			{
				if ( !node.m_sHintActivity || LookupActivity( node.m_sHintActivity ) != ACTIVITY_NOT_AVAILABLE )
				{
					UTIL_TraceLine( pev->origin + pev->view_ofs, node.m_vecOrigin + pev->view_ofs, ignore_monsters, ENT( pev ), &tr );

					if ( tr.flFraction == 1.0 )
					{
						WorldGraph.m_iLastActiveIdleSearch = nodeNumber + 1;
						return nodeNumber;
					}
				}
			}
		}
	}

	WorldGraph.m_iLastActiveIdleSearch = 0;

	return NO_NODE;
}

BOOL CBaseMonster ::FindLateralCover( const Vector &vecThreat, const Vector &vecViewOffset )
{
	TraceResult tr;
	Vector vecBestOnLeft;
	Vector vecBestOnRight;
	Vector vecLeftTest;
	Vector vecRightTest;
	Vector vecStepRight;
	int i;

	UTIL_MakeVectors( pev->angles );
	vecStepRight   = gpGlobals->v_right * COVER_DELTA;
	vecStepRight.z = 0;

	vecLeftTest = vecRightTest = pev->origin;

	for ( i = 0; i < COVER_CHECKS; i++ )
	{
		vecLeftTest  = vecLeftTest - vecStepRight;
		vecRightTest = vecRightTest + vecStepRight;

		UTIL_TraceLine( vecThreat + vecViewOffset, vecLeftTest + pev->view_ofs, ignore_monsters, ignore_glass, ENT( pev ) , &tr );

		if ( tr.flFraction != 1.0 )
		{
			if ( FValidateCover( vecLeftTest ) && CheckLocalMove( pev->origin, vecLeftTest, NULL, NULL ) == LOCALMOVE_VALID )
			{
				if ( MoveToLocation( ACT_RUN, 0, vecLeftTest ) )
				{
					return TRUE;
				}
			}
		}

		UTIL_TraceLine( vecThreat + vecViewOffset, vecRightTest + pev->view_ofs, ignore_monsters, ignore_glass, ENT( pev ) , &tr );

		if ( tr.flFraction != 1.0 )
		{
			if ( FValidateCover( vecRightTest ) && CheckLocalMove( pev->origin, vecRightTest, NULL, NULL ) == LOCALMOVE_VALID )
			{
				if ( MoveToLocation( ACT_RUN, 0, vecRightTest ) )
				{
					return TRUE;
				}
			}
		}
	}

	return FALSE;
}
