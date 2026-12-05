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
#include "ai/monsters.h"
#include "ai/nodes.h"
#include "core/animation.h"
#include "systems/doors.h"

#if !defined( _WIN32 )
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#endif

#ifdef _LINUX
#include <unistd.h>
#define CreateDirectory( p, n ) mkdir( p, 0777 )
#endif

CGraph WorldGraph;

LINK_ENTITY_TO_CLASS( info_node, CNodeEnt );
LINK_ENTITY_TO_CLASS( info_node_air, CNodeEnt );

void CGraph ::InitGraph( void )
{
	m_fGraphPresent     = FALSE;
	m_fGraphPointersSet = FALSE;
	m_fRoutingComplete  = FALSE;

	if ( m_pLinkPool )
	{
		free( m_pLinkPool );
		m_pLinkPool = NULL;
	}

	if ( m_pNodes )
	{
		free( m_pNodes );
		m_pNodes = NULL;
	}

	if ( m_di )
	{
		free( m_di );
		m_di = NULL;
	}

	if ( m_pRouteInfo )
	{
		free( m_pRouteInfo );
		m_pRouteInfo = NULL;
	}

	if ( m_pHashLinks )
	{
		free( m_pHashLinks );
		m_pHashLinks = NULL;
	}

	m_cNodes     = 0;
	m_cLinks     = 0;
	m_nRouteInfo = 0;

	m_iLastActiveIdleSearch = 0;
	m_iLastCoverSearch      = 0;
}

int CGraph ::AllocNodes( void )
{
	WorldGraph.m_pNodes = (CNode *)calloc( sizeof( CNode ), MAX_NODES );

	if ( !WorldGraph.m_pNodes )
	{
		ALERT( at_aiconsole, "**ERROR**\nCouldn't malloc %d nodes!\n", WorldGraph.m_cNodes );
		return FALSE;
	}

	return TRUE;
}

void CNodeEnt ::KeyValue( KeyValueData *pkvd )
{
	if ( FStrEq( pkvd->szKeyName, "hinttype" ) )
	{
		m_sHintType    = (short)atoi( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}

	if ( FStrEq( pkvd->szKeyName, "activity" ) )
	{
		m_sHintActivity = (short)atoi( pkvd->szValue );
		pkvd->fHandled  = TRUE;
	}
	else
		CBaseEntity::KeyValue( pkvd );
}

void CNodeEnt ::Spawn( void )
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;

	if ( WorldGraph.m_fGraphPresent )
	{
		REMOVE_ENTITY( edict() );
		return;
	}

	if ( WorldGraph.m_cNodes == 0 )
	{
		CTestHull *pHull = GetClassPtr( (CTestHull *)NULL );
		pHull->Spawn( pev );
	}

	if ( WorldGraph.m_cNodes >= MAX_NODES )
	{
		ALERT( at_aiconsole, "cNodes > MAX_NODES\n" );
		return;
	}

	WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_vecOriginPeek =
	    WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_vecOrigin = pev->origin;
	WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_flHintYaw     = pev->angles.y;
	WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_sHintType     = m_sHintType;
	WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_sHintActivity = m_sHintActivity;

	if ( FClassnameIs( pev, "info_node_air" ) )
		WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_afNodeInfo = bits_NODE_AIR;
	else
		WorldGraph.m_pNodes[WorldGraph.m_cNodes].m_afNodeInfo = 0;

	WorldGraph.m_cNodes++;

	REMOVE_ENTITY( edict() );
}

CStack ::CStack( void )
{
	m_level = 0;
}

void CStack ::Push( int value )
{
	if ( m_level >= MAX_STACK_NODES )
	{
		printf( "Error!\n" );
		return;
	}
	m_stack[m_level] = value;
	m_level++;
}

int CStack ::Pop( void )
{
	if ( m_level <= 0 )
		return -1;

	m_level--;
	return m_stack[m_level];
}

int CStack ::Top( void )
{
	return m_stack[m_level - 1];
}

void CStack ::CopyToArray( int *piArray )
{
	int i;

	for ( i = 0; i < m_level; i++ )
	{
		piArray[i] = m_stack[i];
	}
}

