#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "rcr/effects/sv_effects.h"

extern int gmsgDamage;

#define FX_REPEAT 0.5f

void Fx_Tile( CBaseEntity *pPlayer, int bits )
{
	static float s_flNext[33][5];
	if ( !pPlayer || !pPlayer->IsPlayer() || !( pPlayer->pev->flags & FL_CLIENT ) || TestMode_BlocksEffects( pPlayer ) )
		return;
	const int iPlayer = pPlayer->entindex();
	int iSlot;
	switch ( bits )
	{
	case FX_FLASH: iSlot = 0; break;
	case FX_PULL: iSlot = 1; break;
	case FX_GRIP: iSlot = 2; break;
	case FX_CRAB: iSlot = 3; break;
	default: iSlot = 4; break;
	}
	if ( iPlayer < 1 || iPlayer > 32 || gpGlobals->time < s_flNext[iPlayer][iSlot] )
		return;
	s_flNext[iPlayer][iSlot] = gpGlobals->time + FX_REPEAT;

	MESSAGE_BEGIN( MSG_ONE, gmsgDamage, NULL, pPlayer->pev );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_LONG( bits );
	WRITE_COORD( 0 );
	WRITE_COORD( 0 );
	WRITE_COORD( 0 );
	MESSAGE_END();
}

void Fx_Update( CBaseEntity *pPlayer )
{
	if ( pPlayer->pev->fuser4 > gpGlobals->time && pPlayer->IsAlive() )
		Fx_Tile( pPlayer, FX_FLASH );
}
