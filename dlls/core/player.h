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
#ifndef PLAYER_H
#define PLAYER_H

#include "core/cbase.h"
#include "ai/basemonster.h"
#include "pm_materials.h"

#define PLAYER_FATAL_FALL_SPEED 1024
#define PLAYER_MAX_SAFE_FALL_SPEED 580
#define DAMAGE_FOR_FALL_SPEED (float)100 / ( PLAYER_FATAL_FALL_SPEED - PLAYER_MAX_SAFE_FALL_SPEED )
#define PLAYER_MIN_BOUNCE_SPEED 200
#define PLAYER_FALL_PUNCH_THRESHHOLD (float)350

#define PFLAG_ONLADDER ( 1 << 0 )
#define PFLAG_ONSWING ( 1 << 0 )
#define PFLAG_ONTRAIN ( 1 << 1 )
#define PFLAG_ONBARNACLE ( 1 << 2 )
#define PFLAG_DUCKING ( 1 << 3 )
#define PFLAG_USING ( 1 << 4 )
#define PFLAG_OBSERVER ( 1 << 5 )

#define CSUITPLAYLIST 4

#define SUIT_GROUP TRUE
#define SUIT_SENTENCE FALSE

#define SUIT_REPEAT_OK 0
#define SUIT_NEXT_IN_30SEC 30
#define SUIT_NEXT_IN_1MIN 60
#define SUIT_NEXT_IN_5MIN 300
#define SUIT_NEXT_IN_10MIN 600
#define SUIT_NEXT_IN_30MIN 1800
#define SUIT_NEXT_IN_1HOUR 3600

#define CSUITNOREPEAT 32

#define SOUND_FLASHLIGHT_ON "items/flashlight1.wav"
#define SOUND_FLASHLIGHT_OFF "items/flashlight1.wav"

#define TEAM_NAME_LENGTH 16

typedef enum
{
	PLAYER_IDLE,
	PLAYER_WALK,
	PLAYER_JUMP,
	PLAYER_SUPERJUMP,
	PLAYER_DIE,
	PLAYER_ATTACK1,
} PLAYER_ANIM;

#define MAX_ID_RANGE 2048
#define SBAR_STRING_SIZE 128

enum sbar_data
{
	SBAR_ID_TARGETNAME = 1,
	SBAR_ID_TARGETHEALTH,
	SBAR_ID_TARGETARMOR,
	SBAR_END,
};

#define CHAT_INTERVAL 1.0f

class CBasePlayer : public CBaseMonster
{
  public:
	void Observer_FindNextPlayer( bool bReverse );
	void Observer_HandleButtons();
	void Observer_SetMode( int iMode );
	void Observer_CheckTarget();
	void Observer_CheckProperties();
	EHANDLE m_hObserverTarget;
	float m_flNextObserverInput;
	int m_iObserverWeapon;
	int m_iObserverLastMode;
	int IsObserver() { return pev->iuser1; };

	int random_seed;

	int m_iPlayerSound;
	int m_iTargetVolume;
	int m_iWeaponVolume;
	int m_iExtraSoundTypes;
	int m_iWeaponFlash;
	float m_flStopExtraSoundTime;

	float m_flFlashLightTime;
	int m_iFlashBattery;

	int m_afButtonLast;
	int m_afButtonPressed;
	int m_afButtonReleased;

	edict_t *m_pentSndLast;
	float m_flSndRoomtype;
	float m_flSndRange;

	float m_flFallVelocity;

	int m_rgItems[MAX_ITEMS];
	int m_fKnownItem;
	int m_fNewAmmo;

	unsigned int m_afPhysicsFlags;
	float m_fNextSuicideTime;

	float m_flTimeStepSound;
	float m_flTimeWeaponIdle;
	float m_flSwimTime;
	float m_flDuckTime;
	float m_flWallJumpTime;

	float m_flSuitUpdate;
	int m_rgSuitPlayList[CSUITPLAYLIST];
	int m_iSuitPlayNext;
	int m_rgiSuitNoRepeat[CSUITNOREPEAT];
	float m_rgflSuitNoRepeatTime[CSUITNOREPEAT];
	int m_lastDamageAmount;
	float m_tbdPrev;

