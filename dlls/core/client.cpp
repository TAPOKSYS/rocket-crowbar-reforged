/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/








#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/saverestore.h"
#include "items/item_evolution.h"
#include "rcr/rpg/sv_mines.h"
#include "rcr/snark/sv_snark.h"
#include "rcr/shotgun/sv_flight.h"
#include "rcr/grenade/sv_grenade.h"
#include "rcr/egon/sv_egon.h"
#include "core/player.h"
#include "rcr/satchel/sv_cult.h"
#include "gameplay/spectator.h"
#include "core/client.h"
#include "ai/soundent.h"
#include "gameplay/gamerules.h"
#include "core/game.h"
#include "customentity.h"
#include "weapons/weapon_base.h"
#include "rcr/rpg/weapon_rpg.h"
#include "weaponinfo.h"
#include "usercmd.h"
#include "netadr.h"
#include "pm_shared.h"
#include "core/client_customization.h"

#include "rcr/headshot/sv_headshot.h"
#include "rcr/version/sv_version.h"
#include "rcr/difficulty/sv_difficulty.h"
#include "rcr/testmode/sv_testmode.h"

#if !defined( _WIN32 )
#include <ctype.h>
#endif

extern DLL_GLOBAL ULONG g_ulModelIndexPlayer;
extern DLL_GLOBAL BOOL g_fGameOver;
extern DLL_GLOBAL int g_iSkillLevel;
extern DLL_GLOBAL ULONG g_ulFrameCount;

extern void CopyToBodyQue( entvars_t *pev );
extern int giPrecacheGrunt;
extern int gmsgSayText;

extern cvar_t allow_spectators;

extern int g_teamplay;

void LinkUserMessages( void );

int GetPendingCustomDecalFrames( int clientIndex )
{
	return CPlayerCustomizationBuffer::GetPendingDecalFrames( clientIndex );
}

void ClearPendingCustomDecalFrames( int clientIndex )
{
	CPlayerCustomizationBuffer::ClearPendingDecalFrames( clientIndex );
}




void set_suicide_frame( entvars_t *pev )
{
	if ( !FStrEq( STRING( pev->model ), "models/player.mdl" ) )
		return;

	pev->solid     = SOLID_NOT;
	pev->movetype  = MOVETYPE_TOSS;
	pev->deadflag  = DEAD_DEAD;
	pev->nextthink = -1;
}







BOOL ClientConnect( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] )
{
	int clientIndex = pEntity ? ENTINDEX( pEntity ) : 0;
	CPlayerCustomizationBuffer::ClearPendingDecalFrames( clientIndex );

	return g_pGameRules->ClientConnected( pEntity, pszName, pszAddress, szRejectReason );

}









void ClientDisconnect( edict_t *pEntity )
{
	Difficulty_Disconnect( pEntity );
	TestMode_Disconnect( pEntity );
	RpgMine_RemoveAll( pEntity );
	Snark_RemoveAll( pEntity );
	RlGrenade_RemoveAll( pEntity );
	RlEgon_RemoveAll( pEntity );

	if ( g_fGameOver )
		return;

	int clientIndex = pEntity ? ENTINDEX( pEntity ) : 0;
	CPlayerCustomizationBuffer::ClearPendingDecalFrames( clientIndex );

	char text[256] = "";
	if ( pEntity->v.netname )
		snprintf( text, sizeof( text ), "- %s has left the game\n", STRING( pEntity->v.netname ) );
	text[sizeof( text ) - 1] = 0;
	MESSAGE_BEGIN( MSG_ALL, gmsgSayText, NULL );
	WRITE_BYTE( ENTINDEX( pEntity ) );
	WRITE_STRING( text );
	MESSAGE_END();

	CSound *pSound;
	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt::ClientSoundIndex( pEntity ) );
	{
		if ( pSound )
		{
			pSound->Reset();
		}
	}

	pEntity->v.takedamage = DAMAGE_NO;
	pEntity->v.solid      = SOLID_NOT;
	UTIL_SetOrigin( &pEntity->v, pEntity->v.origin );

	CBasePlayer *pLeaving = (CBasePlayer *)CBaseEntity::Instance( pEntity );
	if ( pLeaving )
		pLeaving->SetPowerUp( FALSE );

	g_pGameRules->ClientDisconnected( pEntity );
}

