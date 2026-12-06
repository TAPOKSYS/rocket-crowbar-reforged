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
#include "core/player_physics.h"
#include "weapons/weapon_spraycan.h"
#include "world/trains.h"
#include "ai/nodes.h"
#include "weapons/weapon_base.h"
#include "ai/soundent.h"
#include "ai/monsters.h"
#include "shake.h"
#include "core/decals.h"
#include "gameplay/gamerules.h"
#include "core/game.h"
#include "pm_shared.h"
#include "hltv.h"
#include "rcr/testmode/sv_testmode.h"


extern DLL_GLOBAL ULONG g_ulModelIndexPlayer;
extern DLL_GLOBAL BOOL g_fGameOver;
extern DLL_GLOBAL BOOL g_fDrawLines;
int gEvilImpulse101;
extern DLL_GLOBAL int g_iSkillLevel, gDisplayTitle;

BOOL gInitHUD = TRUE;

extern void CopyToBodyQue( entvars_t *pev );
extern void respawn( entvars_t *pev, BOOL fCopyCorpse );
extern Vector VecBModelOrigin( entvars_t *pevBModel );
extern edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer );

extern bool IsBustingGame();

extern CGraph WorldGraph;

#define TRAIN_ACTIVE 0x80
#define TRAIN_NEW 0xc0
#define TRAIN_OFF 0x00
#define TRAIN_NEUTRAL 0x01
#define TRAIN_SLOW 0x02
#define TRAIN_MEDIUM 0x03
#define TRAIN_FAST 0x04
#define TRAIN_BACK 0x05

TYPEDESCRIPTION CBasePlayer::m_playerSaveData[] =
    {
        DEFINE_FIELD( CBasePlayer, m_flFlashLightTime, FIELD_TIME ),
        DEFINE_FIELD( CBasePlayer, m_iFlashBattery, FIELD_INTEGER ),

        DEFINE_FIELD( CBasePlayer, m_afButtonLast, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_afButtonPressed, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_afButtonReleased, FIELD_INTEGER ),

        DEFINE_ARRAY( CBasePlayer, m_rgItems, FIELD_INTEGER, MAX_ITEMS ),
        DEFINE_FIELD( CBasePlayer, m_afPhysicsFlags, FIELD_INTEGER ),

        DEFINE_FIELD( CBasePlayer, m_flTimeStepSound, FIELD_TIME ),
        DEFINE_FIELD( CBasePlayer, m_flTimeWeaponIdle, FIELD_TIME ),
        DEFINE_FIELD( CBasePlayer, m_flSwimTime, FIELD_TIME ),
        DEFINE_FIELD( CBasePlayer, m_flDuckTime, FIELD_TIME ),
        DEFINE_FIELD( CBasePlayer, m_flWallJumpTime, FIELD_TIME ),

        DEFINE_FIELD( CBasePlayer, m_flSuitUpdate, FIELD_TIME ),
        DEFINE_ARRAY( CBasePlayer, m_rgSuitPlayList, FIELD_INTEGER, CSUITPLAYLIST ),
        DEFINE_FIELD( CBasePlayer, m_iSuitPlayNext, FIELD_INTEGER ),
        DEFINE_ARRAY( CBasePlayer, m_rgiSuitNoRepeat, FIELD_INTEGER, CSUITNOREPEAT ),
        DEFINE_ARRAY( CBasePlayer, m_rgflSuitNoRepeatTime, FIELD_TIME, CSUITNOREPEAT ),
        DEFINE_FIELD( CBasePlayer, m_lastDamageAmount, FIELD_INTEGER ),

        DEFINE_ARRAY( CBasePlayer, m_rgpPlayerItems, FIELD_CLASSPTR, MAX_ITEM_TYPES ),
        DEFINE_FIELD( CBasePlayer, m_pActiveItem, FIELD_CLASSPTR ),
        DEFINE_FIELD( CBasePlayer, m_pLastItem, FIELD_CLASSPTR ),

        DEFINE_ARRAY( CBasePlayer, m_rgAmmo, FIELD_INTEGER, MAX_AMMO_SLOTS ),
        DEFINE_FIELD( CBasePlayer, m_idrowndmg, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_idrownrestored, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_tSneaking, FIELD_TIME ),

        DEFINE_FIELD( CBasePlayer, m_iTrain, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_bitsHUDDamage, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_flFallVelocity, FIELD_FLOAT ),
        DEFINE_FIELD( CBasePlayer, m_iTargetVolume, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_iWeaponVolume, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_iExtraSoundTypes, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_iWeaponFlash, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_fLongJump, FIELD_BOOLEAN ),
        DEFINE_FIELD( CBasePlayer, m_fInitHUD, FIELD_BOOLEAN ),
        DEFINE_FIELD( CBasePlayer, m_tbdPrev, FIELD_TIME ),

        DEFINE_FIELD( CBasePlayer, m_pTank, FIELD_EHANDLE ),
        DEFINE_FIELD( CBasePlayer, m_iHideHUD, FIELD_INTEGER ),
        DEFINE_FIELD( CBasePlayer, m_iFOV, FIELD_INTEGER ),


};