	float m_flgeigerRange;
	float m_flgeigerDelay;
	int m_igeigerRangePrev;
	int m_iStepLeft;
	char m_szTextureName[CBTEXTURENAMEMAX];
	char m_chTextureType;

	int m_idrowndmg;
	int m_idrownrestored;

	int m_bitsHUDDamage;
	BOOL m_fInitHUD;
	BOOL m_fGameHUDInitialized;
	int m_iTrain;
	BOOL m_fWeapon;

	EHANDLE m_pTank;
	float m_fDeadTime;

	BOOL m_fNoPlayerSound;
	BOOL m_fLongJump;

	float m_tSneaking;
	int m_iUpdateTime;
	int m_iClientHealth;
	int m_iClientBattery;
	int m_iHideHUD;
	int m_iClientHideHUD;
	int m_iFOV;
	int m_iClientFOV;
	CBasePlayerItem *m_rgpPlayerItems[MAX_ITEM_TYPES];
	CBasePlayerItem *m_pActiveItem;
	CBasePlayerItem *m_pClientActiveItem;
	CBasePlayerItem *m_pLastItem;
	int m_rgAmmo[MAX_AMMO_SLOTS];
	int m_rgAmmoLast[MAX_AMMO_SLOTS];

	Vector m_vecAutoAim;
	BOOL m_fOnTarget;
	int m_iDeaths;
	float m_flRespawnTimer;
	Vector m_vecDeathAngles;

	int m_lastx, m_lasty;

	int m_nCustomSprayFrames;
	float m_flNextDecalTime;

	char m_szTeamName[TEAM_NAME_LENGTH];

	virtual void Spawn( void );
	void Pain( void );

