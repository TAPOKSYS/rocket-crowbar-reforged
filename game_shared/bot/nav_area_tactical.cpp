
#pragma warning( disable : 4530 )
#pragma warning( disable : 4786 )

#include <list>
#include <vector>
#include <algorithm>

#include <fcntl.h>
#include <sys/stat.h>
#include <assert.h>

#ifdef _WIN32
#include <io.h>

#else
#include <unistd.h>
#define _write write
#define _close close
#define MAX_OSPATH PATH_MAX
#endif

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "core/player.h"
#include "gamerules.h"
#include "bot_util.h"

#include "cs_bot.h"
#include "cs_bot_manager.h"
#include "hostage.h"

#include "nav.h"
#include "nav_node.h"
#include "nav_area.h"

#include "pm_shared.h"

extern void HintMessageToAllPlayers( const char *message );

unsigned int CNavArea::m_nextID = 1;
NavAreaList TheNavAreaList;

static NavAreaList goodSizedAreaList;

static void buildGoodSizedList( void )
{
	const float minSize = 200.0f;

	NavAreaList::iterator iter;
	for ( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;

		const Extent *extent = area->GetExtent();
		if ( extent->SizeX() < minSize || extent->SizeY() < minSize )
			continue;

		goodSizedAreaList.push_back( area );
	}
}


HidingSpotList TheHidingSpotList;
unsigned int HidingSpot::m_nextID       = 1;
unsigned int HidingSpot::m_masterMarker = 0;

void DestroyHidingSpots( void )
{
	for ( NavAreaList::iterator areaIter = TheNavAreaList.begin(); areaIter != TheNavAreaList.end(); ++areaIter )
	{
		CNavArea *area = *areaIter;

		area->m_hidingSpotList.clear();
	}

	HidingSpot::m_nextID = 0;

	for ( HidingSpotList::iterator iter = TheHidingSpotList.begin(); iter != TheHidingSpotList.end(); ++iter )
		delete *iter;

	TheHidingSpotList.clear();
}



HidingSpot::HidingSpot( void )
{
	m_pos   = Vector( 0, 0, 0 );
	m_id    = 0;
	m_flags = 0;

	TheHidingSpotList.push_back( this );
}



HidingSpot::HidingSpot( const Vector *pos, unsigned char flags )
{
	m_pos   = *pos;
	m_id    = m_nextID++;
	m_flags = flags;

	TheHidingSpotList.push_back( this );
}

void HidingSpot::Save( int fd, unsigned int version ) const
{
	_write( fd, &m_id, sizeof( unsigned int ) );
	_write( fd, &m_pos, 3 * sizeof( float ) );
	_write( fd, &m_flags, sizeof( unsigned char ) );
}

void HidingSpot::Load( SteamFile *file, unsigned int version )
{
	file->Read( &m_id, sizeof( unsigned int ) );
	file->Read( &m_pos, 3 * sizeof( float ) );
	file->Read( &m_flags, sizeof( unsigned char ) );

	if ( m_id >= m_nextID )
		m_nextID = m_id + 1;
}



HidingSpot *GetHidingSpotByID( unsigned int id )
{
	for ( HidingSpotList::iterator iter = TheHidingSpotList.begin(); iter != TheHidingSpotList.end(); ++iter )
	{
		HidingSpot *spot = *iter;

		if ( spot->GetID() == id )
			return spot;
	}

	return NULL;
}




void ApproachAreaAnalysisPrep( void )
{
	buildGoodSizedList();
}

void CleanupApproachAreaAnalysisPrep( void )
{
	goodSizedAreaList.clear();
}




bool CNavArea::IsHidingSpotCollision( const Vector *pos ) const
{
	const float collisionRange = 30.0f;

	for ( HidingSpotList::const_iterator iter = m_hidingSpotList.begin(); iter != m_hidingSpotList.end(); ++iter )
	{
		const HidingSpot *spot = *iter;

		if ( ( *spot->GetPosition() - *pos ).IsLengthLessThan( collisionRange ) )
			return true;
	}

	return false;
}