CQueue ::CQueue( void )
{
	m_cSize = 0;
	m_head  = 0;
	m_tail  = -1;
}

void CQueue ::Insert( int iValue, float fPriority )
{
	if ( Full() )
	{
		printf( "Queue is full!\n" );
		return;
	}

	m_tail++;

	if ( m_tail == MAX_STACK_NODES )
	{
		m_tail = 0;
	}

	m_queue[m_tail].Id       = iValue;
	m_queue[m_tail].Priority = fPriority;
	m_cSize++;
}

int CQueue ::Remove( float &fPriority )
{
	if ( m_head == MAX_STACK_NODES )
	{
		m_head = 0;
	}

	m_cSize--;
	fPriority = m_queue[m_head].Priority;
	return m_queue[m_head++].Id;
}

CQueuePriority ::CQueuePriority( void )
{
	m_cSize = 0;
}

void CQueuePriority ::Insert( int iValue, float fPriority )
{
	if ( Full() )
	{
		printf( "Queue is full!\n" );
		return;
	}

	m_heap[m_cSize].Priority = fPriority;
	m_heap[m_cSize].Id       = iValue;
	m_cSize++;
	Heap_SiftUp();
}

int CQueuePriority ::Remove( float &fPriority )
{
	int iReturn = m_heap[0].Id;
	fPriority   = m_heap[0].Priority;

	m_cSize--;

	m_heap[0] = m_heap[m_cSize];

	Heap_SiftDown( 0 );
	return iReturn;
}

#define HEAP_LEFT_CHILD( x ) ( 2 * ( x ) + 1 )
#define HEAP_RIGHT_CHILD( x ) ( 2 * ( x ) + 2 )
#define HEAP_PARENT( x ) ( ( ( x ) - 1 ) / 2 )

void CQueuePriority::Heap_SiftDown( int iSubRoot )
{
	int parent = iSubRoot;
	int child  = HEAP_LEFT_CHILD( parent );

	struct tag_HEAP_NODE Ref = m_heap[parent];

	while ( child < m_cSize )
	{
		int rightchild = HEAP_RIGHT_CHILD( parent );
		if ( rightchild < m_cSize )
		{
			if ( m_heap[rightchild].Priority < m_heap[child].Priority )
			{
				child = rightchild;
			}
		}
		if ( Ref.Priority <= m_heap[child].Priority )
			break;

		m_heap[parent] = m_heap[child];
		parent         = child;
		child          = HEAP_LEFT_CHILD( parent );
	}
	m_heap[parent] = Ref;
}

void CQueuePriority::Heap_SiftUp( void )
{
	int child = m_cSize - 1;
	while ( child )
	{
		int parent = HEAP_PARENT( child );
		if ( m_heap[parent].Priority <= m_heap[child].Priority )
			break;

		struct tag_HEAP_NODE Tmp;
		Tmp            = m_heap[child];
		m_heap[child]  = m_heap[parent];
		m_heap[parent] = Tmp;

		child = parent;
	}
}

