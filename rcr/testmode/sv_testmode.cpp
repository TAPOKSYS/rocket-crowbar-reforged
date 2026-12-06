#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "rcr/difficulty/sv_difficulty.h"
#include "rcr/testmode/sv_testmode.h"

static int s_iUser[33];

static bool IsOn( edict_t *pEntity )
{
	const int slot = ENTINDEX( pEntity );
	return slot >= 1 && slot <= 32 && s_iUser[slot] != 0 && s_iUser[slot] == GETPLAYERUSERID( pEntity );
}

bool TestMode_Command( edict_t *pEntity )
{
	if ( !FStrEq( CMD_ARGV( 0 ), "rcr_test" ) )
		return false;

	if ( !Difficulty_IsAdmin( pEntity ) )
	{
		ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "rcr_test: only the admin may use it\n" );
		return true;
	}

	const int slot = ENTINDEX( pEntity );
	if ( CMD_ARGC() > 1 )
	{
		const bool bOn = atoi( CMD_ARGV( 1 ) ) != 0;
		s_iUser[slot]  = bOn ? GETPLAYERUSERID( pEntity ) : 0;
		if ( bOn )
			pEntity->v.flags |= FL_GODMODE;
		else
			pEntity->v.flags &= ~FL_GODMODE;
	}
	ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, IsOn( pEntity ) ? "rcr_test: ON, you stand up immortal\n" : "rcr_test: off\n" );
	return true;
}

void TestMode_Spawn( CBasePlayer *pPlayer )
{
	edict_t *pEntity = pPlayer->edict();
	if ( IsOn( pEntity ) )
		pPlayer->pev->flags |= FL_GODMODE;
}