LINK_ENTITY_TO_CLASS( player, CBasePlayer );

#include "core/player_network.h"

Vector CBasePlayer ::GetGunPosition()
{
	Vector origin;

	origin = pev->origin + pev->view_ofs;

	return origin;
}

void CBasePlayer::SetAnimation( PLAYER_ANIM playerAnim )
{
	int animDesired;
	float speed;
	char szAnim[64];

	speed = pev->velocity.Length2D();

	if ( ( pev->flags & FL_FROZEN ) && playerAnim != PLAYER_DIE )
	{
		speed      = 0;
		playerAnim = PLAYER_IDLE;
	}

	switch ( playerAnim )
	{
	case PLAYER_JUMP:
		m_IdealActivity = ACT_HOP;
		break;

	case PLAYER_SUPERJUMP:
		m_IdealActivity = ACT_LEAP;
		break;

	case PLAYER_DIE:
		m_IdealActivity = ACT_DIESIMPLE;
		m_IdealActivity = GetDeathActivity();
		break;

	case PLAYER_ATTACK1:
		switch ( m_Activity )
		{
		case ACT_HOVER:
		case ACT_SWIM:
		case ACT_HOP:
		case ACT_LEAP:
		case ACT_DIESIMPLE:
			m_IdealActivity = m_Activity;
			break;
		default:
			m_IdealActivity = ACT_RANGE_ATTACK1;
			break;
		}
		break;
	case PLAYER_IDLE:
	case PLAYER_WALK:
		if ( !FBitSet( pev->flags, FL_ONGROUND ) && ( m_Activity == ACT_HOP || m_Activity == ACT_LEAP ) )
		{
			m_IdealActivity = m_Activity;
		}
		else if ( pev->waterlevel > 1 )
		{
			if ( speed == 0 )
				m_IdealActivity = ACT_HOVER;
			else
				m_IdealActivity = ACT_SWIM;
		}
		else
		{
			m_IdealActivity = ACT_WALK;
		}
		break;
	}

	switch ( m_IdealActivity )
	{
	case ACT_HOVER:
	case ACT_LEAP:
	case ACT_SWIM:
	case ACT_HOP:
	case ACT_DIESIMPLE:
	default:
		if ( m_Activity == m_IdealActivity )
			return;
		m_Activity = m_IdealActivity;

		animDesired = LookupActivity( m_Activity );
		if ( pev->sequence == animDesired )
			return;


		pev->gaitsequence = 0;
		pev->sequence     = animDesired;
		pev->frame        = 0;
		ResetSequenceInfo();
		return;

	case ACT_RANGE_ATTACK1:
		if ( FBitSet( pev->flags, FL_DUCKING ) )
			snprintf( szAnim, sizeof( szAnim ), "crouch_shoot_%s", m_szAnimExtention );
		else
			snprintf( szAnim, sizeof( szAnim ), "ref_shoot_%s", m_szAnimExtention );
		animDesired = LookupSequence( szAnim );
		if ( animDesired == -1 )
			animDesired = 0;

		if ( pev->sequence != animDesired || !m_fSequenceLoops )
		{
			pev->frame = 0;
		}

		if ( !m_fSequenceLoops )
		{
			pev->effects |= EF_NOINTERP;
		}

		m_Activity = m_IdealActivity;

		pev->sequence = animDesired;
		ResetSequenceInfo();
		break;

	case ACT_WALK:
		if ( m_Activity != ACT_RANGE_ATTACK1 || m_fSequenceFinished )
		{
			if ( FBitSet( pev->flags, FL_DUCKING ) )
				snprintf( szAnim, sizeof( szAnim ), "crouch_aim_%s", m_szAnimExtention );
			else
				snprintf( szAnim, sizeof( szAnim ), "ref_aim_%s", m_szAnimExtention );
			animDesired = LookupSequence( szAnim );
			if ( animDesired == -1 )
				animDesired = 0;
			m_Activity = ACT_WALK;
		}
		else
		{
			animDesired = pev->sequence;
		}
	}

	if ( FBitSet( pev->flags, FL_DUCKING ) )
	{
		if ( speed == 0 )
		{
			pev->gaitsequence = LookupActivity( ACT_CROUCHIDLE );
		}
		else
		{
			pev->gaitsequence = LookupActivity( ACT_CROUCH );
		}
	}
	else if ( speed > 220 )
	{
		pev->gaitsequence = LookupActivity( ACT_RUN );
	}
	else if ( speed > 0 )
	{
		pev->gaitsequence = LookupActivity( ACT_WALK );
	}
	else
	{
		pev->gaitsequence = LookupSequence( "deep_idle" );
	}

	if ( pev->sequence == animDesired )
		return;


	pev->sequence = animDesired;
	pev->frame    = 0;
	ResetSequenceInfo();
}












