#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "shake.h"
#include "rcr/difficulty/sv_difficulty.h"
#include "rcr/difficulty/difficulty.h"
#include "rcr/testmode/sv_testmode.h"

extern int gmsgRcrBotW;
extern int gmsgGlkDrip;
extern int gmsgShake;

struct TestSlot
{
	int user;
	bool enabled;
	bool addedGodMode;
};

static TestSlot s_slots[33];

static TestSlot *Slot( edict_t *pEntity )
{
	const int slot = ENTINDEX( pEntity );
	return slot >= 1 && slot <= 32 ? &s_slots[slot] : nullptr;
}

static bool IsOn( edict_t *pEntity )
{
	const TestSlot *slot = Slot( pEntity );
	return slot && slot->enabled && slot->user == GETPLAYERUSERID( pEntity );
}

bool TestMode_BlocksEffects( CBaseEntity *pEntity )
{
	return pEntity && pEntity->IsPlayer() && IsOn( pEntity->edict() );
}

void TestMode_Send( edict_t *pEntity )
{
	if ( !gmsgRcrBotW )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgRcrBotW, NULL, pEntity );
	WRITE_BYTE( DIFF_CATALOG_TEST_MODE );
	WRITE_BYTE( IsOn( pEntity ) );
	MESSAGE_END();
}

void TestMode_Set( edict_t *pEntity, bool enabled )
{
	TestSlot *slot = Slot( pEntity );
	if ( !slot || !Difficulty_IsAdmin( pEntity ) )
		return;
	const bool wasOn = IsOn( pEntity );
	if ( enabled && !wasOn )
	{
		*slot = { GETPLAYERUSERID( pEntity ), true, !( pEntity->v.flags & FL_GODMODE ) };
		pEntity->v.flags |= FL_GODMODE;
		pEntity->v.flags &= ~FL_FROZEN;
		pEntity->v.fuser4 = 0;
		auto *player = static_cast<CBasePlayer *>( CBaseEntity::Instance( pEntity ) );
		if ( player && player->IsPlayer() )
		{
			player->m_bitsDamageType &= ~DMG_TIMEBASED;
			memset( player->m_rgbTimeBasedDamage, 0, sizeof( player->m_rgbTimeBasedDamage ) );
			player->LaunchThink();
			UTIL_ScreenFade( player, g_vecZero, 0, 0, 0, FFADE_IN );
		}
		if ( gmsgGlkDrip )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgGlkDrip, NULL, pEntity );
			WRITE_BYTE( 0 );
			MESSAGE_END();
		}
		if ( gmsgShake )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgShake, NULL, pEntity );
			WRITE_SHORT( 0 );
			WRITE_SHORT( 0 );
			WRITE_SHORT( 0 );
			MESSAGE_END();
		}
	}
	else if ( !enabled && wasOn )
	{
		if ( slot->addedGodMode )
			pEntity->v.flags &= ~FL_GODMODE;
		*slot = {};
	}
	TestMode_Send( pEntity );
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
	if ( CMD_ARGC() > 1 )
		TestMode_Set( pEntity, atoi( CMD_ARGV( 1 ) ) != 0 );

	ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, IsOn( pEntity ) ? "rcr_test: ON, immune to damage and effects\n" : "rcr_test: off\n" );
	return true;
}

void TestMode_Spawn( CBasePlayer *pPlayer )
{
	edict_t *pEntity = pPlayer->edict();
	if ( IsOn( pEntity ) )
	{
		Slot( pEntity )->addedGodMode = !( pPlayer->pev->flags & FL_GODMODE );
		pPlayer->pev->flags |= FL_GODMODE;
	}
}

void TestMode_Disconnect( edict_t *pEntity )
{
	if ( TestSlot *slot = Slot( pEntity ) )
		*slot = {};
}
