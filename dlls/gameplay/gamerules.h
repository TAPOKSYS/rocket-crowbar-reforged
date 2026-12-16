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
#pragma once

#include "ai/activity.h"
#include "core/skill.h"

class CBaseEntity;
class CBasePlayerItem;
class CBasePlayer;
class CItem;
class CBasePlayerAmmo;
class CBaseMonster;
struct Schedule_t;

enum
{
	GR_NONE = 0,

	GR_WEAPON_RESPAWN_YES,
	GR_WEAPON_RESPAWN_NO,

	GR_AMMO_RESPAWN_YES,
	GR_AMMO_RESPAWN_NO,

	GR_ITEM_RESPAWN_YES,
	GR_ITEM_RESPAWN_NO,

	GR_PLR_DROP_GUN_ALL,
	GR_PLR_DROP_GUN_ACTIVE,
	GR_PLR_DROP_GUN_NO,

	GR_PLR_DROP_AMMO_ALL,
	GR_PLR_DROP_AMMO_ACTIVE,
	GR_PLR_DROP_AMMO_NO,
};

enum
{
	GR_NOTTEAMMATE = 0,
	GR_TEAMMATE,
	GR_ENEMY,
	GR_ALLY,
	GR_NEUTRAL,
};

class CGameRules
{
  public:
	virtual ~CGameRules() {}

	virtual void RefreshSkillData( void );
	virtual void Think( void )                            = 0;
	virtual BOOL IsAllowedToSpawn( CBaseEntity *pEntity ) = 0;
	virtual void OnEntitySpawned( CBaseEntity *pEntity ) {}

	virtual void OnStaticDecal( const Vector &origin, int decalIndex, int entityIndex, int modelIndex ) {}

