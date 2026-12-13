#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include <string.h>

#define SNIPER_BLOCK_SIDE   512.0f
#define SNIPER_BLOCK_HEIGHT 256.0f
#define SNIPER_BLOCKS_EACH  8
#define SNIPER_COUNT_MIN    1
#define SNIPER_COUNT_MAX    6
#define SNIPER_MAX_SPOTS    256
#define SNIPER_ASIDE        112.0f
#define SNIPER_ASIDE_MIN    80.0f
#define SNIPER_SIDES        8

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
	for ( int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities && iSpots < SNIPER_MAX_SPOTS; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if ( pEdict && IsPlace( pEdict ) )
			apSpots[iSpots++] = pEdict;
	}
	return iSpots;
}

static int CountForMap( edict_t **apSpots, int iSpots, int &iBlocks )
{
	int aiBlock[SNIPER_MAX_SPOTS][3];
	iBlocks = 0;
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector &v = apSpots[i]->v.origin;
		const int x     = (int)floor( v.x / SNIPER_BLOCK_SIDE );
		const int y     = (int)floor( v.y / SNIPER_BLOCK_SIDE );
		const int z     = (int)floor( v.z / SNIPER_BLOCK_HEIGHT );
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
	return max( SNIPER_COUNT_MIN, min( SNIPER_COUNT_MAX, iBlocks / SNIPER_BLOCKS_EACH ) );
}

static bool ClearOfPlaces( const Vector &vecAt, edict_t **apSpots, int iSpots )
{
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector vecTo = apSpots[i]->v.origin - vecAt;
		if ( fabs( vecTo.z ) < 64 && vecTo.Length2D() < SNIPER_ASIDE_MIN - 1 )
			return false;
	}
	return true;
}

static bool Aside( edict_t *pPlace, edict_t **apSpots, int iSpots, Vector &vecResult )
{
	const Vector &vecPlace = pPlace->v.origin;
	const Vector vecFrom   = vecPlace + Vector( 0, 0, 16 );
	const int iFirst       = RANDOM_LONG( 0, SNIPER_SIDES - 1 );
	const float aflFar[]   = { SNIPER_ASIDE, SNIPER_ASIDE_MIN };
	for ( int f = 0; f < 2; f++ )
	{
		for ( int i = 0; i < SNIPER_SIDES; i++ )
		{
			const float flAngle = ( ( iFirst + i ) % SNIPER_SIDES ) * ( 2 * M_PI / SNIPER_SIDES );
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
			if ( vecFloor.z > vecPlace.z - 56 && UTIL_PointContents( vecFloor ) == CONTENTS_EMPTY && ClearOfPlaces( vecFloor, apSpots, iSpots ) )
			{
				vecResult = vecFloor;
				return true;
			}
		}
	}
	return false;
}

void Sniper_PlaceOnMap( void )
{
	edict_t *apSpots[SNIPER_MAX_SPOTS];
	int iSpots = FindPlaces( apSpots ), iBlocks;
	const int iCount = CountForMap( apSpots, iSpots, iBlocks );
	int iPut         = 0;
	for ( int iTry = 0; iTry < iCount * 12 && iPut < iCount && iSpots; iTry++ )
	{
		iSpots = FindPlaces( apSpots );
		Vector vecAt;
		if ( !Aside( apSpots[RANDOM_LONG( 0, iSpots - 1 )], apSpots, iSpots, vecAt ) )
			continue;
		if ( CBaseEntity::Create( "weapon_sniper", vecAt, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), NULL ) )
		{
			iPut++;
			const float flAngle = RANDOM_FLOAT( 0, 2 * M_PI );
			Vector vecBox       = vecAt + Vector( cos( flAngle ) * 28, sin( flAngle ) * 28, 0 );
			TraceResult tr;
			UTIL_TraceLine( vecAt + Vector( 0, 0, 16 ), vecBox + Vector( 0, 0, 16 ), ignore_monsters, NULL, &tr );
			if ( tr.flFraction < 1.0 )
				vecBox = vecAt;
			CBaseEntity::Create( "ammo_sniper", vecBox, Vector( 0, RANDOM_FLOAT( 0, 360 ), 0 ), NULL );
		}
	}
	UTIL_LogPrintf( "sniper: %d put on the map (%d blocks)\n", iPut, iBlocks );
}
