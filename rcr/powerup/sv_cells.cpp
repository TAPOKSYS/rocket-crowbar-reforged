#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "items/item_evolution.h"
#include "rcr/powerup/numbers.h"
#include "rcr/powerup/sv_cells.h"
#include <string.h>

#define CELL_MODEL      "models/rcr/energy_cell.mdl"
#define CELL_SOUND      "items/suitchargeok1.wav"
#define CELL_MAX_SPOTS  256
#define CELL_ASIDE      112.0f
#define CELL_ASIDE_MIN  80.0f
#define CELL_SIDES      8

class CEnergyCell : public CBaseEntity
{
  public:
	void Spawn( void ) override;
	void EXPORT CellTouch( CBaseEntity *pOther );
	void EXPORT ReturnThink( void );
	void Appear( void );
};

LINK_ENTITY_TO_CLASS( rcr_energy_cell, CEnergyCell );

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

static bool FloorUnder( const Vector &vecFrom, float flDepth, edict_t *pIgnore, Vector &vecFloor )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, vecFrom - Vector( 0, 0, flDepth ), ignore_monsters, pIgnore, &tr );
	if ( tr.fStartSolid || tr.flFraction >= 1.0 )
		return false;
	vecFloor = tr.vecEndPos + Vector( 0, 0, 1 );
	return true;
}

static int FindPlaces( edict_t **apSpots )
{
	int iSpots = 0;
	for ( int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities && iSpots < CELL_MAX_SPOTS; i++ )
	{
		edict_t *pEdict = INDEXENT( i );
		if ( pEdict && IsPlace( pEdict ) )
			apSpots[iSpots++] = pEdict;
	}
	return iSpots;
}

static int CellsForMap( int &iBlocks )
{
	edict_t *apSpots[CELL_MAX_SPOTS];
	int aiBlock[CELL_MAX_SPOTS][3];
	const int iSpots = FindPlaces( apSpots );
	iBlocks          = 0;
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector &v = apSpots[i]->v.origin;
		const int x     = (int)floor( v.x / POWERUP_BLOCK_SIDE );
		const int y     = (int)floor( v.y / POWERUP_BLOCK_SIDE );
		const int z     = (int)floor( v.z / POWERUP_BLOCK_HEIGHT );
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
	return max( POWERUP_CELLS_MIN, min( POWERUP_CELLS_MAX, iBlocks / POWERUP_BLOCKS_PER_CELL ) );
}

static bool ClearOfPlaces( const Vector &vecAt, edict_t **apSpots, int iSpots )
{
	for ( int i = 0; i < iSpots; i++ )
	{
		const Vector vecTo = apSpots[i]->v.origin - vecAt;
		if ( fabs( vecTo.z ) < 64 && vecTo.Length2D() < CELL_ASIDE_MIN - 1 )
			return false;
	}
	return true;
}

static bool Aside( edict_t *pPlace, edict_t **apSpots, int iSpots, Vector &vecResult )
{
	const Vector &vecPlace = pPlace->v.origin;
	const Vector vecFrom   = vecPlace + Vector( 0, 0, 16 );
	const int iFirst       = RANDOM_LONG( 0, CELL_SIDES - 1 );
	const float aflFar[]   = { CELL_ASIDE, CELL_ASIDE_MIN };
	for ( int f = 0; f < 2; f++ )
	{
		for ( int i = 0; i < CELL_SIDES; i++ )
		{
			const float flAngle = ( ( iFirst + i ) % CELL_SIDES ) * ( 2 * M_PI / CELL_SIDES );
			const Vector vecTo  = vecFrom + Vector( cos( flAngle ) * aflFar[f], sin( flAngle ) * aflFar[f], 0 );
			TraceResult tr;
			UTIL_TraceHull( vecFrom + Vector( 0, 0, 20 ), vecTo + Vector( 0, 0, 20 ), ignore_monsters, head_hull, pPlace, &tr );
			Vector vecFloor;
			if ( !tr.fStartSolid && tr.flFraction >= 1.0 && FloorUnder( vecTo, 72, pPlace, vecFloor ) &&
			     vecFloor.z > vecPlace.z - 56 && UTIL_PointContents( vecFloor ) == CONTENTS_EMPTY &&
			     ClearOfPlaces( vecFloor, apSpots, iSpots ) )
			{
				vecResult = vecFloor;
				return true;
			}
		}
	}
	return false;
}

