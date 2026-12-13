#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include <string.h>

#define BLASTER_BLOCK_SIDE   512.0f
#define BLASTER_BLOCK_HEIGHT 256.0f
#define BLASTER_BLOCKS_EACH  8
#define BLASTER_COUNT_MIN    1
#define BLASTER_COUNT_MAX    6
#define BLASTER_MAX_SPOTS    256
#define BLASTER_ASIDE        112.0f
#define BLASTER_ASIDE_MIN    80.0f
#define BLASTER_SIDES        8
#define BLASTER_WALL_GAP     48.0f
#define BLASTER_PER_PLAYER   2
#define BLASTER_LYING_MIN    4

static bool IsPlace( edict_t *pEdict )
{
	if ( pEdict->free || !pEdict->pvPrivateData )
		return false;
	entvars_t *v = &pEdict->v;
	if ( FStringNull( v->classname ) || v->aiment || v->owner || v->movetype == MOVETYPE_FOLLOW )
		return false;
	const char *psz = STRING( v->classname );
	if ( !strcmp( psz, "info_player_deathmatch" ) )
		return true;
	return !( v->effects & EF_NODRAW ) &&
	       ( !strncmp( psz, "weapon_", 7 ) || !strncmp( psz, "ammo_", 5 ) || !strcmp( psz, "item_healthkit" ) || !strcmp( psz, "item_battery" ) );
}

static int FindPlaces( edict_t **apSpots )
{
	int iSpots = 0;
	for ( int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities && iSpots < BLASTER_MAX_SPOTS; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if ( pEdict && IsPlace( pEdict ) )
			apSpots[iSpots++] = pEdict;
	}
	return iSpots;
}

static int CountForMap( edict_t **apSpots, int iSpots, int &iBlocks )
{
	int aiBlock[BLASTER_MAX_SPOTS][3];
	iBlocks = 0;
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector &v = apSpots[i]->v.origin;
		const int x     = (int)floor( v.x / BLASTER_BLOCK_SIDE );
		const int y     = (int)floor( v.y / BLASTER_BLOCK_SIDE );
		const int z     = (int)floor( v.z / BLASTER_BLOCK_HEIGHT );
		int j           = 0;
		while ( j < iBlocks && ( aiBlock[j][0] != x || aiBlock[j][1] != y || aiBlock[j][2] != z ) )
			j++;
		if ( j == iBlocks )
		{
			aiBlock[j][0] = x;
			aiBlock[j][1] = y;
			aiBlock[j][2] = z;
			iBlocks++;
		}
	}
	return max( BLASTER_COUNT_MIN, min( BLASTER_COUNT_MAX, iBlocks / BLASTER_BLOCKS_EACH ) );
}

static bool ClearOfPlaces( const Vector &vecAt, edict_t **apSpots, int iSpots )
{
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector vecTo = apSpots[i]->v.origin - vecAt;
		if ( fabs( vecTo.z ) < 64 && vecTo.Length2D() < BLASTER_ASIDE_MIN - 1 )
			return false;
	}
	return true;
}

static bool ClearOfWalls( const Vector &vecAt, edict_t *pIgnore )
{
	const Vector vecMid = vecAt + Vector( 0, 0, 12 );
	for ( int i = 0; i < 16; i++ )
	{
		const float flAngle = i * ( 2 * M_PI / 16 );
		TraceResult tr;
		UTIL_TraceLine( vecMid, vecMid + Vector( cos( flAngle ) * BLASTER_WALL_GAP, sin( flAngle ) * BLASTER_WALL_GAP, 0 ), ignore_monsters, pIgnore, &tr );
		if ( tr.fStartSolid || tr.flFraction < 1.0 )
			return false;
	}
	return true;
}