int CGraph ::FLoadGraph( char *szMapName )
{
	char szFilename[MAX_PATH];
	int iVersion;
	int length;
	byte *aMemFile;
	byte *pMemFile;

	char szDirName[MAX_PATH];
	GET_GAME_DIR( szDirName );
	strncat( szDirName, "/maps", sizeof( szDirName ) - strlen( szDirName ) - 1 );
#ifdef _WIN32
	CreateDirectory( szDirName, NULL );
#else
	mkdir( szDirName, 0755 );
#endif
	strncat( szDirName, "/graphs", sizeof( szDirName ) - strlen( szDirName ) - 1 );
#ifdef _WIN32
	CreateDirectory( szDirName, NULL );
#else
	mkdir( szDirName, 0755 );
#endif

	snprintf( szFilename, sizeof( szFilename ), "maps/graphs/%s.nod", szMapName );

	pMemFile = aMemFile = LOAD_FILE_FOR_ME( szFilename, &length );

	if ( !aMemFile )
	{
		return FALSE;
	}
	else
	{
		length -= sizeof( int );
		if ( length < 0 )
			goto ShortFile;
		memcpy( &iVersion, pMemFile, sizeof( int ) );
		pMemFile += sizeof( int );

		if ( iVersion != GRAPH_VERSION )
		{
			ALERT( at_aiconsole, "**ERROR** Graph version is %d, expected %d\n", iVersion, GRAPH_VERSION );
			goto ShortFile;
		}

		length -= sizeof( CGraph );
		if ( length < 0 )
			goto ShortFile;
		memcpy( this, pMemFile, sizeof( CGraph ) );
		pMemFile += sizeof( CGraph );

		m_pNodes     = NULL;
		m_pLinkPool  = NULL;
		m_di         = NULL;
		m_pRouteInfo = NULL;
		m_pHashLinks = NULL;

		m_pNodes = (CNode *)calloc( sizeof( CNode ), m_cNodes );

		if ( !m_pNodes )
		{
			ALERT( at_aiconsole, "**ERROR**\nCouldn't malloc %d nodes!\n", m_cNodes );
			goto NoMemory;
		}

		length -= sizeof( CNode ) * m_cNodes;
		if ( length < 0 )
			goto ShortFile;
		memcpy( m_pNodes, pMemFile, sizeof( CNode ) * m_cNodes );
		pMemFile += sizeof( CNode ) * m_cNodes;

		m_pLinkPool = (CLink *)calloc( sizeof( CLink ), m_cLinks );

		if ( !m_pLinkPool )
		{
			ALERT( at_aiconsole, "**ERROR**\nCouldn't malloc %d link!\n", m_cLinks );
			goto NoMemory;
		}

		length -= sizeof( CLink ) * m_cLinks;
		if ( length < 0 )
			goto ShortFile;
		memcpy( m_pLinkPool, pMemFile, sizeof( CLink ) * m_cLinks );
		pMemFile += sizeof( CLink ) * m_cLinks;

		m_di = (DIST_INFO *)calloc( sizeof( DIST_INFO ), m_cNodes );
		if ( !m_di )
		{
			ALERT( at_aiconsole, "***ERROR**\nCouldn't malloc %d entries sorting nodes!\n", m_cNodes );
			goto NoMemory;
		}

		length -= sizeof( DIST_INFO ) * m_cNodes;
		if ( length < 0 )
			goto ShortFile;
		memcpy( m_di, pMemFile, sizeof( DIST_INFO ) * m_cNodes );
		pMemFile += sizeof( DIST_INFO ) * m_cNodes;

		m_fRoutingComplete = FALSE;
		m_pRouteInfo       = (char *)calloc( sizeof( char ), m_nRouteInfo );
		if ( !m_pRouteInfo )
		{
			ALERT( at_aiconsole, "***ERROR**\nCounldn't malloc %d route bytes!\n", m_nRouteInfo );
			goto NoMemory;
		}
		m_CheckedCounter = 0;
		for ( int i = 0; i < m_cNodes; i++ )
		{
			m_di[i].m_CheckedEvent = 0;
		}

		length -= sizeof( char ) * m_nRouteInfo;
		if ( length < 0 )
			goto ShortFile;
		memcpy( m_pRouteInfo, pMemFile, sizeof( char ) * m_nRouteInfo );
		pMemFile += sizeof( char ) * m_nRouteInfo;
		m_fRoutingComplete = TRUE;

		m_pHashLinks = (short *)calloc( sizeof( short ), m_nHashLinks );
		if ( !m_pHashLinks )
		{
			ALERT( at_aiconsole, "***ERROR**\nCounldn't malloc %d hash link bytes!\n", m_nHashLinks );
			goto NoMemory;
		}

		length -= sizeof( short ) * m_nHashLinks;
		if ( length < 0 )
			goto ShortFile;
		memcpy( m_pHashLinks, pMemFile, sizeof( short ) * m_nHashLinks );
		pMemFile += sizeof( short ) * m_nHashLinks;

		m_fGraphPresent     = TRUE;
		m_fGraphPointersSet = FALSE;

		FREE_FILE( aMemFile );

		if ( length != 0 )
		{
			ALERT( at_aiconsole, "***WARNING***:Node graph was longer than expected by %d bytes.!\n", length );
		}

		return TRUE;
	}

ShortFile:
NoMemory:
	FREE_FILE( aMemFile );
	return FALSE;
}