bool IsHidingSpotInCover( const Vector *spot )
{
	int coverCount = 0;
	TraceResult result;

	Vector from = *spot;
	from.z += HalfHumanHeight;

	Vector to;

	to = from + Vector( 0, 0, 20.0f );
	UTIL_TraceLine( from, to, ignore_monsters, NULL, &result );
	if ( result.flFraction != 1.0f )
		return true;

	const float coverRange = 100.0f;
	const float inc        = M_PI / 8.0f;

	for ( float angle = 0.0f; angle < 2.0f * M_PI; angle += inc )
	{
		to = from + Vector( coverRange * cos( angle ), coverRange * sin( angle ), HalfHumanHeight );

		UTIL_TraceLine( from, to, ignore_monsters, NULL, &result );

		if ( result.flFraction != 1.0f )
			++coverCount;
	}

	const int halfCover = 8;
	if ( coverCount < halfCover )
		return false;

	return true;
}



void CNavArea::ComputeHidingSpots( void )
{
	struct
	{
		float lo, hi;
	} extent;

	if ( GetAttributes() & NAV_JUMP )
		return;

	int cornerCount[NUM_CORNERS];
	for ( int i = 0; i < NUM_CORNERS; ++i )
		cornerCount[i] = 0;

	const float cornerSize = 20.0f;

	for ( int d = 0; d < NUM_DIRECTIONS; ++d )
	{
		extent.lo = 999999.9f;
		extent.hi = -999999.9f;

		bool isHoriz = ( d == NORTH || d == SOUTH ) ? true : false;

		for ( NavConnectList::iterator iter = m_connect[d].begin(); iter != m_connect[d].end(); ++iter )
		{
			NavConnect connect = *iter;

			if ( connect.area->IsConnected( this, OppositeDirection( static_cast< NavDirType >( d ) ) ) == false )
				continue;

			if ( connect.area->GetAttributes() & NAV_JUMP )
				continue;

			if ( isHoriz )
			{
				if ( connect.area->m_extent.lo.x < extent.lo )
					extent.lo = connect.area->m_extent.lo.x;

				if ( connect.area->m_extent.hi.x > extent.hi )
					extent.hi = connect.area->m_extent.hi.x;
			}
			else
			{
				if ( connect.area->m_extent.lo.y < extent.lo )
					extent.lo = connect.area->m_extent.lo.y;

				if ( connect.area->m_extent.hi.y > extent.hi )
					extent.hi = connect.area->m_extent.hi.y;
			}
		}

		switch ( d )
		{
		case NORTH:
			if ( extent.lo - m_extent.lo.x >= cornerSize )
				++cornerCount[NORTH_WEST];

			if ( m_extent.hi.x - extent.hi >= cornerSize )
				++cornerCount[NORTH_EAST];
			break;

		case SOUTH:
			if ( extent.lo - m_extent.lo.x >= cornerSize )
				++cornerCount[SOUTH_WEST];

			if ( m_extent.hi.x - extent.hi >= cornerSize )
				++cornerCount[SOUTH_EAST];
			break;

		case EAST:
			if ( extent.lo - m_extent.lo.y >= cornerSize )
				++cornerCount[NORTH_EAST];

			if ( m_extent.hi.y - extent.hi >= cornerSize )
				++cornerCount[SOUTH_EAST];
			break;

		case WEST:
			if ( extent.lo - m_extent.lo.y >= cornerSize )
				++cornerCount[NORTH_WEST];

			if ( m_extent.hi.y - extent.hi >= cornerSize )
				++cornerCount[SOUTH_WEST];
			break;
		}
	}

	float offset = 12.5f;

	if ( cornerCount[NORTH_WEST] == 2 )
	{
		Vector pos = *GetCorner( NORTH_WEST ) + Vector( offset, offset, 0.0f );

		m_hidingSpotList.push_back( new HidingSpot( &pos, ( IsHidingSpotInCover( &pos ) ) ? HidingSpot::IN_COVER : 0 ) );
	}

	if ( cornerCount[NORTH_EAST] == 2 )
	{
		Vector pos = *GetCorner( NORTH_EAST ) + Vector( -offset, offset, 0.0f );
		if ( !IsHidingSpotCollision( &pos ) )
			m_hidingSpotList.push_back( new HidingSpot( &pos, ( IsHidingSpotInCover( &pos ) ) ? HidingSpot::IN_COVER : 0 ) );
	}

	if ( cornerCount[SOUTH_WEST] == 2 )
	{
		Vector pos = *GetCorner( SOUTH_WEST ) + Vector( offset, -offset, 0.0f );
		if ( !IsHidingSpotCollision( &pos ) )
			m_hidingSpotList.push_back( new HidingSpot( &pos, ( IsHidingSpotInCover( &pos ) ) ? HidingSpot::IN_COVER : 0 ) );
	}

	if ( cornerCount[SOUTH_EAST] == 2 )
	{
		Vector pos = *GetCorner( SOUTH_EAST ) + Vector( -offset, -offset, 0.0f );
		if ( !IsHidingSpotCollision( &pos ) )
			m_hidingSpotList.push_back( new HidingSpot( &pos, ( IsHidingSpotInCover( &pos ) ) ? HidingSpot::IN_COVER : 0 ) );
	}
}