	virtual BOOL FAllowFlashlight( void )                                                   = 0;
	virtual BOOL FShouldSwitchWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )      = 0;
	virtual BOOL GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon ) = 0;

	virtual BOOL IsMultiplayer( void ) = 0;
	virtual BOOL IsDeathmatch( void )  = 0;
	virtual BOOL IsTeamplay( void ) { return FALSE; };
	virtual BOOL IsCoOp( void ) = 0;
	virtual const char *GetGameDescription( void ) { return "Rocket Crowbar Reforged"; }

	virtual BOOL ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] ) = 0;
	virtual void InitHUD( CBasePlayer *pl )                                                                                 = 0;
	virtual void ClientDisconnected( edict_t *pClient )                                                                     = 0;
	virtual void UpdateGameMode( CBasePlayer *pPlayer ) {}
	virtual void ServerDeactivate( void ) {}

	virtual float FlPlayerFallDamage( CBasePlayer *pPlayer ) = 0;
	virtual BOOL FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker ) { return TRUE; };
	virtual BOOL ShouldAutoAim( CBasePlayer *pPlayer, edict_t *target ) { return TRUE; }

	virtual void PlayerSpawn( CBasePlayer *pPlayer )        = 0;
	virtual void PlayerThink( CBasePlayer *pPlayer )        = 0;
	virtual BOOL FPlayerCanRespawn( CBasePlayer *pPlayer )  = 0;
	virtual float FlPlayerSpawnTime( CBasePlayer *pPlayer ) = 0;
	virtual edict_t *GetPlayerSpawnSpot( CBasePlayer *pPlayer );
	virtual void PlayerRespawn( CBasePlayer *pPlayer, BOOL fCopyCorpse ) = 0;

	virtual BOOL AllowAutoTargetCrosshair( void ) { return TRUE; };
	virtual BOOL ClientCommand( CBasePlayer *pPlayer, const char *pcmd ) { return FALSE; };
	virtual void ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer ) {}

	virtual int IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled )                   = 0;
	virtual void PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor ) = 0;
	virtual void DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor )  = 0;
	virtual void MonsterKilled( CBaseMonster *pVictim, entvars_t *pKiller, entvars_t *pInflictor ) {}
	virtual BOOL CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual void PlayerGotWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon ) = 0;

	virtual int WeaponShouldRespawn( CBasePlayerItem *pWeapon )     = 0;
	virtual float FlWeaponRespawnTime( CBasePlayerItem *pWeapon )   = 0;
	virtual float FlWeaponTryRespawn( CBasePlayerItem *pWeapon )    = 0;
	virtual Vector VecWeaponRespawnSpot( CBasePlayerItem *pWeapon ) = 0;

	virtual BOOL CanHaveItem( CBasePlayer *pPlayer, CItem *pItem )   = 0;
	virtual void PlayerGotItem( CBasePlayer *pPlayer, CItem *pItem ) = 0;

	virtual int ItemShouldRespawn( CItem *pItem )     = 0;
	virtual float FlItemRespawnTime( CItem *pItem )   = 0;
	virtual Vector VecItemRespawnSpot( CItem *pItem ) = 0;

	virtual int GetMaxAmmo( const char *pszAmmoName, int iDefaultMaxCarry ) { return iDefaultMaxCarry; }
	virtual BOOL CanHaveAmmo( CBasePlayer *pPlayer, const char *pszAmmoName, int iMaxCarry );
	virtual void PlayerGotAmmo( CBasePlayer *pPlayer, char *szName, int iCount ) = 0;
	virtual BOOL PlayerAddAmmo( CBasePlayerAmmo *pAmmo, CBaseEntity *pOther ) { return FALSE; }

	virtual int AmmoShouldRespawn( CBasePlayerAmmo *pAmmo )     = 0;
	virtual float FlAmmoRespawnTime( CBasePlayerAmmo *pAmmo )   = 0;
	virtual Vector VecAmmoRespawnSpot( CBasePlayerAmmo *pAmmo ) = 0;

	virtual float FlHealthChargerRechargeTime( void ) = 0;
	virtual float FlHEVChargerRechargeTime( void ) { return 0; }
	virtual float FlHealthChargerCapacity( void ) { return gSkillData.healthchargerCapacity; }
	virtual float FlHEVChargerCapacity( void ) { return gSkillData.suitchargerCapacity; }
	virtual BOOL FAllowAutoSave( void ) { return !IsDeathmatch(); }
	virtual BOOL FAllowSave( void ) { return !IsDeathmatch(); }
	virtual BOOL FAllowRestore( void ) { return TRUE; }
	virtual void OnSaveDenied( void ) {}
	virtual void OnRestoreDenied( void ) {}

	virtual int DeadPlayerWeapons( CBasePlayer *pPlayer ) = 0;

	virtual int DeadPlayerAmmo( CBasePlayer *pPlayer ) = 0;

	virtual const char *GetTeamID( CBaseEntity *pEntity )                        = 0;
	virtual int PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget ) = 0;
	bool AreAllied( CBaseEntity *pPlayer, CBaseEntity *pTarget );
	virtual int GetTeamIndex( const char *pTeamName ) { return -1; }
	virtual const char *GetIndexedTeamName( int teamIndex ) { return ""; }
	virtual BOOL IsValidTeam( const char *pTeamName ) { return TRUE; }
	virtual void ChangePlayerTeam( CBasePlayer *pPlayer, const char *pTeamName, BOOL bKill, BOOL bGib ) {}
	virtual const char *SetDefaultPlayerTeam( CBasePlayer *pPlayer ) { return ""; }

	virtual BOOL PlayTextureSounds( void ) { return TRUE; }
	virtual BOOL PlayFootstepSounds( CBasePlayer *pl, float fvol ) { return TRUE; }

	virtual BOOL FAllowMonsters( void ) = 0;
	virtual float FlMonsterYawSpeed( CBaseMonster *pMonster, float flDefaultYawSpeed ) { return flDefaultYawSpeed; }
	virtual BOOL FCanMonsterDropItem( CBaseMonster *pMonster, const char *pszItemName ) { return TRUE; }
	virtual int FlMonsterScheduleInterruptMask( CBaseMonster *pMonster, Schedule_t *pSchedule, int iDefaultMask ) { return iDefaultMask; }
	virtual float FlMonsterCastSpeed( CBaseMonster *pMonster, Activity activity, float flDefaultSpeed ) { return flDefaultSpeed; }
	virtual float FlMonsterMoveSpeed( CBaseMonster *pMonster, Activity activity, float flDefaultSpeed ) { return flDefaultSpeed; }
	virtual float FlMonsterProjectileSpread( CBaseMonster *pMonster, const char *pszProjectile, float flDefaultSpread ) { return flDefaultSpread; }
	virtual float FlHornetTrackAgility( CBaseEntity *pHornet, float flDefaultWeight ) { return flDefaultWeight; }
	virtual float FlMonsterWaitTime( CBaseMonster *pMonster, float flDefaultWait ) { return flDefaultWait; }
	virtual float FlMonsterGrenadeCheckDelay( CBaseMonster *pMonster, float flDefaultDelay ) { return flDefaultDelay; }
	virtual int IMonsterProjectileBurstCount( CBaseMonster *pMonster, const char *pszProjectile, int iDefaultCount ) { return iDefaultCount; }
	virtual void OnMonsterAttackDetonation( CBaseMonster *pMonster, const char *pszAttackType, const Vector &vecOrigin ) {}
	virtual void OnMonsterProjectileImpact( CBaseEntity *pProjectile, const TraceResult &tr ) {}

	virtual BOOL FHandleNodeLinkEnt( int iNode, entvars_t *pevLinkEnt, int afCapMask, int queryType, BOOL &bOutPassable ) { return FALSE; }
	virtual void OnNodeGraphBuilt( void ) {}

	virtual BOOL FFixMeleeCorpseAttackDelay( void ) { return FALSE; }
	virtual BOOL FSilenceLoopingWeaponSoundsOnDeath( void ) { return FALSE; }
	virtual BOOL FFixShotgunReloadDesync( void ) { return FALSE; }
	virtual BOOL FFixMP5UnderwaterDebounce( void ) { return FALSE; }

	virtual void EndMultiplayerGame( void ) {}
};