#define AIRTIME 12

BOOL CBasePlayer::IsOnLadder( void )
{
	return ( pev->movetype == MOVETYPE_FLY );
}

void CBasePlayer::PlayerDeathThink( void )
{
	float flForward;

	if ( pev->deadflag >= DEAD_DYING )
	{
		if ( m_vecDeathAngles == g_vecZero && ( pev->angles.x != 0 || pev->angles.y != 0 || pev->angles.z != 0 ) )
		{
			m_vecDeathAngles = Vector( 0, pev->angles.y, 0 );
		}
		pev->angles = m_vecDeathAngles;
	}

	if ( FBitSet( pev->flags, FL_ONGROUND ) )
	{
		flForward = pev->velocity.Length() - 20;
		if ( flForward <= 0 )
			pev->velocity = g_vecZero;
		else
			pev->velocity = flForward * pev->velocity.Normalize();
	}

	if ( HasWeapons() )
	{
		PackDeadPlayerItems();
	}

	if ( pev->modelindex && ( !m_fSequenceFinished ) && ( pev->deadflag == DEAD_DYING ) )
	{
		StudioFrameAdvance();

		m_flRespawnTimer += gpGlobals->frametime;
		if ( m_flRespawnTimer < 4.0f )
			return;
	}

	if ( pev->deadflag == DEAD_DYING )
	{
		if ( m_fSequenceFinished && g_pGameRules->IsMultiplayer() && pev->movetype == MOVETYPE_NONE )
		{
			CopyToBodyQue( pev );
			pev->modelindex = 0;
		}

		pev->deadflag = DEAD_DEAD;
	}

	if ( pev->movetype != MOVETYPE_NONE && FBitSet( pev->flags, FL_ONGROUND ) )
		pev->movetype = MOVETYPE_NONE;

	StopAnimation();

	pev->effects |= EF_NOINTERP;
	pev->framerate = 0.0;

	BOOL fAnyButtonDown = ( pev->button & ~IN_SCORE );

	if ( pev->deadflag == DEAD_DEAD )
	{
		if ( fAnyButtonDown )
			return;

		if ( g_pGameRules->FPlayerCanRespawn( this ) )
		{
			m_fDeadTime   = gpGlobals->time;
			pev->deadflag = DEAD_RESPAWNABLE;
		}

		return;
	}

	if ( g_pGameRules->IsMultiplayer() && ( gpGlobals->time > ( m_fDeadTime + 6 ) ) && !( m_afPhysicsFlags & PFLAG_OBSERVER ) )
	{
		StartDeathCam();
	}

	if ( pev->iuser1 )
		return;

	if ( !fAnyButtonDown && !( g_pGameRules->IsMultiplayer() && forcerespawn.value > 0 && ( gpGlobals->time > ( m_fDeadTime + 5 ) ) ) )
		return;

	pev->button      = 0;
	m_flRespawnTimer = 0.0f;


	respawn( pev, !( m_afPhysicsFlags & PFLAG_OBSERVER ) );
	pev->nextthink = -1;
}