static bool Aside( edict_t *pPlace, edict_t **apSpots, int iSpots, Vector &vecResult )
{
	const Vector &vecPlace = pPlace->v.origin;
	const Vector vecFrom   = vecPlace + Vector( 0, 0, 16 );
	const int iFirst       = RANDOM_LONG( 0, BLASTER_SIDES - 1 );
	const float aflFar[]   = { BLASTER_ASIDE, BLASTER_ASIDE_MIN };
	for ( int f = 0; f < 2; f++ )
	{
		for ( int i = 0; i < BLASTER_SIDES; i++ )
		{
			const float flAngle = ( ( iFirst + i ) % BLASTER_SIDES ) * ( 2 * M_PI / BLASTER_SIDES );
			const Vector vecTo  = vecFrom + Vector( cos( flAngle ) * aflFar[f], sin( flAngle ) * aflFar[f], 0 );
			TraceResult tr;
			UTIL_TraceHull( vecFrom + Vector( 0, 0, 20 ), vecTo + Vector( 0, 0, 20 ), ignore_monsters, head_hull, pPlace, &tr );
			if ( tr.fStartSolid || tr.flFraction < 1.0 )
				continue;
			TraceResult trFloor;
			UTIL_TraceLine( vecTo, vecTo - Vector( 0, 0, 72 ), ignore_monsters, pPlace, &trFloor );
			if ( trFloor.fStartSolid || trFloor.flFraction >= 1.0 )
				continue;
			const Vector vecFloor = trFloor.vecEndPos + Vector( 0, 0, 1 );
			if ( vecFloor.z > vecPlace.z - 56 && UTIL_PointContents( vecFloor ) == CONTENTS_EMPTY && ClearOfPlaces( vecFloor, apSpots, iSpots ) && ClearOfWalls( vecFloor, pPlace ) )
			{
				vecResult = vecFloor;
				return true;
			}
		}
	}
	return false;
}

void Blaster_PlaceOnMap( void )
{
	edict_t *apSpots[BLASTER_MAX_SPOTS];
	int iSpots = FindPlaces( apSpots ), iBlocks;
	const int iCount = CountForMap( apSpots, iSpots, iBlocks );
	int iPut         = 0;
	for ( int iTry = 0; iTry < iCount * 12 && iPut < iCount && iSpots; iTry++ )
	{
		iSpots = FindPlaces( apSpots );
		Vector vecAt;
		if ( !Aside( apSpots[RANDOM_LONG( 0, iSpots - 1 )], apSpots, iSpots, vecAt ) )
			continue;
		if ( CBaseEntity::Create( "weapon_blaster", vecAt, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), NULL ) )
			iPut++;
	}
	UTIL_LogPrintf( "blaster: %d put on the map (%d blocks)\n", iPut, iBlocks );
}

static int CountPlayers( void )
{
	int iPlayers = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if ( pEdict && !pEdict->free && pEdict->pvPrivateData && ( pEdict->v.flags & ( FL_CLIENT | FL_FAKECLIENT ) ) && !FStringNull( pEdict->v.netname ) && STRING( pEdict->v.netname )[0] )
			iPlayers++;
	}
	return iPlayers;
}

static int CountLying( void )
{
	int iLying = 0;
	for ( int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if ( !pEdict || pEdict->free || !pEdict->pvPrivateData || FStringNull( pEdict->v.classname ) )
			continue;
		if ( strcmp( STRING( pEdict->v.classname ), "weapon_blaster" ) || pEdict->v.aiment || pEdict->v.owner || pEdict->v.movetype == MOVETYPE_FOLLOW )
			continue;
		iLying++;
	}
	return iLying;
}

void Blaster_TopUp( void )
{
	static float s_flNext = 0;
	if ( gpGlobals->time < s_flNext )
		return;
	s_flNext = gpGlobals->time + 5.0f;
	const int iPlayers = max( BLASTER_LYING_MIN, CountPlayers() * BLASTER_PER_PLAYER );
	int iLying         = CountLying();
	if ( iLying >= iPlayers )
		return;
	edict_t *apSpots[BLASTER_MAX_SPOTS];
	int iAdded = 0;
	for ( int iTry = 0; iTry < ( iPlayers - iLying ) * 12 && iLying + iAdded < iPlayers; iTry++ )
	{
		const int iSpots = FindPlaces( apSpots );
		if ( !iSpots )
			break;
		Vector vecAt;
		if ( !Aside( apSpots[RANDOM_LONG( 0, iSpots - 1 )], apSpots, iSpots, vecAt ) )
			continue;
		if ( CBaseEntity::Create( "weapon_blaster", vecAt, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), NULL ) )
			iAdded++;
	}
	if ( iAdded )
		UTIL_LogPrintf( "blaster: %d added (%d players, %d lying)\n", iAdded, iPlayers, iLying );
}