void ClassifySniperSpot( HidingSpot *spot )
{
	Vector eye = *spot->GetPosition() + Vector( 0, 0, HalfHumanHeight );
	Vector walkable;
	TraceResult result;

	Extent sniperExtent;
	float farthestRangeSq        = 0.0f;
	const float minSniperRangeSq = 1000.0f * 1000.0f;
	bool found                   = false;

	for ( NavAreaList::iterator iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;

		const Extent *extent = area->GetExtent();

		for ( walkable.y = extent->lo.y + GenerationStepSize / 2.0f; walkable.y < extent->hi.y; walkable.y += GenerationStepSize )
		{
			for ( walkable.x = extent->lo.x + GenerationStepSize / 2.0f; walkable.x < extent->hi.x; walkable.x += GenerationStepSize )
			{
				walkable.z = area->GetZ( &walkable ) + HalfHumanHeight;

				UTIL_TraceLine( eye, walkable, ignore_monsters, ignore_glass, NULL, &result );

				if ( result.flFraction == 1.0f && !result.fStartSolid )
				{

					float rangeSq = ( eye - walkable ).LengthSquared();
					if ( rangeSq > farthestRangeSq )
					{
						farthestRangeSq = rangeSq;

						if ( rangeSq >= minSniperRangeSq )
						{
							if ( found )
							{
								if ( walkable.x < sniperExtent.lo.x )
									sniperExtent.lo.x = walkable.x;
								if ( walkable.x > sniperExtent.hi.x )
									sniperExtent.hi.x = walkable.x;

								if ( walkable.y < sniperExtent.lo.y )
									sniperExtent.lo.y = walkable.y;
								if ( walkable.y > sniperExtent.hi.y )
									sniperExtent.hi.y = walkable.y;
							}
							else
							{
								sniperExtent.lo = walkable;
								sniperExtent.hi = walkable;
								found           = true;
							}
						}
					}
				}
			}
		}
	}

	if ( found )
	{
		float snipableArea = sniperExtent.Area();

		const float minIdealSniperArea = 200.0f * 200.0f;
		const float longSniperRangeSq  = 1500.0f * 1500.0f;

		if ( snipableArea >= minIdealSniperArea || farthestRangeSq >= longSniperRangeSq )
			spot->SetFlags( HidingSpot::IDEAL_SNIPER_SPOT );
		else
			spot->SetFlags( HidingSpot::GOOD_SNIPER_SPOT );
	}
}



void CNavArea::ComputeSniperSpots( void )
{
	if ( cv_bot_quicksave.value > 0.0f )
		return;

	for ( HidingSpotList::iterator iter = m_hidingSpotList.begin(); iter != m_hidingSpotList.end(); ++iter )
	{
		HidingSpot *spot = *iter;

		ClassifySniperSpot( spot );
	}
}



SpotEncounter *CNavArea::GetSpotEncounter( const CNavArea *from, const CNavArea *to )
{
	if ( from && to )
	{
		SpotEncounter *e;

		for ( SpotEncounterList::iterator iter = m_spotEncounterList.begin(); iter != m_spotEncounterList.end(); ++iter )
		{
			e = &( *iter );

			if ( e->from.area == from && e->to.area == to )
				return e;
		}
	}

	return NULL;
}