static bool PickPlace( CEnergyCell *pCell, Vector &vecResult )
{
	edict_t *apSpots[CELL_MAX_SPOTS];
	const int iSpots = FindPlaces( apSpots );
	if ( !iSpots )
		return false;

	const int iFirst = RANDOM_LONG( 0, iSpots - 1 );
	for ( int iPass = 0; iPass < 2; iPass++ )
	{
		for ( int n = 0; n < iSpots; n++ )
		{
			const int i       = ( iFirst + n ) % iSpots;
			CBaseEntity *pTry = NULL;
			bool bApart       = true;
			while ( !iPass && ( pTry = UTIL_FindEntityByClassname( pTry, "rcr_energy_cell" ) ) != NULL )
			{
				if ( pTry != pCell && !( pTry->pev->effects & EF_NODRAW ) &&
				     ( pTry->pev->origin - apSpots[i]->v.origin ).Length() < POWERUP_CELL_APART )
					bApart = false;
			}
			if ( bApart && Aside( apSpots[i], apSpots, iSpots, vecResult ) )
				return true;
		}
	}
	return false;
}

void CEnergyCell::Spawn( void )
{
	pev->movetype = MOVETYPE_NONE;
	SET_MODEL( ENT( pev ), CELL_MODEL );
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 32 ) );
	Appear();
}

void CEnergyCell::Appear( void )
{
	Vector vecPlace;
	if ( !PickPlace( this, vecPlace ) )
	{
		ALERT( at_console, "PowerUp: no place for an energy cell\n" );
		UTIL_Remove( this );
		return;
	}
	pev->effects &= ~EF_NODRAW;
	pev->solid = SOLID_TRIGGER;
	UTIL_SetOrigin( pev, vecPlace );
	SetTouch( &CEnergyCell::CellTouch );
	SetThink( NULL );
}

void CEnergyCell::CellTouch( CBaseEntity *pOther )
{
	if ( !pOther || !pOther->IsPlayer() || !pOther->IsAlive() || ( (CBasePlayer *)pOther )->IsObserver() )
		return;
	int iEnergyAdded = 0, iArmorAdded = 0;
	if ( !PowerUp_AddEnergy( (CBasePlayer *)pOther, POWERUP_CELL_ENERGY, iEnergyAdded, iArmorAdded ) )
		return;

	UTIL_LogPrintf( "PowerUp: %s took an energy cell\n", STRING( pOther->pev->netname ) );
	EMIT_SOUND( pOther->edict(), CHAN_ITEM, CELL_SOUND, 0.8, ATTN_NORM );
	if ( iEnergyAdded && iArmorAdded )
		ClientPrint( pOther->pev, HUD_PRINTCENTER, UTIL_VarArgs( "Energy +%d, Armor +%d\n", iEnergyAdded, iArmorAdded ) );
	else if ( iArmorAdded )
		ClientPrint( pOther->pev, HUD_PRINTCENTER, UTIL_VarArgs( "Armor +%d\n", iArmorAdded ) );
	else
		ClientPrint( pOther->pev, HUD_PRINTCENTER, UTIL_VarArgs( "Energy +%d\n", iEnergyAdded ) );

	SetTouch( NULL );
	pev->solid = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	UTIL_SetOrigin( pev, pev->origin );
	SetThink( &CEnergyCell::ReturnThink );
	pev->nextthink = gpGlobals->time + POWERUP_CELL_RETURN;
}

void CEnergyCell::ReturnThink( void )
{
	Appear();
}

void PowerUpCells_Precache( void )
{
	PRECACHE_MODEL( CELL_MODEL );
	PRECACHE_SOUND( CELL_SOUND );
}

void PowerUpCells_Spawn( void )
{
	int iBlocks;
	const int iCells = CellsForMap( iBlocks );
	for ( int i = 0; i < iCells; i++ )
		CBaseEntity::Create( "rcr_energy_cell", g_vecZero, g_vecZero );
	UTIL_LogPrintf( "PowerUp: %d energy cells put on the map (%d blocks)\n", iCells, iBlocks );
}

bool PowerUpCells_HiddenFrom( edict_t *pEntity, edict_t *pHost )
{
	if ( !FClassnameIs( &pEntity->v, "rcr_energy_cell" ) )
		return false;
	CBaseEntity *pPlayer = CBaseEntity::Instance( pHost );
	return !pPlayer || !pPlayer->IsPlayer();
}