extern CGameRules *InstallGameRules( void );

#include "gameplay/gamerules_factory.h"

class CHalfLifeRules : public CGameRules
{
  public:
	CHalfLifeRules( void );

	virtual void Think( void );
	virtual BOOL IsAllowedToSpawn( CBaseEntity *pEntity );
	virtual BOOL FAllowFlashlight( void ) { return TRUE; };

	virtual BOOL FShouldSwitchWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual BOOL GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon );

	virtual BOOL IsMultiplayer( void );
	virtual BOOL IsDeathmatch( void );
	virtual BOOL IsCoOp( void );

	virtual BOOL ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] );
	virtual void InitHUD( CBasePlayer *pl );
	virtual void ClientDisconnected( edict_t *pClient );

	virtual float FlPlayerFallDamage( CBasePlayer *pPlayer );

	virtual void PlayerSpawn( CBasePlayer *pPlayer );
	virtual void PlayerThink( CBasePlayer *pPlayer );
	virtual BOOL FPlayerCanRespawn( CBasePlayer *pPlayer );
	virtual float FlPlayerSpawnTime( CBasePlayer *pPlayer );
	virtual void PlayerRespawn( CBasePlayer *pPlayer, BOOL fCopyCorpse ) override;

	virtual BOOL AllowAutoTargetCrosshair( void );

	virtual int IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual void PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );
	virtual void DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );

	virtual void PlayerGotWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );

	virtual int WeaponShouldRespawn( CBasePlayerItem *pWeapon );
	virtual float FlWeaponRespawnTime( CBasePlayerItem *pWeapon );
	virtual float FlWeaponTryRespawn( CBasePlayerItem *pWeapon );
	virtual Vector VecWeaponRespawnSpot( CBasePlayerItem *pWeapon );

	virtual BOOL CanHaveItem( CBasePlayer *pPlayer, CItem *pItem );
	virtual void PlayerGotItem( CBasePlayer *pPlayer, CItem *pItem );

	virtual int ItemShouldRespawn( CItem *pItem );
	virtual float FlItemRespawnTime( CItem *pItem );
	virtual Vector VecItemRespawnSpot( CItem *pItem );

	virtual void PlayerGotAmmo( CBasePlayer *pPlayer, char *szName, int iCount );

	virtual int AmmoShouldRespawn( CBasePlayerAmmo *pAmmo );
	virtual float FlAmmoRespawnTime( CBasePlayerAmmo *pAmmo );
	virtual Vector VecAmmoRespawnSpot( CBasePlayerAmmo *pAmmo );

	virtual float FlHealthChargerRechargeTime( void );

	virtual int DeadPlayerWeapons( CBasePlayer *pPlayer );

	virtual int DeadPlayerAmmo( CBasePlayer *pPlayer );

	virtual BOOL FAllowMonsters( void );

	virtual const char *GetTeamID( CBaseEntity *pEntity ) { return ""; };
	virtual int PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget );
};

class CHalfLifeMultiplay : public CGameRules
{
  public:
	CHalfLifeMultiplay();

	virtual void Think( void );
	virtual void RefreshSkillData( void );
	virtual BOOL IsAllowedToSpawn( CBaseEntity *pEntity );
	virtual BOOL FAllowFlashlight( void );