void CNavArea::AddSpotEncounters( const CNavArea *from, NavDirType fromDir, const CNavArea *to, NavDirType toDir )
{
	SpotEncounter e;

	e.from.area = const_cast< CNavArea * >( from );
	e.fromDir   = fromDir;

	e.to.area = const_cast< CNavArea * >( to );
	e.toDir   = toDir;

	float halfWidth;
	ComputePortal( to, toDir, &e.path.to, &halfWidth );
	ComputePortal( from, fromDir, &e.path.from, &halfWidth );

	const float eyeHeight = HalfHumanHeight;
	e.path.from.z         = from->GetZ( &e.path.from ) + eyeHeight;
	e.path.to.z           = to->GetZ( &e.path.to ) + eyeHeight;

	Vector dir   = e.path.to - e.path.from;
	float length = dir.NormalizeInPlace();

	HidingSpot::ChangeMasterMarker();

	const float stepSize     = 25.0f;
	const float seeSpotRange = 2000.0f;
	TraceResult result;

	Vector eye, delta;
	HidingSpot *spot;
	SpotOrder spotOrder;

	bool done = false;
	for ( float along = 0.0f; !done; along += stepSize )
	{
		if ( along >= length )
		{
			along = length;
			done  = true;
		}

		eye = e.path.from + along * dir;

		for ( HidingSpotList::iterator iter = TheHidingSpotList.begin(); iter != TheHidingSpotList.end(); ++iter )
		{
			spot = *iter;

			if ( !spot->HasGoodCover() )
				continue;

			if ( spot->IsMarked() )
				continue;

			const Vector *spotPos = spot->GetPosition();

			delta.x = spotPos->x - eye.x;
			delta.y = spotPos->y - eye.y;
			delta.z = ( spotPos->z + eyeHeight ) - eye.z;

			if ( delta.IsLengthGreaterThan( seeSpotRange ) )
				continue;

			UTIL_TraceLine( eye, Vector( spotPos->x, spotPos->y, spotPos->z + HalfHumanHeight ), ignore_monsters, ignore_glass, NULL, &result );
			if ( result.flFraction != 1.0f )
				continue;

			delta.NormalizeInPlace();
			float dot = DotProduct( dir, delta );
			if ( dot < 0.7071f && dot > -0.7071f )
			{
				if ( along > 0.0f )
				{
					spotOrder.spot = spot;
					spotOrder.t    = along / length;
					e.spotList.push_back( spotOrder );
				}
			}

			spot->Mark();
		}
	}

	m_spotEncounterList.push_back( e );
}




void CNavArea::ComputeSpotEncounters( void )
{
	m_spotEncounterList.clear();

	if ( cv_bot_quicksave.value > 0.0f )
		return;

	for ( int fromDir = 0; fromDir < NUM_DIRECTIONS; ++fromDir )
	{
		for ( NavConnectList::iterator fromIter = m_connect[fromDir].begin(); fromIter != m_connect[fromDir].end(); ++fromIter )
		{
			NavConnect *fromCon = &( *fromIter );

			for ( int toDir = 0; toDir < NUM_DIRECTIONS; ++toDir )
			{
				for ( NavConnectList::iterator toIter = m_connect[toDir].begin(); toIter != m_connect[toDir].end(); ++toIter )
				{
					NavConnect *toCon = &( *toIter );

					if ( toCon == fromCon )
						continue;

					AddSpotEncounters( fromCon->area, (NavDirType)fromDir, toCon->area, (NavDirType)toDir );
				}
			}
		}
	}
}



void CNavArea::DecayDanger( void )
{
	const float decayRate = 1.0f / 120.0f;

	for ( int i = 0; i < MAX_AREA_TEAMS; ++i )
	{
		float deltaT      = gpGlobals->time - m_dangerTimestamp[i];
		float decayAmount = decayRate * deltaT;

		m_danger[i] -= decayAmount;
		if ( m_danger[i] < 0.0f )
			m_danger[i] = 0.0f;

		m_dangerTimestamp[i] = gpGlobals->time;
	}
}



void CNavArea::IncreaseDanger( int teamID, float amount )
{
	DecayDanger();

	m_danger[teamID] += amount;
	m_dangerTimestamp[teamID] = gpGlobals->time;
}



float CNavArea::GetDanger( int teamID )
{
	DecayDanger();
	return m_danger[teamID];
}