void respawn( entvars_t *pev, BOOL fCopyCorpse )
{
	CBasePlayer *pPlayer = GetClassPtr( (CBasePlayer *)pev );
	if ( g_pGameRules && pPlayer )
	{
		g_pGameRules->PlayerRespawn( pPlayer, fCopyCorpse );
	}
	else if ( gpGlobals->coop || gpGlobals->deathmatch )
	{
		if ( fCopyCorpse )
		{
			CopyToBodyQue( pev );
		}

		if ( pPlayer )
		{
			pPlayer->Spawn();
		}
	}
	else
	{
		SERVER_COMMAND( "reload\n" );
	}
}









void ClientKill( edict_t *pEntity )
{
	entvars_t *pev = &pEntity->v;

	CBasePlayer *pl = (CBasePlayer *)CBasePlayer::Instance( pev );

	if ( pl->m_fNextSuicideTime > gpGlobals->time )
		return;

	pl->m_fNextSuicideTime = gpGlobals->time + 1;

	pev->health = 0;
	pl->Killed( pev, GIB_NEVER );

}







void ClientPutInServer( edict_t *pEntity )
{
	CBasePlayer *pPlayer;

	entvars_t *pev = &pEntity->v;

	pPlayer = GetClassPtr( (CBasePlayer *)pev );

	int clientIndex = pEntity ? ENTINDEX( pEntity ) : 0;
	CPlayerCustomizationBuffer::ApplyPendingDecalFrames( clientIndex, pPlayer );

	pPlayer->Spawn();

	pPlayer->pev->effects |= EF_NOINTERP;

	pPlayer->pev->iuser1 = 0;
	pPlayer->pev->iuser2 = 0;
}









void ClientUserInfoChanged( edict_t *pEntity, char *infobuffer )
{
	if ( !pEntity->pvPrivateData )
		return;

	if ( pEntity->v.netname && STRING( pEntity->v.netname )[0] != 0 && !FStrEq( STRING( pEntity->v.netname ), g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) ) )
	{
		char sName[256];
		char *pName = g_engfuncs.pfnInfoKeyValue( infobuffer, "name" );
		strncpy( sName, pName, sizeof( sName ) - 1 );
		sName[sizeof( sName ) - 1] = '\0';

		for ( char *pApersand = sName; pApersand != NULL && *pApersand != 0; pApersand++ )
		{
			if ( *pApersand == '%' )
				*pApersand = ' ';
		}

		g_engfuncs.pfnSetClientKeyValue( ENTINDEX( pEntity ), infobuffer, "name", sName );

		if ( gpGlobals->maxClients > 1 )
		{
			char text[256];
			snprintf( text, sizeof( text ), "* %s changed name to %s\n", STRING( pEntity->v.netname ), g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
			MESSAGE_BEGIN( MSG_ALL, gmsgSayText, NULL );
			WRITE_BYTE( ENTINDEX( pEntity ) );
			WRITE_STRING( text );
			MESSAGE_END();
		}

		if ( g_teamplay )
		{
			UTIL_LogPrintf( "\"%s<%i><%s><%s>\" changed name to \"%s\"\n",
			                STRING( pEntity->v.netname ),
			                GETPLAYERUSERID( pEntity ),
			                GETPLAYERAUTHID( pEntity ),
			                g_engfuncs.pfnInfoKeyValue( infobuffer, "model" ),
			                g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
		}
		else
		{
			UTIL_LogPrintf( "\"%s<%i><%s><%i>\" changed name to \"%s\"\n",
			                STRING( pEntity->v.netname ),
			                GETPLAYERUSERID( pEntity ),
			                GETPLAYERAUTHID( pEntity ),
			                GETPLAYERUSERID( pEntity ),
			                g_engfuncs.pfnInfoKeyValue( infobuffer, "name" ) );
		}
	}

	g_pGameRules->ClientUserInfoChanged( GetClassPtr( (CBasePlayer *)&pEntity->v ), infobuffer );
}

static int g_serveractive = 0;

void ServerDeactivate( void )
{
	if ( g_serveractive != 1 )
	{
		return;
	}

	g_serveractive = 0;
	PowerUp_ClearAttacks();
	CPlayerCustomizationBuffer::ClearAll();

	if ( g_pGameRules )
	{
		g_pGameRules->ServerDeactivate();
	}

}

void ServerActivate( edict_t *pEdictList, int edictCount, int clientMax )
{
	int i;
	CBaseEntity *pClass;

	g_serveractive = 1;
	CPlayerCustomizationBuffer::ClearAll();

	for ( i = 0; i < edictCount; i++ )
	{
		if ( pEdictList[i].free )
			continue;

		if ( i < clientMax || !pEdictList[i].pvPrivateData )
			continue;

		pClass = CBaseEntity::Instance( &pEdictList[i] );
		if ( pClass && !( pClass->pev->flags & FL_DORMANT ) )
		{
			pClass->Activate();
		}
		else
		{
			ALERT( at_console, "Can't instance %s\n", STRING( pEdictList[i].v.classname ) );
		}
	}

	EvolutionItem_SpawnOnMap();

	LinkUserMessages();
}







void PlayerPreThink( edict_t *pEntity )
{
	entvars_t *pev       = &pEntity->v;
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );

	if ( pPlayer )
		pPlayer->PreThink();
}







