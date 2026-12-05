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
#include "ai/soundent.h"
#include "ai/basemonster.h"
#include "gameplay/gamerules.h"
#include "core/game.h"
#include "core/player_network.h"

extern DLL_GLOBAL ULONG g_ulModelIndexPlayer;




































































#define GEIGERDELAY 0.25

void CBasePlayer ::UpdateGeigerCounter( void )
{
	BYTE range;

	if ( gpGlobals->time < m_flgeigerDelay )
		return;

	m_flgeigerDelay = gpGlobals->time + GEIGERDELAY;


	range = (BYTE)( m_flgeigerRange / 4 );

	if ( range != m_igeigerRangePrev )
	{
		m_igeigerRangePrev = range;

		MESSAGE_BEGIN( MSG_ONE, gmsgGeigerRange, NULL, pev );
		WRITE_BYTE( range );
		MESSAGE_END();
	}

	if ( !RANDOM_LONG( 0, 3 ) )
		m_flgeigerRange = 1000;
}








#define SUITUPDATETIME 3.5
#define SUITFIRSTUPDATETIME 0.1

void CBasePlayer::CheckSuitUpdate()
{
	int i;
	int isentence = 0;
	int isearch   = m_iSuitPlayNext;

	if ( !( pev->weapons & ( 1 << WEAPON_SUIT ) ) )
		return;

	UpdateGeigerCounter();

	if ( g_pGameRules->IsMultiplayer() )
	{
		return;
	}

	if ( gpGlobals->time >= m_flSuitUpdate && m_flSuitUpdate > 0 )
	{
		for ( i = 0; i < CSUITPLAYLIST; i++ )
		{
			if ( isentence = m_rgSuitPlayList[isearch] )
				break;

			if ( ++isearch == CSUITPLAYLIST )
				isearch = 0;
		}

		if ( isentence )
		{
			m_rgSuitPlayList[isearch] = 0;
			if ( isentence > 0 )
			{

				char sentence[CBSENTENCENAME_MAX + 1];
				snprintf( sentence, sizeof( sentence ), "!%s", gszallsentencenames[isentence] );
				EMIT_SOUND_SUIT( ENT( pev ), sentence );
			}
			else
			{
				EMIT_GROUPID_SUIT( ENT( pev ), -isentence );
			}
			m_flSuitUpdate = gpGlobals->time + SUITUPDATETIME;
		}
		else
			m_flSuitUpdate = 0;
	}
}


void CBasePlayer::SetSuitUpdate( char *name, int fgroup, int iNoRepeatTime )
{
	int i;
	int isentence;
	int iempty = -1;

	if ( !( pev->weapons & ( 1 << WEAPON_SUIT ) ) )
		return;

	if ( g_pGameRules->IsMultiplayer() )
	{
		return;
	}


	if ( !name )
	{
		for ( i = 0; i < CSUITPLAYLIST; i++ )
			m_rgSuitPlayList[i] = 0;
		return;
	}
	if ( !fgroup )
	{
		isentence = SENTENCEG_Lookup( name, NULL );
		if ( isentence < 0 )
			return;
	}
	else
		isentence = -SENTENCEG_GetIndex( name );


	for ( i = 0; i < CSUITNOREPEAT; i++ )
	{
		if ( isentence == m_rgiSuitNoRepeat[i] )
		{

			if ( m_rgflSuitNoRepeatTime[i] < gpGlobals->time )
			{
				m_rgiSuitNoRepeat[i]      = 0;
				m_rgflSuitNoRepeatTime[i] = 0.0;
				iempty                    = i;
				break;
			}
			else
			{
				return;
			}
		}
		if ( !m_rgiSuitNoRepeat[i] )
			iempty = i;
	}


	if ( iNoRepeatTime )
	{
		if ( iempty < 0 )
			iempty = RANDOM_LONG( 0, CSUITNOREPEAT - 1 );
		m_rgiSuitNoRepeat[iempty]      = isentence;
		m_rgflSuitNoRepeatTime[iempty] = iNoRepeatTime + gpGlobals->time;
	}


	m_rgSuitPlayList[m_iSuitPlayNext++] = isentence;
	if ( m_iSuitPlayNext == CSUITPLAYLIST )
		m_iSuitPlayNext = 0;

	if ( m_flSuitUpdate <= gpGlobals->time )
	{
		if ( m_flSuitUpdate == 0 )
			m_flSuitUpdate = gpGlobals->time + SUITFIRSTUPDATETIME;
		else
			m_flSuitUpdate = gpGlobals->time + SUITUPDATETIME;
	}
}