void IncreaseDangerNearby( int teamID, float amount, CNavArea *startArea, const Vector *pos, float maxRadius )
{
	if ( startArea == NULL )
		return;

	CNavArea::MakeNewMarker();
	CNavArea::ClearSearchLists();

	startArea->AddToOpenList();
	startArea->SetTotalCost( 0.0f );
	startArea->Mark();
	startArea->IncreaseDanger( teamID, amount );

	while ( !CNavArea::IsOpenListEmpty() )
	{
		CNavArea *area = CNavArea::PopOpenList();

		for ( int dir = 0; dir < NUM_DIRECTIONS; ++dir )
		{
			int count = area->GetAdjacentCount( (NavDirType)dir );
			for ( int i = 0; i < count; ++i )
			{
				CNavArea *adjArea = area->GetAdjacentArea( (NavDirType)dir, i );

				if ( !adjArea->IsMarked() )
				{
					float cost = ( *adjArea->GetCenter() - *pos ).Length();
					if ( cost <= maxRadius )
					{
						adjArea->AddToOpenList();
						adjArea->SetTotalCost( cost );
						adjArea->Mark();
						adjArea->IncreaseDanger( teamID, amount * cost / maxRadius );
					}
				}
			}
		}
	}
}



void DrawDanger( void )
{
	for ( NavAreaList::iterator iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;

		Vector center = *area->GetCenter();
		Vector top;
		center.z = area->GetZ( &center );

		float danger = area->GetDanger( 0 );
		if ( danger > 0.1f )
		{
			top.x = center.x;
			top.y = center.y;
			top.z = center.z + 10.0f * danger;
			UTIL_DrawBeamPoints( center, top, 3.0f, 255, 0, 0 );
		}

		danger = area->GetDanger( 1 );
		if ( danger > 0.1f )
		{
			top.x = center.x;
			top.y = center.y;
			top.z = center.z + 10.0f * danger;
			UTIL_DrawBeamPoints( center, top, 3.0f, 0, 0, 255 );
		}
	}
}



bool IsSpotOccupied( CBaseEntity *me, const Vector *pos )
{
	const float closeRange = 75.0f;

	float range;
	CBasePlayer *player = UTIL_GetClosestPlayer( pos, &range );

	if ( player != me )
	{
		if ( player && range < closeRange )
			return true;
	}

	if ( g_pHostages )
	{
		CHostage *hostage = g_pHostages->GetClosestHostage( *pos, &range );
		if ( hostage && hostage != me && range < closeRange )
			return true;
	}

	return false;
}

class CollectHidingSpotsFunctor
{
  public:
	CollectHidingSpotsFunctor( CBaseEntity *me, const Vector *origin, float range, unsigned char flags, Place place = UNDEFINED_PLACE, bool useCrouchAreas = true )
	{
		m_me             = me;
		m_count          = 0;
		m_origin         = origin;
		m_range          = range;
		m_flags          = flags;
		m_place          = place;
		m_useCrouchAreas = useCrouchAreas;
	}

	enum
	{
		MAX_SPOTS = 256
	};

	bool operator()( CNavArea *area )
	{
		if ( m_place != UNDEFINED_PLACE && area->GetPlace() != m_place )
			return true;

		const HidingSpotList *list = area->GetHidingSpotList();

		for ( HidingSpotList::const_iterator iter = list->begin(); iter != list->end() && m_count < MAX_SPOTS; ++iter )
		{
			const HidingSpot *spot = *iter;

			if ( m_useCrouchAreas == false )
			{
				CNavArea *area = TheNavAreaGrid.GetNavArea( spot->GetPosition() );
				if ( area && ( area->GetAttributes() & NAV_CROUCH ) )
					continue;
			}

			if ( m_range > 0.0f )
				if ( ( *spot->GetPosition() - *m_origin ).IsLengthGreaterThan( m_range ) )
					continue;

			if ( IsSpotOccupied( m_me, spot->GetPosition() ) )
			{
				continue;
			}

			if ( m_flags & spot->GetFlags() )
			{
				m_hidingSpot[m_count++] = spot->GetPosition();
			}
		}

		if ( m_count == MAX_SPOTS )
			return false;

		return true;
	}



	void RemoveSpot( int i )
	{
		if ( m_count == 0 )
			return;

		for ( int j = i + 1; j < m_count; ++j )
			m_hidingSpot[j - 1] = m_hidingSpot[j];

		--m_count;
	}

	CBaseEntity *m_me;
	const Vector *m_origin;
	float m_range;

	const Vector *m_hidingSpot[MAX_SPOTS];
	int m_count;

	unsigned char m_flags;
	Place m_place;
	bool m_useCrouchAreas;
};