void CBasePlayer::StartDeathCam( void )
{
	edict_t *pSpot, *pNewSpot;
	int iRand;

	if ( pev->view_ofs == g_vecZero )
	{
		return;
	}

	pSpot = FIND_ENTITY_BY_CLASSNAME( NULL, "info_intermission" );

	if ( !FNullEnt( pSpot ) )
	{
		iRand = RANDOM_LONG( 0, 3 );

		while ( iRand > 0 )
		{
			pNewSpot = FIND_ENTITY_BY_CLASSNAME( pSpot, "info_intermission" );

			if ( pNewSpot )
			{
				pSpot = pNewSpot;
			}

			iRand--;
		}

		CopyToBodyQue( pev );

		UTIL_SetOrigin( pev, pSpot->v.origin );
		pev->angles = pev->v_angle = pSpot->v.v_angle;
	}
	else
	{
		TraceResult tr;
		CopyToBodyQue( pev );
		UTIL_TraceLine( pev->origin, pev->origin + Vector( 0, 0, 128 ), ignore_monsters, edict(), &tr );

		UTIL_SetOrigin( pev, tr.vecEndPos );
		pev->angles = pev->v_angle = UTIL_VecToAngles( tr.vecEndPos - pev->origin );
	}


	m_afPhysicsFlags |= PFLAG_OBSERVER;
	pev->view_ofs   = g_vecZero;
	pev->fixangle   = TRUE;
	pev->solid      = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	pev->movetype   = MOVETYPE_NONE;
	pev->modelindex = 0;
}

void CBasePlayer::StartObserver( Vector vecPosition, Vector vecViewAngle )
{
	SetPowerUp( FALSE );
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, pev->origin );
	WRITE_BYTE( TE_KILLPLAYERATTACHMENTS );
	WRITE_BYTE( (BYTE)entindex() );
	MESSAGE_END();

	if ( m_pActiveItem )
		m_pActiveItem->Holster();

	if ( m_pTank != NULL )
	{
		m_pTank->Use( this, this, USE_OFF, 0 );
		m_pTank = NULL;
	}

	SetSuitUpdate( NULL, FALSE, 0 );

	MESSAGE_BEGIN( MSG_ONE, gmsgCurWeapon, NULL, pev );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0XFF );
	WRITE_BYTE( 0xFF );
	MESSAGE_END();

	m_iFOV = m_iClientFOV = 0;
	pev->fov              = m_iFOV;
	MESSAGE_BEGIN( MSG_ONE, gmsgSetFOV, NULL, pev );
	WRITE_BYTE( 0 );
	MESSAGE_END();

	m_iHideHUD = ( HIDEHUD_HEALTH | HIDEHUD_WEAPONS );
	m_afPhysicsFlags |= PFLAG_OBSERVER;
	pev->effects  = EF_NODRAW;
	pev->view_ofs = g_vecZero;
	pev->angles = pev->v_angle = vecViewAngle;
	pev->fixangle              = TRUE;
	pev->solid                 = SOLID_NOT;
	pev->takedamage            = DAMAGE_NO;
	pev->movetype              = MOVETYPE_NONE;
	ClearBits( m_afPhysicsFlags, PFLAG_DUCKING );
	ClearBits( pev->flags, FL_DUCKING );
	pev->deadflag = DEAD_RESPAWNABLE;
	pev->health   = 1;

	m_fInitHUD = TRUE;

	pev->team = 0;
	MESSAGE_BEGIN( MSG_ALL, gmsgTeamInfo );
	WRITE_BYTE( ENTINDEX( edict() ) );
	WRITE_STRING( "" );
	MESSAGE_END();

	RemoveAllItems( FALSE );

	UTIL_SetOrigin( pev, vecPosition );

	m_flNextObserverInput = 0;
	Observer_SetMode( m_iObserverLastMode );
}

#define PLAYER_SEARCH_RADIUS (float)64

int CBasePlayer::Classify( void )
{
	return CLASS_PLAYER;
}