int CGraph ::FSaveGraph( char *szMapName )
{
	int iVersion = GRAPH_VERSION;
	char szFilename[MAX_PATH];
	FILE *file;

	if ( !m_fGraphPresent || !m_fGraphPointersSet )
	{
		ALERT( at_aiconsole, "Graph not ready!\n" );
		return FALSE;
	}

	GET_GAME_DIR( szFilename );
	strncat( szFilename, "/maps", sizeof( szFilename ) - strlen( szFilename ) - 1 );
#ifdef _WIN32
	CreateDirectory( szFilename, NULL );
#else
	mkdir( szFilename, 0755 );
#endif
	strncat( szFilename, "/graphs", sizeof( szFilename ) - strlen( szFilename ) - 1 );
#ifdef _WIN32
	CreateDirectory( szFilename, NULL );
#else
	mkdir( szFilename, 0755 );
#endif

	strncat( szFilename, "/", sizeof( szFilename ) - strlen( szFilename ) - 1 );
	strncat( szFilename, szMapName, sizeof( szFilename ) - strlen( szFilename ) - 1 );
	strncat( szFilename, ".nod", sizeof( szFilename ) - strlen( szFilename ) - 1 );

	file = fopen( szFilename, "wb" );

	ALERT( at_aiconsole, "Created: %s\n", szFilename );

	if ( !file )
	{
		ALERT( at_aiconsole, "Couldn't Create: %s\n", szFilename );
		return FALSE;
	}
	else
	{
		fwrite( &iVersion, sizeof( int ), 1, file );

		fwrite( this, sizeof( CGraph ), 1, file );

		fwrite( m_pNodes, sizeof( CNode ), m_cNodes, file );

		fwrite( m_pLinkPool, sizeof( CLink ), m_cLinks, file );

		fwrite( m_di, sizeof( DIST_INFO ), m_cNodes, file );

		if ( m_pRouteInfo && m_nRouteInfo )
		{
			fwrite( m_pRouteInfo, sizeof( char ), m_nRouteInfo, file );
		}

		if ( m_pHashLinks && m_nHashLinks )
		{
			fwrite( m_pHashLinks, sizeof( short ), m_nHashLinks, file );
		}
		fclose( file );
		return TRUE;
	}
}

int CGraph ::FSetGraphPointers( void )
{
	int i;
	edict_t *pentLinkEnt;

	for ( i = 0; i < m_cLinks; i++ )
	{

		if ( m_pLinkPool[i].m_pLinkEnt != NULL )
		{
			char name[5];

			memcpy( name, m_pLinkPool[i].m_szLinkEntModelname, 4 );
			name[4]     = 0;
			pentLinkEnt = FIND_ENTITY_BY_STRING( NULL, "model", name );

			if ( FNullEnt( pentLinkEnt ) )
			{
				ALERT( at_aiconsole, "**Could not find model %s\n", name );
				m_pLinkPool[i].m_pLinkEnt = NULL;
			}
			else
			{
				m_pLinkPool[i].m_pLinkEnt = VARS( pentLinkEnt );

				if ( !FBitSet( m_pLinkPool[i].m_pLinkEnt->flags, FL_GRAPHED ) )
				{
					m_pLinkPool[i].m_pLinkEnt->flags += FL_GRAPHED;
				}
			}
		}
	}

	m_fGraphPointersSet = TRUE;
	return TRUE;
}