const Vector *FindNearbyHidingSpot( CBaseEntity *me, const Vector *pos, CNavArea *startArea, float maxRange, bool isSniper, bool useNearest )
{
	if ( startArea == NULL )
		return NULL;

	if ( isSniper )
	{
		CollectHidingSpotsFunctor collector( me, pos, maxRange, HidingSpot::IDEAL_SNIPER_SPOT );
		SearchSurroundingAreas( startArea, pos, collector, maxRange );

		if ( collector.m_count )
		{
			int which = RANDOM_LONG( 0, collector.m_count - 1 );
			return collector.m_hidingSpot[which];
		}
		else
		{
			CollectHidingSpotsFunctor collector( me, pos, maxRange, HidingSpot::GOOD_SNIPER_SPOT );
			SearchSurroundingAreas( startArea, pos, collector, maxRange );

			if ( collector.m_count )
			{
				int which = RANDOM_LONG( 0, collector.m_count - 1 );
				return collector.m_hidingSpot[which];
			}

		}
	}

	CollectHidingSpotsFunctor collector( me, pos, maxRange, HidingSpot::IN_COVER );
	SearchSurroundingAreas( startArea, pos, collector, maxRange );

	if ( collector.m_count == 0 )
		return NULL;

	if ( useNearest )
	{
		const Vector *closest = NULL;
		float closeRangeSq    = 9999999999.9f;
		for ( int i = 0; i < collector.m_count; ++i )
		{
			float rangeSq = ( *collector.m_hidingSpot[i] - *pos ).LengthSquared();
			if ( rangeSq < closeRangeSq )
			{
				closeRangeSq = rangeSq;
				closest      = collector.m_hidingSpot[i];
			}
		}

		return closest;
	}

	int which = RANDOM_LONG( 0, collector.m_count - 1 );
	return collector.m_hidingSpot[which];
}



const Vector *FindRandomHidingSpot( CBaseEntity *me, Place place, bool isSniper )
{
	if ( isSniper )
	{
		CollectHidingSpotsFunctor collector( me, NULL, -1.0f, HidingSpot::IDEAL_SNIPER_SPOT, place );
		ForAllAreas( collector );

		if ( collector.m_count )
		{
			int which = RANDOM_LONG( 0, collector.m_count - 1 );
			return collector.m_hidingSpot[which];
		}
		else
		{
			CollectHidingSpotsFunctor collector( me, NULL, -1.0f, HidingSpot::GOOD_SNIPER_SPOT, place );
			ForAllAreas( collector );

			if ( collector.m_count )
			{
				int which = RANDOM_LONG( 0, collector.m_count - 1 );
				return collector.m_hidingSpot[which];
			}

		}
	}

	CollectHidingSpotsFunctor collector( me, NULL, -1.0f, HidingSpot::IN_COVER, place );
	ForAllAreas( collector );

	if ( collector.m_count == 0 )
		return NULL;

	int which = RANDOM_LONG( 0, collector.m_count - 1 );
	return collector.m_hidingSpot[which];
}





bool IsCrossingLineOfFire( const Vector &start, const Vector &finish, CBaseEntity *ignore, int ignoreTeam )
{
	for ( int p = 1; p <= gpGlobals->maxClients; ++p )
	{
		CBasePlayer *player = static_cast< CBasePlayer * >( UTIL_PlayerByIndex( p ) );

		if ( !IsEntityValid( player ) )
			continue;

		if ( player == ignore )
			continue;

		if ( !player->IsAlive() )
			continue;

		if ( ignoreTeam && player->m_iTeam == ignoreTeam )
			continue;

		UTIL_MakeVectors( player->pev->v_angle + player->pev->punchangle );

		const float longRange = 5000.0f;
		Vector playerTarget   = player->pev->origin + longRange * gpGlobals->v_forward;

		Vector result;
		if ( IsIntersecting2D( start, finish, player->pev->origin, playerTarget, &result ) )
		{
			float loZ, hiZ;

			if ( start.z < finish.z )
			{
				loZ = start.z;
				hiZ = finish.z;
			}
			else
			{
				loZ = finish.z;
				hiZ = start.z;
			}

			if ( result.z >= loZ && result.z <= hiZ + HumanHeight )
				return true;
		}
	}

	return false;
}