void CBasePlayer::AddPoints( int score, BOOL bAllowNegativeScore )
{
	if ( score < 0 )
	{
		if ( !bAllowNegativeScore )
		{
			if ( pev->frags < 0 )
				return;

			if ( -score > pev->frags )
			{
				score = -pev->frags;
			}
		}
	}

	pev->frags += score;

	MESSAGE_BEGIN( MSG_ALL, gmsgScoreInfo );
	WRITE_BYTE( ENTINDEX( edict() ) );
	WRITE_SHORT( pev->frags );
	WRITE_SHORT( m_iDeaths );
	WRITE_SHORT( 0 );
	WRITE_SHORT( g_pGameRules->GetTeamIndex( m_szTeamName ) + 1 );
	MESSAGE_END();
}

void CBasePlayer::AddPointsToTeam( int score, BOOL bAllowNegativeScore )
{
	int index = entindex();

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pPlayer = UTIL_PlayerByIndex( i );

		if ( pPlayer && i != index )
		{
			if ( g_pGameRules->PlayerRelationship( this, pPlayer ) == GR_TEAMMATE )
			{
				pPlayer->AddPoints( score, bAllowNegativeScore );
			}
		}
	}
}

void CBasePlayer::InitStatusBar()
{
	m_flStatusBarDisappearDelay = 0;
	m_SbarString1[0] = m_SbarString0[0] = 0;
}

void CBasePlayer::UpdateStatusBar()
{
	int newSBarState[SBAR_END];
	char sbuf0[SBAR_STRING_SIZE];
	char sbuf1[SBAR_STRING_SIZE];

	memset( newSBarState, 0, sizeof( newSBarState ) );
	strncpy( sbuf0, m_SbarString0, sizeof( sbuf0 ) - 1 );
	sbuf0[sizeof( sbuf0 ) - 1] = '\0';
	strncpy( sbuf1, m_SbarString1, sizeof( sbuf1 ) - 1 );
	sbuf1[sizeof( sbuf1 ) - 1] = '\0';

	TraceResult tr;
	UTIL_MakeVectors( pev->v_angle + pev->punchangle );
	Vector vecSrc = EyePosition();
	Vector vecEnd = vecSrc + ( gpGlobals->v_forward * MAX_ID_RANGE );
	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, edict(), &tr );

	if ( tr.flFraction != 1.0 )
	{
		if ( !FNullEnt( tr.pHit ) )
		{
			CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );

			if ( pEntity->Classify() == CLASS_PLAYER )
			{
				newSBarState[SBAR_ID_TARGETNAME] = ENTINDEX( pEntity->edict() );
				strncpy( sbuf1, "1 %p1\n2 Health: %i2%%\n3 Armor: %i3%%", sizeof( sbuf1 ) - 1 );
				sbuf1[sizeof( sbuf1 ) - 1] = '\0';

				if ( g_pGameRules->PlayerRelationship( this, pEntity ) == GR_TEAMMATE )
				{
					newSBarState[SBAR_ID_TARGETHEALTH] = 100 * ( pEntity->pev->health / pEntity->pev->max_health );
					newSBarState[SBAR_ID_TARGETARMOR]  = pEntity->pev->armorvalue;
				}

				m_flStatusBarDisappearDelay = gpGlobals->time + 1.0;
			}
		}
		else if ( m_flStatusBarDisappearDelay > gpGlobals->time )
		{
			newSBarState[SBAR_ID_TARGETNAME]   = m_izSBarState[SBAR_ID_TARGETNAME];
			newSBarState[SBAR_ID_TARGETHEALTH] = m_izSBarState[SBAR_ID_TARGETHEALTH];
			newSBarState[SBAR_ID_TARGETARMOR]  = m_izSBarState[SBAR_ID_TARGETARMOR];
		}
	}

	BOOL bForceResend = FALSE;

	if ( strcmp( sbuf0, m_SbarString0 ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusText, NULL, pev );
		WRITE_BYTE( 0 );
		WRITE_STRING( sbuf0 );
		MESSAGE_END();

		strncpy( m_SbarString0, sbuf0, sizeof( m_SbarString0 ) - 1 );
		m_SbarString0[sizeof( m_SbarString0 ) - 1] = '\0';

		bForceResend = TRUE;
	}

	if ( strcmp( sbuf1, m_SbarString1 ) )
	{
		MESSAGE_BEGIN( MSG_ONE, gmsgStatusText, NULL, pev );
		WRITE_BYTE( 1 );
		WRITE_STRING( sbuf1 );
		MESSAGE_END();

		strncpy( m_SbarString1, sbuf1, sizeof( m_SbarString1 ) - 1 );
		m_SbarString1[sizeof( m_SbarString1 ) - 1] = '\0';

		bForceResend = TRUE;
	}

	for ( int i = 1; i < SBAR_END; i++ )
	{
		if ( newSBarState[i] != m_izSBarState[i] || bForceResend )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgStatusValue, NULL, pev );
			WRITE_BYTE( i );
			WRITE_SHORT( newSBarState[i] );
			MESSAGE_END();

			m_izSBarState[i] = newSBarState[i];
		}
	}
}