void PlayerPostThink( edict_t *pEntity )
{
	entvars_t *pev       = &pEntity->v;
	CBasePlayer *pPlayer = (CBasePlayer *)GET_PRIVATE( pEntity );

	if ( pPlayer )
		pPlayer->PostThink();
}

void ParmsNewLevel( void )
{
}

void ParmsChangeLevel( void )
{
	SAVERESTOREDATA *pSaveData = (SAVERESTOREDATA *)gpGlobals->pSaveData;

	if ( pSaveData )
		pSaveData->connectionCount = BuildChangeList( pSaveData->levelList, MAX_LEVEL_CONNECTIONS );
}

void StartFrame( void )
{
	if ( g_pGameRules )
		g_pGameRules->Think();

	if ( g_fGameOver )
		return;

	LaunchPass_Frame();
	PowerUp_PruneAttacks();
	Cult_Frame();
	Difficulty_Frame();
	SgFlight_Frame();

	gpGlobals->teamplay = teamplay.value;
	g_ulFrameCount++;
}

void ClientPrecache( void )
{
	Headshot_Precache();
	Version_Precache();
	PRECACHE_SOUND( "player/sprayer.wav" );


	PRECACHE_SOUND( "player/pl_fallpain2.wav" );
	PRECACHE_SOUND( "player/pl_fallpain3.wav" );

	PRECACHE_SOUND( "player/pl_step1.wav" );
	PRECACHE_SOUND( "player/pl_step2.wav" );
	PRECACHE_SOUND( "player/pl_step3.wav" );
	PRECACHE_SOUND( "player/pl_step4.wav" );

	PRECACHE_SOUND( "common/npc_step1.wav" );
	PRECACHE_SOUND( "common/npc_step2.wav" );
	PRECACHE_SOUND( "common/npc_step3.wav" );
	PRECACHE_SOUND( "common/npc_step4.wav" );

	PRECACHE_SOUND( "player/pl_metal1.wav" );
	PRECACHE_SOUND( "player/pl_metal2.wav" );
	PRECACHE_SOUND( "player/pl_metal3.wav" );
	PRECACHE_SOUND( "player/pl_metal4.wav" );

	PRECACHE_SOUND( "player/pl_dirt1.wav" );
	PRECACHE_SOUND( "player/pl_dirt2.wav" );
	PRECACHE_SOUND( "player/pl_dirt3.wav" );
	PRECACHE_SOUND( "player/pl_dirt4.wav" );

	PRECACHE_SOUND( "player/pl_duct1.wav" );
	PRECACHE_SOUND( "player/pl_duct2.wav" );
	PRECACHE_SOUND( "player/pl_duct3.wav" );
	PRECACHE_SOUND( "player/pl_duct4.wav" );

	PRECACHE_SOUND( "player/pl_grate1.wav" );
	PRECACHE_SOUND( "player/pl_grate2.wav" );
	PRECACHE_SOUND( "player/pl_grate3.wav" );
	PRECACHE_SOUND( "player/pl_grate4.wav" );

	PRECACHE_SOUND( "player/pl_slosh1.wav" );
	PRECACHE_SOUND( "player/pl_slosh2.wav" );
	PRECACHE_SOUND( "player/pl_slosh3.wav" );
	PRECACHE_SOUND( "player/pl_slosh4.wav" );

	PRECACHE_SOUND( "player/pl_tile1.wav" );
	PRECACHE_SOUND( "player/pl_tile2.wav" );
	PRECACHE_SOUND( "player/pl_tile3.wav" );
	PRECACHE_SOUND( "player/pl_tile4.wav" );
	PRECACHE_SOUND( "player/pl_tile5.wav" );

	PRECACHE_SOUND( "player/pl_swim1.wav" );
	PRECACHE_SOUND( "player/pl_swim2.wav" );
	PRECACHE_SOUND( "player/pl_swim3.wav" );
	PRECACHE_SOUND( "player/pl_swim4.wav" );

	PRECACHE_SOUND( "player/pl_ladder1.wav" );
	PRECACHE_SOUND( "player/pl_ladder2.wav" );
	PRECACHE_SOUND( "player/pl_ladder3.wav" );
	PRECACHE_SOUND( "player/pl_ladder4.wav" );

	PRECACHE_SOUND( "player/pl_wade1.wav" );
	PRECACHE_SOUND( "player/pl_wade2.wav" );
	PRECACHE_SOUND( "player/pl_wade3.wav" );
	PRECACHE_SOUND( "player/pl_wade4.wav" );

	PRECACHE_SOUND( "debris/wood1.wav" );
	PRECACHE_SOUND( "debris/wood2.wav" );
	PRECACHE_SOUND( "debris/wood3.wav" );

	PRECACHE_SOUND( "plats/train_use1.wav" );
	PRECACHE_SOUND( "plats/vehicle_ignition.wav" );

	PRECACHE_SOUND( "buttons/spark5.wav" );
	PRECACHE_SOUND( "buttons/spark6.wav" );
	PRECACHE_SOUND( "debris/glass1.wav" );
	PRECACHE_SOUND( "debris/glass2.wav" );
	PRECACHE_SOUND( "debris/glass3.wav" );

	PRECACHE_SOUND( SOUND_FLASHLIGHT_ON );
	PRECACHE_SOUND( SOUND_FLASHLIGHT_OFF );

	PRECACHE_SOUND( "common/bodysplat.wav" );

	PRECACHE_SOUND( "player/pl_pain2.wav" );
	PRECACHE_SOUND( "player/pl_pain4.wav" );
	PRECACHE_SOUND( "player/pl_pain5.wav" );
	PRECACHE_SOUND( "player/pl_pain6.wav" );
	PRECACHE_SOUND( "player/pl_pain7.wav" );

	PRECACHE_MODEL( "models/player.mdl" );


	PRECACHE_SOUND( "common/wpn_hudoff.wav" );
	PRECACHE_SOUND( "common/wpn_hudon.wav" );
	PRECACHE_SOUND( "common/wpn_moveselect.wav" );
	PRECACHE_SOUND( "common/wpn_select.wav" );
	PRECACHE_SOUND( "common/wpn_denyselect.wav" );


	PRECACHE_SOUND( "player/geiger6.wav" );
	PRECACHE_SOUND( "player/geiger5.wav" );
	PRECACHE_SOUND( "player/geiger4.wav" );
	PRECACHE_SOUND( "player/geiger3.wav" );
	PRECACHE_SOUND( "player/geiger2.wav" );
	PRECACHE_SOUND( "player/geiger1.wav" );

	if ( giPrecacheGrunt )
		UTIL_PrecacheOther( "monster_human_grunt" );
}







const char *GetGameDescription()
{
	if ( g_pGameRules )
		return g_pGameRules->GetGameDescription();
	else
		return "Rocket Crowbar Reforged";
}







void Sys_Error( const char *error_string )
{
}









void PlayerCustomization( edict_t *pEntity, customization_t *pCust )
{
	CPlayerCustomizationBuffer::HandlePlayerCustomization( pEntity, pCust );
}








int InconsistentFile( const edict_t *player, const char *filename, char *disconnect_message )
{
	if ( CVAR_GET_FLOAT( "mp_consistency" ) != 1 )
		return 0;

	snprintf( disconnect_message, 256, "Server is enforcing file consistency for %s\n", filename );

	return 1;
}