int CGraph ::CheckNODFile( char *szMapName )
{
	int retValue;

	char szBspFilename[MAX_PATH];
	char szGraphFilename[MAX_PATH];

	snprintf( szBspFilename, sizeof( szBspFilename ), "maps/%s.bsp", szMapName );

	snprintf( szGraphFilename, sizeof( szGraphFilename ), "maps/graphs/%s.nod", szMapName );

	retValue = TRUE;

	int iCompare;
	if ( COMPARE_FILE_TIME( szBspFilename, szGraphFilename, &iCompare ) )
	{
		if ( iCompare > 0 )
		{
			ALERT( at_aiconsole, ".NOD File will be updated\n\n" );
			retValue = FALSE;
		}
	}
	else
	{
		retValue = FALSE;
	}

	return retValue;
}

#define UNNUMBERED_NODE -1
void CGraph::SortNodes( void )
{
	int iNodeCnt = 0;
	int i;
	m_pNodes[0].m_iPreviousNode = iNodeCnt++;

	for ( i = 1; i < m_cNodes; i++ )
	{
		m_pNodes[i].m_iPreviousNode = UNNUMBERED_NODE;
	}

	for ( i = 0; i < m_cNodes; i++ )
	{
		for ( int j = 0; j < m_pNodes[i].m_cNumLinks; j++ )
		{
			int iDestNode = INodeLink( i, j );
			if ( m_pNodes[iDestNode].m_iPreviousNode == UNNUMBERED_NODE )
			{
				m_pNodes[iDestNode].m_iPreviousNode = iNodeCnt++;
			}
		}
	}

	for ( i = 0; i < m_cNodes; i++ )
	{
		if ( m_pNodes[i].m_iPreviousNode == UNNUMBERED_NODE )
		{
			m_pNodes[i].m_iPreviousNode = iNodeCnt++;
		}
	}

	for ( i = 0; i < m_cLinks; i++ )
	{
		m_pLinkPool[i].m_iSrcNode  = m_pNodes[m_pLinkPool[i].m_iSrcNode].m_iPreviousNode;
		m_pLinkPool[i].m_iDestNode = m_pNodes[m_pLinkPool[i].m_iDestNode].m_iPreviousNode;
	}

	for ( i = 0; i < m_cNodes; i++ )
	{
		while ( m_pNodes[i].m_iPreviousNode != i )
		{
			int iDestNode       = m_pNodes[i].m_iPreviousNode;
			CNode TempNode      = m_pNodes[iDestNode];
			m_pNodes[iDestNode] = m_pNodes[i];
			m_pNodes[i]         = TempNode;
		}
	}
}