#define CLIMB_SHAKE_FREQUENCY 22
#define MAX_CLIMB_SPEED 200
#define CLIMB_SPEED_DEC 15
#define CLIMB_PUNCH_X -7
#define CLIMB_PUNCH_Z 7






















































BOOL IsSpawnPointValid( CBaseEntity *pPlayer, CBaseEntity *pSpot )
{
	CBaseEntity *ent = NULL;

	if ( !pSpot->IsTriggered( pPlayer ) )
	{
		return FALSE;
	}

	while ( ( ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 128 ) ) != NULL )
	{
		if ( ent->IsPlayer() && ent != pPlayer )
			return FALSE;
	}

	return TRUE;
}

DLL_GLOBAL CBaseEntity *g_pLastSpawn;
inline int FNullEnt( CBaseEntity *ent )
{
	return ( ent == NULL ) || FNullEnt( ent->edict() );
}









edict_t *EntSelectSpawnPoint( CBaseEntity *pPlayer )
{
	CBaseEntity *pSpot;
	edict_t *player;

	int nNumRandomSpawnsToTry = 10;

	player = pPlayer->edict();

	if ( g_pGameRules->IsCoOp() )
	{
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_coop" );
		if ( !FNullEnt( pSpot ) )
			goto ReturnSpot;
		pSpot = UTIL_FindEntityByClassname( g_pLastSpawn, "info_player_start" );
		if ( !FNullEnt( pSpot ) )
			goto ReturnSpot;
	}
	else if ( g_pGameRules->IsDeathmatch() )
	{
		if ( NULL == g_pLastSpawn )
		{
			int nNumSpawnPoints = 0;
			CBaseEntity *pEnt   = UTIL_FindEntityByClassname( NULL, "info_player_deathmatch" );
			while ( NULL != pEnt )
			{
				nNumSpawnPoints++;
				pEnt = UTIL_FindEntityByClassname( pEnt, "info_player_deathmatch" );
			}
			nNumRandomSpawnsToTry = nNumSpawnPoints;
		}

		pSpot = g_pLastSpawn;
		for ( int i = RANDOM_LONG( 1, nNumRandomSpawnsToTry - 1 ); i > 0; i-- )
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
		if ( FNullEnt( pSpot ) )
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );

		CBaseEntity *pFirstSpot = pSpot;

		do
		{
			if ( pSpot )
			{
				if ( IsSpawnPointValid( pPlayer, pSpot ) )
				{
					if ( pSpot->pev->origin == Vector( 0, 0, 0 ) )
					{
						pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
						continue;
					}

					goto ReturnSpot;
				}
			}
			pSpot = UTIL_FindEntityByClassname( pSpot, "info_player_deathmatch" );
		} while ( pSpot != pFirstSpot );

		if ( !FNullEnt( pSpot ) )
		{
			CBaseEntity *ent = NULL;
			while ( ( ent = UTIL_FindEntityInSphere( ent, pSpot->pev->origin, 128 ) ) != NULL )
			{
				if ( ent->IsPlayer() && !( ent->edict() == player ) )
					ent->TakeDamage( VARS( INDEXENT( 0 ) ), VARS( INDEXENT( 0 ) ), 5000, DMG_GENERIC );
			}
			goto ReturnSpot;
		}
	}

	if ( FStringNull( gpGlobals->startspot ) || !strlen( STRING( gpGlobals->startspot ) ) )
	{
		pSpot = UTIL_FindEntityByClassname( NULL, "info_player_start" );
		if ( !FNullEnt( pSpot ) )
			goto ReturnSpot;
	}
	else
	{
		pSpot = UTIL_FindEntityByTargetname( NULL, STRING( gpGlobals->startspot ) );
		if ( !FNullEnt( pSpot ) )
			goto ReturnSpot;
	}