void CheckPowerups( entvars_t *pev )
{
	if ( pev->health <= 0 )
		return;

	pev->modelindex = g_ulModelIndexPlayer;
}

void CBasePlayer ::UpdatePlayerSound( void )
{
	int iBodyVolume;
	int iVolume;
	CSound *pSound;

	pSound = CSoundEnt::SoundPointerForIndex( CSoundEnt ::ClientSoundIndex( edict() ) );

	if ( !pSound )
	{
		ALERT( at_console, "Client lost reserved sound!\n" );
		return;
	}

	pSound->m_iType = bits_SOUND_NONE;


	if ( FBitSet( pev->flags, FL_ONGROUND ) )
	{
		iBodyVolume = pev->velocity.Length();

		if ( iBodyVolume > 512 )
		{
			iBodyVolume = 512;
		}
	}
	else
	{
		iBodyVolume = 0;
	}

	if ( pev->button & IN_JUMP )
	{
		iBodyVolume += 100;
	}

	if ( m_iWeaponVolume > iBodyVolume )
	{
		m_iTargetVolume = m_iWeaponVolume;

		pSound->m_iType |= bits_SOUND_COMBAT;
	}
	else
	{
		m_iTargetVolume = iBodyVolume;
	}

	m_iWeaponVolume -= 250 * gpGlobals->frametime;
	if ( m_iWeaponVolume < 0 )
	{
		iVolume = 0;
	}

	iVolume = pSound->m_iVolume;

	if ( m_iTargetVolume > iVolume )
	{
		iVolume = m_iTargetVolume;
	}
	else if ( iVolume > m_iTargetVolume )
	{
		iVolume -= 250 * gpGlobals->frametime;

		if ( iVolume < m_iTargetVolume )
		{
			iVolume = 0;
		}
	}

	if ( m_fNoPlayerSound )
	{
		iVolume = 0;
	}

	if ( gpGlobals->time > m_flStopExtraSoundTime )
	{
		m_iExtraSoundTypes = 0;
	}

	if ( pSound )
	{
		pSound->m_vecOrigin = pev->origin;
		pSound->m_iType |= ( bits_SOUND_PLAYER | m_iExtraSoundTypes );
		pSound->m_iVolume = iVolume;
	}

	m_iWeaponFlash -= 256 * gpGlobals->frametime;
	if ( m_iWeaponFlash < 0 )
		m_iWeaponFlash = 0;


}

BOOL CBasePlayer ::FlashlightIsOn( void )
{
	return FBitSet( pev->effects, EF_DIMLIGHT );
}

void CBasePlayer ::FlashlightTurnOn( void )
{
	if ( !g_pGameRules->FAllowFlashlight() )
	{
		return;
	}

	if ( ( pev->weapons & ( 1 << WEAPON_SUIT ) ) )
	{
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, SOUND_FLASHLIGHT_ON, 1.0, ATTN_NORM, 0, PITCH_NORM );
		SetBits( pev->effects, EF_DIMLIGHT );
		MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
		WRITE_BYTE( 1 );
		WRITE_BYTE( m_iFlashBattery );
		MESSAGE_END();

		m_flFlashLightTime = FLASH_DRAIN_TIME + gpGlobals->time;
	}
}

void CBasePlayer ::FlashlightTurnOff( void )
{
	EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, SOUND_FLASHLIGHT_OFF, 1.0, ATTN_NORM, 0, PITCH_NORM );
	ClearBits( pev->effects, EF_DIMLIGHT );
	MESSAGE_BEGIN( MSG_ONE, gmsgFlashlight, NULL, pev );
	WRITE_BYTE( 0 );
	WRITE_BYTE( m_iFlashBattery );
	MESSAGE_END();

	m_flFlashLightTime = FLASH_CHARGE_TIME + gpGlobals->time;
}