void CGraph::BuildRegionTables( void )
{
	if ( m_di )
	{
		free( m_di );
		m_di = NULL;
	}

	if ( m_cNodes <= 0 || !m_pNodes )
	{
		return;
	}

	m_di = (DIST_INFO *)calloc( sizeof( DIST_INFO ), m_cNodes );
	if ( !m_di )
	{
		ALERT( at_aiconsole, "Couldn't allocated node ordering array.\n" );
		return;
	}

	int i;
	for ( i = 0; i < 3; i++ )
	{
		m_RegionMin[i] = 999999999.0;
		m_RegionMax[i] = -999999999.0;
	}
	for ( i = 0; i < m_cNodes; i++ )
	{
		if ( m_pNodes[i].m_vecOrigin.x < m_RegionMin[0] )
			m_RegionMin[0] = m_pNodes[i].m_vecOrigin.x;
		if ( m_pNodes[i].m_vecOrigin.y < m_RegionMin[1] )
			m_RegionMin[1] = m_pNodes[i].m_vecOrigin.y;
		if ( m_pNodes[i].m_vecOrigin.z < m_RegionMin[2] )
			m_RegionMin[2] = m_pNodes[i].m_vecOrigin.z;

		if ( m_pNodes[i].m_vecOrigin.x > m_RegionMax[0] )
			m_RegionMax[0] = m_pNodes[i].m_vecOrigin.x;
		if ( m_pNodes[i].m_vecOrigin.y > m_RegionMax[1] )
			m_RegionMax[1] = m_pNodes[i].m_vecOrigin.y;
		if ( m_pNodes[i].m_vecOrigin.z > m_RegionMax[2] )
			m_RegionMax[2] = m_pNodes[i].m_vecOrigin.z;
	}
	for ( i = 0; i < m_cNodes; i++ )
	{
		m_pNodes[i].m_Region[0] = CALC_RANGE( m_pNodes[i].m_vecOrigin.x, m_RegionMin[0], m_RegionMax[0] );
		m_pNodes[i].m_Region[1] = CALC_RANGE( m_pNodes[i].m_vecOrigin.y, m_RegionMin[1], m_RegionMax[1] );
		m_pNodes[i].m_Region[2] = CALC_RANGE( m_pNodes[i].m_vecOrigin.z, m_RegionMin[2], m_RegionMax[2] );
	}

	for ( i = 0; i < 3; i++ )
	{
		int j;
		for ( j = 0; j < NUM_RANGES; j++ )
		{
			m_RangeStart[i][j] = MAX_NODES + 1;
			m_RangeEnd[i][j]   = -1;
		}
		for ( j = 0; j < m_cNodes; j++ )
		{
			m_di[j].m_SortedBy[i] = j;
		}

		for ( j = 0; j < m_cNodes - 1; j++ )
		{
			int jNode  = m_di[j].m_SortedBy[i];
			int jCodeX = m_pNodes[jNode].m_Region[0];
			int jCodeY = m_pNodes[jNode].m_Region[1];
			int jCodeZ = m_pNodes[jNode].m_Region[2];
			int jCode;
			switch ( i )
			{
			case 0:
				jCode = ( jCodeX << 16 ) + ( jCodeY << 8 ) + jCodeZ;
				break;
			case 1:
				jCode = ( jCodeY << 16 ) + ( jCodeZ << 8 ) + jCodeX;
				break;
			case 2:
				jCode = ( jCodeZ << 16 ) + ( jCodeX << 8 ) + jCodeY;
				break;
			}

			for ( int k = j + 1; k < m_cNodes; k++ )
			{
				int kNode  = m_di[k].m_SortedBy[i];
				int kCodeX = m_pNodes[kNode].m_Region[0];
				int kCodeY = m_pNodes[kNode].m_Region[1];
				int kCodeZ = m_pNodes[kNode].m_Region[2];
				int kCode;
				switch ( i )
				{
				case 0:
					kCode = ( kCodeX << 16 ) + ( kCodeY << 8 ) + kCodeZ;
					break;
				case 1:
					kCode = ( kCodeY << 16 ) + ( kCodeZ << 8 ) + kCodeX;
					break;
				case 2:
					kCode = ( kCodeZ << 16 ) + ( kCodeX << 8 ) + kCodeY;
					break;
				}

				if ( kCode < jCode )
				{
					int Tmp               = m_di[j].m_SortedBy[i];
					m_di[j].m_SortedBy[i] = m_di[k].m_SortedBy[i];
					m_di[k].m_SortedBy[i] = Tmp;
				}
			}
		}
	}

	for ( i = 0; i < m_cNodes; i++ )
	{
		int CodeX = m_pNodes[m_di[i].m_SortedBy[0]].m_Region[0];
		int CodeY = m_pNodes[m_di[i].m_SortedBy[1]].m_Region[1];
		int CodeZ = m_pNodes[m_di[i].m_SortedBy[2]].m_Region[2];

		if ( i < m_RangeStart[0][CodeX] )
		{
			m_RangeStart[0][CodeX] = i;
		}
		if ( i < m_RangeStart[1][CodeY] )
		{
			m_RangeStart[1][CodeY] = i;
		}
		if ( i < m_RangeStart[2][CodeZ] )
		{
			m_RangeStart[2][CodeZ] = i;
		}
		if ( m_RangeEnd[0][CodeX] < i )
		{
			m_RangeEnd[0][CodeX] = i;
		}
		if ( m_RangeEnd[1][CodeY] < i )
		{
			m_RangeEnd[1][CodeY] = i;
		}
		if ( m_RangeEnd[2][CodeZ] < i )
		{
			m_RangeEnd[2][CodeZ] = i;
		}
	}

	memset( m_Cache, 0, sizeof( m_Cache ) );
}