ReturnSpot:
	if ( FNullEnt( pSpot ) )
	{
		ALERT( at_error, "PutClientInServer: no info_player_start on level" );
		return INDEXENT( 0 );
	}

	g_pLastSpawn = pSpot;
	return pSpot->edict();
}

void CBasePlayer::Spawn( void )
{
	SetPowerUp( FALSE );
	pev->euser3 = NULL;
	pev->fuser3 = 0;
	m_flStartCharge = gpGlobals->time;

	pev->classname  = MAKE_STRING( "player" );
	pev->health     = 100;
	pev->armorvalue = 0;
	pev->takedamage = DAMAGE_AIM;
	pev->solid      = SOLID_SLIDEBOX;
	pev->movetype   = MOVETYPE_WALK;
	pev->max_health = pev->health;
	pev->flags &= FL_PROXY;
	pev->flags |= FL_CLIENT;
	TestMode_Spawn( this );
	pev->air_finished = gpGlobals->time + 12;
	pev->dmg          = 2;
	pev->effects      = 0;
	pev->deadflag     = DEAD_NO;
	m_vecDeathAngles  = g_vecZero;
	pev->dmg_take     = 0;
	pev->dmg_save     = 0;
	pev->friction     = 1.0;
	pev->gravity      = 1.0;
	m_bitsHUDDamage   = -1;
	m_bitsDamageType  = 0;
	m_afPhysicsFlags  = 0;
	m_fLongJump       = FALSE;

	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "0" );
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "hl", "1" );

	pev->fov = m_iFOV = 0;
	m_iClientFOV      = -1;

	m_flNextDecalTime = 0;

	m_flgeigerDelay = gpGlobals->time + 2.0;

	m_flTimeStepSound = 0;
	m_iStepLeft       = 0;
	m_flFieldOfView   = 0.5;

	m_bloodColor   = BLOOD_COLOR_RED;
	m_flNextAttack = UTIL_WeaponTimeBase();
	StartSneaking();

	m_iFlashBattery    = 99;
	m_flFlashLightTime = 1;

	m_flFallVelocity = 0;
	m_flLaunched     = 0;
	m_hLauncher      = NULL;
	pev->fuser4      = 0;
	pev->scale       = 0;
	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "shr", "0" );

	g_pGameRules->SetDefaultPlayerTeam( this );
	g_pGameRules->GetPlayerSpawnSpot( this );

	SET_MODEL( ENT( pev ), "models/player.mdl" );
	g_ulModelIndexPlayer = pev->modelindex;
	pev->sequence        = LookupActivity( ACT_IDLE );

	if ( FBitSet( pev->flags, FL_DUCKING ) )
		UTIL_SetSize( pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX );
	else
		UTIL_SetSize( pev, VEC_HULL_MIN, VEC_HULL_MAX );

	pev->view_ofs = VEC_VIEW;
	Precache();
	m_HackedGunPos = Vector( 0, 32, 0 );

	if ( m_iPlayerSound == SOUNDLIST_EMPTY )
	{
		ALERT( at_console, "Couldn't alloc player sound slot!\n" );
	}

	m_fNoPlayerSound = FALSE;

	m_pLastItem         = NULL;
	m_fInitHUD          = TRUE;
	m_iClientHideHUD    = -1;
	m_fWeapon           = FALSE;
	m_pClientActiveItem = NULL;
	m_iClientBattery    = -1;

	for ( int i = 0; i < MAX_AMMO_SLOTS; i++ )
	{
		m_rgAmmo[i]     = 0;
		m_rgAmmoLast[i] = 0;
	}

	m_lastx = m_lasty = 0;

	m_flNextChatTime = gpGlobals->time;

	g_pGameRules->PlayerSpawn( this );
}