	virtual void Jump( void );
	virtual void Duck( void );
	virtual void PreThink( void );
	virtual void PostThink( void );
	virtual Vector GetGunPosition( void );
	virtual int TakeHealth( float flHealth, int bitsDamageType );
	virtual void TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType );
	virtual int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	virtual void Killed( entvars_t *pevAttacker, int iGib );
	virtual Vector BodyTarget( const Vector &posSrc ) { return Center() + pev->view_ofs * RANDOM_FLOAT( 0.5, 1.1 ); };
	virtual void StartSneaking( void ) { m_tSneaking = gpGlobals->time - 1; }
	virtual void StopSneaking( void ) { m_tSneaking = gpGlobals->time + 30; }
	virtual BOOL IsSneaking( void ) { return m_tSneaking <= gpGlobals->time; }
	virtual BOOL IsAlive( void ) { return ( pev->deadflag == DEAD_NO ) && pev->health > 0; }
	virtual BOOL ShouldFadeOnDeath( void ) { return FALSE; }
	virtual BOOL IsPlayer( void ) { return TRUE; }

	virtual BOOL IsNetClient( void ) { return TRUE; }
	virtual const char *TeamID( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	void RenewItems( void );
	void PackDeadPlayerItems( void );
	void RemoveAllItems( BOOL removeSuit );
	BOOL SwitchWeapon( CBasePlayerItem *pWeapon );

	virtual void UpdateClientData( void );

	void SetPrefsFromUserinfo( char *infobuffer );

	static TYPEDESCRIPTION m_playerSaveData[];

	virtual int ObjectCaps( void ) { return CBaseMonster ::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	virtual void Precache( void );
	BOOL IsOnLadder( void );
	BOOL FlashlightIsOn( void );
	void FlashlightTurnOn( void );
	void FlashlightTurnOff( void );

	void UpdatePlayerSound( void );
	void DeathSound( void );

	int Classify( void );
	void SetAnimation( PLAYER_ANIM playerAnim );
	void SetWeaponAnimType( const char *szExtention );
	char m_szAnimExtention[32];

	virtual void ImpulseCommands( void );
	void CheatImpulseCommands( int iImpulse );

	void StartDeathCam( void );
	void StartObserver( Vector vecPosition, Vector vecViewAngle );

	void AddPoints( int score, BOOL bAllowNegativeScore );
	void AddPointsToTeam( int score, BOOL bAllowNegativeScore );
	BOOL AddPlayerItem( CBasePlayerItem *pItem );
	BOOL RemovePlayerItem( CBasePlayerItem *pItem );
	void DropPlayerItem( char *pszItemName );
	BOOL HasPlayerItem( CBasePlayerItem *pCheckItem );
	BOOL HasNamedPlayerItem( const char *pszItemName );
	BOOL HasPlayerItemFromID( int nID );
	BOOL HasWeapons( void );
	void SelectPrevItem( int iItem );
	void SelectNextItem( int iItem );
	void SelectLastItem( void );
	void SelectItem( const char *pstr );
	void ItemPreFrame( void );
	void ItemPostFrame( void );
	void GiveNamedItem( const char *szName );
	void EnableControl( BOOL fControl );

	int GiveAmmo( int iAmount, char *szName, int iMax );
	void SendAmmoUpdate( void );

	void WaterMove( void );
	void EXPORT PlayerDeathThink( void );
	void PlayerUse( void );

	void CheckSuitUpdate();
	void SetSuitUpdate( char *name, int fgroup, int iNoRepeat );
	void UpdateGeigerCounter( void );
	void CheckTimeBasedDamage( void );

	BOOL FBecomeProne( void );
	void BarnacleVictimBitten( entvars_t *pevBarnacle );
	void BarnacleVictimReleased( void );
	static int GetAmmoIndex( const char *psz );
	int AmmoInventory( int iAmmoIndex );
	int Illumination( void );

	void ResetAutoaim( void );
	Vector GetAutoaimVector( float flDelta );
	Vector AutoaimDeflection( Vector &vecSrc, float flDist, float flDelta );

	void ForceClientDllUpdate( void );

	void DeathMessage( entvars_t *pevKiller );

	void SetCustomDecalFrames( int nFrames );
	int GetCustomDecalFrames( void );

	void TabulateAmmo( void );

	float m_flStartCharge;
	float m_flAmmoStartCharge;
	float m_flPlayAftershock;
	float m_flNextAmmoBurn;

	void InitStatusBar( void );
	void UpdateStatusBar( void );
	int m_izSBarState[SBAR_END];
	float m_flNextSBarUpdateTime;
	float m_flStatusBarDisappearDelay;
	char m_SbarString0[SBAR_STRING_SIZE];
	char m_SbarString1[SBAR_STRING_SIZE];

	float m_flNextChatTime;

	int m_iAutoWepSwitch;

	int GetItem( int iItemType ) const { return ( iItemType >= 0 && iItemType < MAX_ITEMS ) ? m_rgItems[iItemType] : 0; }
	void SetItem( int iItemType, int iValue ) { if ( iItemType >= 0 && iItemType < MAX_ITEMS ) m_rgItems[iItemType] = iValue; }
	int GetLegacyItem( int iItemType ) const { return GetItem( iItemType ); }
	void SetLegacyItem( int iItemType, int iValue ) { SetItem( iItemType, iValue ); }

	virtual int GetCustomItemCount( const char *pszItemName );
	virtual void AddCustomItem( const char *pszItemName, int count = 1 );
	virtual void SetCustomItemCount( const char *pszItemName, int count );
	virtual BOOL HasCustomItem( const char *pszItemName );
	virtual void ClearCustomItems( void );

	int m_iClientWpnEvo;
	BOOL m_bPowerUp;
	int m_iClientPwrUp;

	float m_flLaunched;
	BOOL m_bLaunchedAir;
	EHANDLE m_hLauncher;
	void SetLaunched( CBaseEntity *pBy )
	{
		m_flLaunched   = gpGlobals->time;
		m_bLaunchedAir = FALSE;
		m_hLauncher    = pBy;
	}
	void LaunchThink( void );

	void SetPowerUp( BOOL bOn )
	{
		m_bPowerUp       = bOn;
		pev->renderfx    = bOn ? kRenderFxGlowShell : kRenderFxNone;
		pev->rendercolor = bOn ? Vector( 255, 90, 0 ) : Vector( 0, 0, 0 );
		pev->renderamt   = bOn ? 20 : 0;
	}
};

#define TRAIN_NEW 0xc0
#define FLASH_DRAIN_TIME 1.2
#define FLASH_CHARGE_TIME 0.2

#define AUTOAIM_2DEGREES 0.0348994967025
#define AUTOAIM_5DEGREES 0.08715574274766
#define AUTOAIM_8DEGREES 0.1391731009601
#define AUTOAIM_10DEGREES 0.1736481776669

extern int gmsgHudText;
extern BOOL gInitHUD;

#endif