const Vector *FindNearbyRetreatSpot( CBaseEntity *me, const Vector *start, CNavArea *startArea, float maxRange, int avoidTeam, bool useCrouchAreas )
{
	if ( startArea == NULL )
		return NULL;

	CollectHidingSpotsFunctor collector( me, start, maxRange, HidingSpot::IN_COVER, UNDEFINED_PLACE, useCrouchAreas );
	SearchSurroundingAreas( startArea, start, collector, maxRange );

	if ( collector.m_count == 0 )
		return NULL;

	for ( int i = 0; i < collector.m_count; ++i )
	{
		if ( IsCrossingLineOfFire( *start, *collector.m_hidingSpot[i], me ) )
		{
			collector.RemoveSpot( i );

			--i;

			continue;
		}

		if ( avoidTeam )
		{
			float range;
			if ( UTIL_GetClosestPlayer( collector.m_hidingSpot[i], avoidTeam, &range ) )
			{
				const float dangerRange = 150.0f;
				if ( range < dangerRange )
				{
					collector.RemoveSpot( i );

					--i;

					continue;
				}
			}
		}
	}

	if ( collector.m_count <= 0 )
		return NULL;

	int which = RANDOM_LONG( 0, collector.m_count - 1 );
	return collector.m_hidingSpot[which];
}





else dist = ( *area->GetCenter() - *fromArea->GetCenter() ).Length();

float cost = dist + fromArea->GetCostSoFar();

return cost;
}
}
}
;





inline bool IsAreaVisible( const Vector *pos, const CNavArea *area )
{
	Vector corner;
	TraceResult result;

	for ( int c = 0; c < NUM_CORNERS; ++c )
	{
		corner = *area->GetCorner( (NavCornerType)c );
		corner.z += 0.75f * HumanHeight;

		UTIL_TraceLine( *pos, corner, ignore_monsters, NULL, &result );
		if ( result.flFraction == 1.0f )
		{
			return true;
		}
	}

	return false;
}





void CNavArea::ComputeApproachAreas( void )
{
	m_approachCount = 0;

	if ( cv_bot_quicksave.value > 0.0f )
		return;

	Vector eye = m_center;
	if ( GetGroundHeight( &eye, &eye.z ) == false )
		return;

	if ( GetAttributes() & NAV_CROUCH )
		eye.z += 0.9f * HalfHumanHeight;
	else
		eye.z += 0.9f * HumanHeight;

	enum
	{
		MAX_PATH_LENGTH = 256
	};
	CNavArea *path[MAX_PATH_LENGTH];

	NavAreaList::iterator iter;
	for ( iter = goodSizedAreaList.begin(); iter != goodSizedAreaList.end(); ++iter )
	{
		CNavArea *farArea = *iter;

		BlockedIDCount = 0;

		if ( IsAreaVisible( &eye, farArea ) )
			continue;

		ApproachAreaCost cost;
		if ( NavAreaBuildPath( this, farArea, NULL, cost ) == false )
			continue;

		while ( m_approachCount < MAX_APPROACH_AREAS )
		{
			int count = 0;
			CNavArea *area;
			for ( area = farArea; area; area = area->GetParent() )
				++count;

			if ( count > MAX_PATH_LENGTH )
				count = MAX_PATH_LENGTH;

			int i = count;
			for ( area = farArea; i && area; area = area->GetParent() )
				path[--i] = area;

			for ( i = 1; i < count; ++i )
			{
				if ( IsAreaVisible( &eye, path[i] ) )
					continue;

				if ( BlockedIDCount == MAX_BLOCKED_AREAS )
				{
					CONSOLE_ECHO( "Overflow computing approach areas for area #%d.\n", m_id );
					return;
				}

				int block = ( path[i] == farArea ) ? i - 1 : i;

				BlockedID[BlockedIDCount++] = path[block]->GetID();

				if ( block == 0 )
					break;

				int a;
				for ( a = 0; a < m_approachCount; ++a )
					if ( m_approach[a].here.area == path[block - 1] )
						break;

				if ( a == m_approachCount )
				{
					m_approach[m_approachCount].prev.area = ( block >= 2 ) ? path[block - 2] : NULL;

					m_approach[m_approachCount].here.area     = path[block - 1];
					m_approach[m_approachCount].prevToHereHow = path[block - 1]->GetParentHow();

					m_approach[m_approachCount].next.area     = path[block];
					m_approach[m_approachCount].hereToNextHow = path[block]->GetParentHow();

					++m_approachCount;
				}

				break;
			}

			ApproachAreaCost cost;
			if ( NavAreaBuildPath( this, farArea, NULL, cost ) == false )
			{
				break;
			}
		}
	}
}




CNavAreaGrid TheNavAreaGrid;