void CBasePlayer ::Precache( void )
{

	if ( WorldGraph.m_fGraphPresent && !WorldGraph.m_fGraphPointersSet )
	{
		if ( !WorldGraph.FSetGraphPointers() )
		{
			ALERT( at_console, "**Graph pointers were not set!\n" );
		}
		else
		{
			ALERT( at_console, "**Graph Pointers Set!\n" );
		}
	}



	m_flgeigerRange    = 1000;
	m_igeigerRangePrev = 1000;

	m_bitsDamageType = 0;
	m_bitsHUDDamage  = -1;

	m_iClientBattery = -1;

	m_iTrain = TRAIN_NEW;

	LinkUserMessages();

	m_iUpdateTime = 5;

	if ( gInitHUD )
		m_fInitHUD = TRUE;
}

int CBasePlayer::Save( CSave &save )
{
	if ( !CBaseMonster::Save( save ) )
		return 0;

	return save.WriteFields( "PLAYER", this, m_playerSaveData, ARRAYSIZE( m_playerSaveData ) );
}

int CBasePlayer::Restore( CRestore &restore )
{
	if ( !CBaseMonster::Restore( restore ) )
		return 0;

	int status = restore.ReadFields( "PLAYER", this, m_playerSaveData, ARRAYSIZE( m_playerSaveData ) );

	SAVERESTOREDATA *pSaveData = (SAVERESTOREDATA *)gpGlobals->pSaveData;
	if ( !pSaveData->fUseLandmark )
	{
		ALERT( at_console, "No Landmark:%s\n", pSaveData->szLandmarkName );

		edict_t *pentSpawnSpot = EntSelectSpawnPoint( this );
		pev->origin            = VARS( pentSpawnSpot )->origin + Vector( 0, 0, 1 );
		pev->angles            = VARS( pentSpawnSpot )->angles;
	}
	pev->v_angle.z = 0;
	pev->angles    = pev->v_angle;

	pev->fixangle = TRUE;

	m_bloodColor = BLOOD_COLOR_RED;

	g_ulModelIndexPlayer = pev->modelindex;

	if ( FBitSet( pev->flags, FL_DUCKING ) )
	{
		UTIL_SetSize( pev, VEC_DUCK_HULL_MIN, VEC_DUCK_HULL_MAX );
	}
	else
	{
		UTIL_SetSize( pev, VEC_HULL_MIN, VEC_HULL_MAX );
	}

	g_engfuncs.pfnSetPhysicsKeyValue( edict(), "hl", "1" );

	if ( m_fLongJump )
	{
		g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "1" );
	}
	else
	{
		g_engfuncs.pfnSetPhysicsKeyValue( edict(), "slj", "0" );
	}

	RenewItems();

	TabulateAmmo();

#if defined( CLIENT_WEAPONS )
	m_flNextAttack = UTIL_WeaponTimeBase();
#endif

	return status;
}

const char *CBasePlayer::TeamID( void )
{
	if ( pev == NULL )
		return "";

	return m_szTeamName;
}

CBaseEntity *FindEntityForward( CBaseEntity *pMe )
{
	TraceResult tr;

	UTIL_MakeVectors( pMe->pev->v_angle );
	UTIL_TraceLine( pMe->pev->origin + pMe->pev->view_ofs, pMe->pev->origin + pMe->pev->view_ofs + gpGlobals->v_forward * 8192, dont_ignore_monsters, pMe->edict(), &tr );
	if ( tr.flFraction != 1.0 && !FNullEnt( tr.pHit ) )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( tr.pHit );
		return pHit;
	}
	return NULL;
}









void CBasePlayer ::ForceClientDllUpdate( void )
{
	m_iClientHealth  = -1;
	m_iClientBattery = -1;
	m_iTrain |= TRAIN_NEW;
	m_fWeapon    = FALSE;
	m_fKnownItem = FALSE;
	m_fInitHUD   = TRUE;

	UpdateClientData();
}





















void CBasePlayer ::SetPrefsFromUserinfo( char *infobuffer )
{
	const char *pszKeyVal;

	pszKeyVal = g_engfuncs.pfnInfoKeyValue( infobuffer, "cl_autowepswitch" );
	if ( FStrEq( pszKeyVal, "" ) )
	{
		m_iAutoWepSwitch = 1;
	}
	else
	{
		m_iAutoWepSwitch = atoi( pszKeyVal );
	}
}

