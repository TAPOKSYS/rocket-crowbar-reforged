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
#include "core/player.h"
#include "core/client.h"
#include "rcr/difficulty/sv_difficulty.h"
#include "rcr/testmode/sv_testmode.h"
#include "gameplay/gamerules.h"
#include "core/game.h"
#include "core/player_network.h"
#include "systems/crash_handler.h"

#if !defined( _WIN32 )
#include <ctype.h>
#endif

extern cvar_t allow_spectators;
extern int g_teamplay;

#include "voice_gamemgr.h"
extern CVoiceGameMgr g_VoiceGameMgr;

#if defined( _MSC_VER ) || defined( WIN32 )
typedef wchar_t uchar16;
typedef unsigned int uchar32;
#else
typedef unsigned short uchar16;
typedef wchar_t uchar32;
#endif

bool Q_IsValidUChar32( uchar32 uVal )
{
	return ( uVal < 0x110000u ) && ( ( uVal - 0x00D800u ) > 0x7FFu ) && ( ( uVal & 0xFFFFu ) < 0xFFFEu ) && ( ( uVal - 0x00FDD0u ) > 0x1Fu );
}

int Q_UTF8ToUChar32( const char *pUTF8_, uchar32 &uValueOut, bool &bErrorOut )
{
	const uint8 *pUTF8 = (const uint8 *)pUTF8_;

	int nBytes       = 1;
	uint32 uValue    = pUTF8[0];
	uint32 uMinValue = 0;

	if ( uValue < 0x80 )
		goto decodeFinishedNoCheck;

	if ( ( uValue - 0xC0u ) > 0x37u || ( pUTF8[1] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue    = ( uValue << 6 ) - ( 0xC0 << 6 ) + pUTF8[1] - 0x80;
	nBytes    = 2;
	uMinValue = 0x80;

	if ( !( uValue & ( 0x20 << 6 ) ) )
		goto decodeFinished;

	if ( ( pUTF8[2] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue    = ( uValue << 6 ) - ( 0x20 << 12 ) + pUTF8[2] - 0x80;
	nBytes    = 3;
	uMinValue = 0x800;

	if ( !( uValue & ( 0x10 << 12 ) ) )
		goto decodeFinishedMaybeCESU8;

	if ( ( pUTF8[3] & 0xC0 ) != 0x80 )
		goto decodeError;

	uValue    = ( uValue << 6 ) - ( 0x10 << 18 ) + pUTF8[3] - 0x80;
	nBytes    = 4;
	uMinValue = 0x10000;


decodeFinished:
	if ( uValue >= uMinValue && Q_IsValidUChar32( uValue ) )
	{
	decodeFinishedNoCheck:
		uValueOut = uValue;
		bErrorOut = false;
		return nBytes;
	}
decodeError:
	uValueOut = '?';
	bErrorOut = true;
	return nBytes;

decodeFinishedMaybeCESU8:
	if ( ( uValue - 0xD800u ) < 0x400u && pUTF8[3] == 0xED && (uint8)( pUTF8[4] - 0xB0 ) < 0x10 && ( pUTF8[5] & 0xC0 ) == 0x80 )
	{
		uValue    = 0x10000 + ( ( uValue - 0xD800u ) << 10 ) + ( (uint8)( pUTF8[4] - 0xB0 ) << 6 ) + pUTF8[5] - 0x80;
		nBytes    = 6;
		uMinValue = 0x10000;
	}
	goto decodeFinished;
}

bool Q_UnicodeValidate( const char *pUTF8 )
{
	bool bError = false;
	while ( *pUTF8 )
	{
		uchar32 uVal;
		int nCharSize = Q_UTF8ToUChar32( pUTF8, uVal, bError );
		if ( bError || nCharSize == 6 )
			return false;
		pUTF8 += nCharSize;
	}
	return true;
}

void Host_Say( edict_t *pEntity, int teamonly )
{
	CBasePlayer *client;
	int j;
	char *p;
	char text[128];
	char szTemp[256];
	const char *cpSay     = "say";
	const char *cpSayTeam = "say_team";
	const char *pcmd      = CMD_ARGV( 0 );

	if ( CMD_ARGC() == 0 )
		return;

	entvars_t *pev      = &pEntity->v;
	CBasePlayer *player = GetClassPtr( (CBasePlayer *)pev );

	if ( player->m_flNextChatTime > gpGlobals->time )
		return;

	if ( !stricmp( pcmd, cpSay ) || !stricmp( pcmd, cpSayTeam ) )
	{
		if ( CMD_ARGC() >= 2 )
		{
			p = (char *)CMD_ARGS();
		}
		else
		{
			return;
		}
	}
	else
	{
		if ( CMD_ARGC() >= 2 )
		{
			snprintf( szTemp, sizeof( szTemp ), "%s %s", (char *)pcmd, (char *)CMD_ARGS() );
		}
		else
		{
			snprintf( szTemp, sizeof( szTemp ), "%s", (char *)pcmd );
		}
		p = szTemp;
	}

	if ( *p == '"' )
	{
		p++;
		p[strlen( p ) - 1] = 0;
	}


	if ( !p || !p[0] || !Q_UnicodeValidate( p ) )
		return;

	if ( player->IsObserver() && ( teamonly ) )
		snprintf( text, sizeof( text ), "%c(SPEC) %s: ", 2, STRING( pEntity->v.netname ) );
	else if ( teamonly )
		snprintf( text, sizeof( text ), "%c(TEAM) %s: ", 2, STRING( pEntity->v.netname ) );
	else
		snprintf( text, sizeof( text ), "%c%s: ", 2, STRING( pEntity->v.netname ) );

	j = sizeof( text ) - 2 - strlen( text );
	if ( (int)strlen( p ) > j )
		p[j] = 0;

	strncat( text, p, sizeof( text ) - strlen( text ) - 1 );
	strncat( text, "\n", sizeof( text ) - strlen( text ) - 1 );

	player->m_flNextChatTime = gpGlobals->time + CHAT_INTERVAL;


	client = NULL;
	while ( ( ( client = (CBasePlayer *)UTIL_FindEntityByClassname( client, "player" ) ) != NULL ) && ( !FNullEnt( client->edict() ) ) )
	{
		if ( !client->pev )
			continue;

		if ( client->edict() == pEntity )
			continue;

		if ( !( client->IsNetClient() ) )
			continue;

		if ( g_VoiceGameMgr.PlayerHasBlockedPlayer( client, player ) )
			continue;

		if ( !player->IsObserver() && teamonly && g_pGameRules->PlayerRelationship( client, CBaseEntity::Instance( pEntity ) ) != GR_TEAMMATE )
			continue;

		if ( player->IsObserver() && teamonly )
			if ( !client->IsObserver() )
				continue;

		MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, client->pev );
		WRITE_BYTE( ENTINDEX( pEntity ) );
		WRITE_STRING( text );
		MESSAGE_END();
	}

	MESSAGE_BEGIN( MSG_ONE, gmsgSayText, NULL, &pEntity->v );
	WRITE_BYTE( ENTINDEX( pEntity ) );
	WRITE_STRING( text );
	MESSAGE_END();

	g_engfuncs.pfnServerPrint( text );

	const char *pszSayCmd = teamonly ? "say_team" : "say";

	if ( g_teamplay )
	{
		UTIL_LogPrintf( "\"%s<%i><%s><%s>\" %s \"%s\"\n",
		                STRING( pEntity->v.netname ),
		                GETPLAYERUSERID( pEntity ),
		                GETPLAYERAUTHID( pEntity ),
		                g_engfuncs.pfnInfoKeyValue( g_engfuncs.pfnGetInfoKeyBuffer( pEntity ), "model" ),
		                pszSayCmd,
		                p );
	}
	else
	{
		UTIL_LogPrintf( "\"%s<%i><%s><%i>\" %s \"%s\"\n",
		                STRING( pEntity->v.netname ),
		                GETPLAYERUSERID( pEntity ),
		                GETPLAYERAUTHID( pEntity ),
		                GETPLAYERUSERID( pEntity ),
		                pszSayCmd,
		                p );
	}
}






void ClientCommand( edict_t *pEntity )
{
	const char *pcmd = CMD_ARGV( 0 );
	const char *pstr;

	if ( !pEntity->pvPrivateData )
		return;

	entvars_t *pev       = &pEntity->v;
	CBasePlayer *pPlayer = GetClassPtr( (CBasePlayer *)pev );
	if ( !pPlayer )
		return;

	if ( TestMode_Command( pEntity ) )
		return;
	if ( Difficulty_Command( pEntity ) )
		return;

	if ( FStrEq( pcmd, "say" ) )
	{
		Host_Say( pEntity, 0 );
	}
	else if ( FStrEq( pcmd, "say_team" ) )
	{
		Host_Say( pEntity, 1 );
	}
	else if ( FStrEq( pcmd, "trace_log" ) )
	{
		char szResponse[512];
		g_CrashHandler.ExecuteCommand( CMD_ARGC(), NULL, szResponse, sizeof( szResponse ) );
		ClientPrint( pev, HUD_PRINTCONSOLE, szResponse );
	}
	else if ( FStrEq( pcmd, "fullupdate" ) )
	{
		pPlayer->ForceClientDllUpdate();
	}
	else if ( FStrEq( pcmd, "give" ) )
	{
		if ( CVAR_GET_FLOAT( "sv_cheats" ) != 0.0 )
		{
			int iszItem = ALLOC_STRING( CMD_ARGV( 1 ) );
			pPlayer->GiveNamedItem( STRING( iszItem ) );
		}
	}
	else if ( FStrEq( pcmd, "drop" ) )
	{
		pPlayer->DropPlayerItem( (char *)CMD_ARGV( 1 ) );
	}
	else if ( FStrEq( pcmd, "fov" ) )
	{
		if ( CVAR_GET_FLOAT( "sv_cheats" ) && CMD_ARGC() > 1 )
		{
			pPlayer->m_iFOV = atoi( CMD_ARGV( 1 ) );
		}
		else
		{
			CLIENT_PRINTF( pEntity, print_console, UTIL_VarArgs( "\"fov\" is \"%d\"\n", (int)pPlayer->m_iFOV ) );
		}
	}
	else if ( FStrEq( pcmd, "use" ) )
	{
		pPlayer->SelectItem( (char *)CMD_ARGV( 1 ) );
	}
	else if ( ( ( pstr = strstr( pcmd, "weapon_" ) ) != NULL ) && ( pstr == pcmd ) )
	{
		pPlayer->SelectItem( pcmd );
	}
	else if ( FStrEq( pcmd, "lastinv" ) )
	{
		pPlayer->SelectLastItem();
	}
	else if ( FStrEq( pcmd, "spectate" ) )
	{
		if ( ( pev->flags & FL_PROXY ) || allow_spectators.value )
		{
			edict_t *pentSpawnSpot = g_pGameRules->GetPlayerSpawnSpot( pPlayer );
			pPlayer->StartObserver( pev->origin, VARS( pentSpawnSpot )->angles );

			UTIL_ClientPrintAll( HUD_PRINTNOTIFY, UTIL_VarArgs( "%s switched to spectator mode\n", ( pev->netname && STRING( pev->netname )[0] != 0 ) ? STRING( pev->netname ) : "unconnected" ) );
		}
		else
		{
			ClientPrint( pev, HUD_PRINTCONSOLE, "Spectator mode is disabled.\n" );
		}
	}
	else if ( FStrEq( pcmd, "specmode" ) )
	{
		if ( pPlayer->IsObserver() )
			pPlayer->Observer_SetMode( atoi( CMD_ARGV( 1 ) ) );
	}
	else if ( FStrEq( pcmd, "closemenus" ) )
	{
	}
	else if ( FStrEq( pcmd, "follownext" ) )
	{
		if ( pPlayer->IsObserver() )
			pPlayer->Observer_FindNextPlayer( atoi( CMD_ARGV( 1 ) ) ? true : false );
	}
	else if ( g_pGameRules->ClientCommand( pPlayer, pcmd ) )
	{
	}
	else
	{
		char command[128];

		strncpy( command, pcmd, 127 );
		command[127] = '\0';
		for ( char *pAmpersand = command; pAmpersand != NULL && *pAmpersand != 0; pAmpersand++ )
		{
			if ( *pAmpersand == '%' )
				*pAmpersand = ' ';
		}

		ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, UTIL_VarArgs( "Unknown command: %s\n", command ) );
	}
}