	virtual BOOL FShouldSwitchWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual BOOL GetNextBestWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pCurrentWeapon );

	virtual BOOL IsMultiplayer( void );
	virtual BOOL IsDeathmatch( void );
	virtual BOOL IsCoOp( void );

	virtual BOOL ClientConnected( edict_t *pEntity, const char *pszName, const char *pszAddress, char szRejectReason[128] );
	virtual void InitHUD( CBasePlayer *pl );
	virtual void ClientDisconnected( edict_t *pClient );
	virtual void UpdateGameMode( CBasePlayer *pPlayer );

	virtual float FlPlayerFallDamage( CBasePlayer *pPlayer );
	virtual BOOL FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker );

	virtual void PlayerSpawn( CBasePlayer *pPlayer );
	virtual void PlayerThink( CBasePlayer *pPlayer );
	virtual BOOL FPlayerCanRespawn( CBasePlayer *pPlayer );
	virtual float FlPlayerSpawnTime( CBasePlayer *pPlayer );
	virtual edict_t *GetPlayerSpawnSpot( CBasePlayer *pPlayer );
	virtual void PlayerRespawn( CBasePlayer *pPlayer, BOOL fCopyCorpse ) override;

	virtual BOOL AllowAutoTargetCrosshair( void );
	virtual BOOL ClientCommand( CBasePlayer *pPlayer, const char *pcmd );
	virtual void ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer );

	virtual int IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual void PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );
	virtual void DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );

	virtual void PlayerGotWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual BOOL CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );

	virtual int WeaponShouldRespawn( CBasePlayerItem *pWeapon );
	virtual float FlWeaponRespawnTime( CBasePlayerItem *pWeapon );
	virtual float FlWeaponTryRespawn( CBasePlayerItem *pWeapon );
	virtual Vector VecWeaponRespawnSpot( CBasePlayerItem *pWeapon );

	virtual BOOL CanHaveItem( CBasePlayer *pPlayer, CItem *pItem );
	virtual void PlayerGotItem( CBasePlayer *pPlayer, CItem *pItem );

	virtual int ItemShouldRespawn( CItem *pItem );
	virtual float FlItemRespawnTime( CItem *pItem );
	virtual Vector VecItemRespawnSpot( CItem *pItem );

	virtual void PlayerGotAmmo( CBasePlayer *pPlayer, char *szName, int iCount );

	virtual int AmmoShouldRespawn( CBasePlayerAmmo *pAmmo );
	virtual float FlAmmoRespawnTime( CBasePlayerAmmo *pAmmo );
	virtual Vector VecAmmoRespawnSpot( CBasePlayerAmmo *pAmmo );

	virtual float FlHealthChargerRechargeTime( void );
	virtual float FlHEVChargerRechargeTime( void );

	virtual int DeadPlayerWeapons( CBasePlayer *pPlayer );

	virtual int DeadPlayerAmmo( CBasePlayer *pPlayer );

	virtual const char *GetTeamID( CBaseEntity *pEntity ) { return ""; }
	virtual int PlayerRelationship( CBaseEntity *pPlayer, CBaseEntity *pTarget );

	virtual BOOL PlayTextureSounds( void ) { return FALSE; }
	virtual BOOL PlayFootstepSounds( CBasePlayer *pl, float fvol );

	virtual BOOL FAllowMonsters( void );

	virtual void EndMultiplayerGame( void ) { GoToIntermission(); }

  protected:
	virtual void ChangeLevel( void );
	virtual void GoToIntermission( void );
	float m_flIntermissionEndTime;
	BOOL m_iEndIntermissionButtonHit;
	void SendMOTDToClient( edict_t *client );
};

class CMultiplayBusters : public CHalfLifeMultiplay
{
  public:
	CMultiplayBusters();

	virtual void Think( void );
	virtual int IPointsForKill( CBasePlayer *pAttacker, CBasePlayer *pKilled );
	virtual void PlayerKilled( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );
	virtual void DeathNotice( CBasePlayer *pVictim, entvars_t *pKiller, entvars_t *pInflictor );
	virtual int WeaponShouldRespawn( CBasePlayerItem *pWeapon );
	virtual BOOL CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual BOOL CanHaveItem( CBasePlayer *pPlayer, CItem *pItem );
	virtual void PlayerGotWeapon( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon );
	virtual void ClientUserInfoChanged( CBasePlayer *pPlayer, char *infobuffer );
	virtual void PlayerSpawn( CBasePlayer *pPlayer );

	void SetPlayerModel( CBasePlayer *pPlayer );

  protected:
	float m_flEgonBustingCheckTime = -1.0f;
	void CheckForEgons( void );
};

#define ITEM_RESPAWN_TIME 30
#define WEAPON_RESPAWN_TIME 20
#define AMMO_RESPAWN_TIME 20
#define MAX_INTERMISSION_TIME 120

extern DLL_GLOBAL CGameRules *g_pGameRules;
extern DLL_GLOBAL BOOL g_fGameOver;
extern int gmsgDeathMsg;
extern int gmsgScoreInfo;
extern int gmsgMOTD;
extern int gmsgServerName;
extern int g_teamplay;
extern float g_flIntermissionStartTime;

class CVoiceGameMgr;
extern CVoiceGameMgr g_VoiceGameMgr;

extern cvar_t mp_chattime;
extern cvar_t timeleft, fragsleft, sv_busters;
