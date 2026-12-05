#ifndef WEAPON_BASE_H
#define WEAPON_BASE_H

#include "weapons/weapon_defs.h"
#include "weapons/weapon_damage.h"
#include "weapons/projectile_grenade.h"
#include "weapons/weapon_registry.h"

class CBasePlayer;

class CBasePlayerItem : public CBaseAnimating
{
  public:
	virtual void SetObjectCollisionBox( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	virtual int AddToPlayer( CBasePlayer *pPlayer );
	virtual int AddDuplicate( CBasePlayerItem *pItem ) { return FALSE; }
	void EXPORT DestroyItem( void );
	void EXPORT DefaultTouch( CBaseEntity *pOther );
	void EXPORT FallThink( void );
	void EXPORT Materialize( void );
	void EXPORT AttemptToMaterialize( void );
	CBaseEntity *Respawn( void );
	void FallInit( void );
	void CheckRespawn( void );
	virtual int GetItemInfo( ItemInfo *p ) { return 0; };
	virtual BOOL CanDeploy( void ) { return TRUE; };
	virtual BOOL Deploy()
	{
		return TRUE;
	};

	virtual BOOL CanHolster( void ) { return TRUE; };
	virtual void Holster( int skiplocal = 0 );
	virtual void UpdateItemInfo( void ) { return; };

	virtual void ItemPreFrame( void ) { return; }
	virtual void ItemPostFrame( void ) { return; }

	virtual void Drop( void );
	virtual void Kill( void );
	virtual void AttachToPlayer( CBasePlayer *pPlayer );

	virtual int PrimaryAmmoIndex() { return -1; };
	virtual int SecondaryAmmoIndex() { return -1; };

	virtual int UpdateClientData( CBasePlayer *pPlayer ) { return 0; }

	virtual CBasePlayerItem *GetWeaponPtr( void ) { return NULL; };

	static ItemInfo ItemInfoArray[MAX_WEAPONS];
	static AmmoInfo AmmoInfoArray[MAX_AMMO_SLOTS];

	CBasePlayer *m_pPlayer;
	CBasePlayerItem *m_pNext;
	int m_iId;

	virtual int iItemSlot( void ) { return 0; }

	int iItemPosition( void ) { return ItemInfoArray[m_iId].iPosition; }
	const char *pszAmmo1( void ) { return ItemInfoArray[m_iId].pszAmmo1; }
	int iMaxAmmo1( void ) { return ItemInfoArray[m_iId].iMaxAmmo1; }
	const char *pszAmmo2( void ) { return ItemInfoArray[m_iId].pszAmmo2; }
	int iMaxAmmo2( void ) { return ItemInfoArray[m_iId].iMaxAmmo2; }
	const char *pszName( void ) { return ItemInfoArray[m_iId].pszName; }
	int iMaxClip( void ) { return ItemInfoArray[m_iId].iMaxClip; }
	int iWeight( void ) { return ItemInfoArray[m_iId].iWeight; }
	int iFlags( void ) { return ItemInfoArray[m_iId].iFlags; }

};

class CBasePlayerWeapon : public CBasePlayerItem
{
  public:
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	virtual int AddToPlayer( CBasePlayer *pPlayer );
	virtual int AddDuplicate( CBasePlayerItem *pItem );

	virtual int ExtractAmmo( CBasePlayerWeapon *pWeapon );
	virtual int ExtractClipAmmo( CBasePlayerWeapon *pWeapon );

	virtual int AddWeapon( void )
	{
		ExtractAmmo( this );
		return TRUE;
	};

	BOOL AddPrimaryAmmo( int iCount, char *szName, int iMaxClip, int iMaxCarry );
	BOOL AddSecondaryAmmo( int iCount, char *szName, int iMaxCarry );

	virtual void UpdateItemInfo( void ) {};

	int m_iPlayEmptySound;
	int m_fFireOnEmpty;
	virtual BOOL PlayEmptySound( void );
	virtual void ResetEmptySound( void );

	virtual void SendWeaponAnim( int iAnim, int skiplocal = 1, int body = 0 );

	virtual BOOL CanDeploy( void );
	virtual BOOL IsUseable( void );
	BOOL DefaultDeploy( char *szViewModel, char *szWeaponModel, int iAnim, char *szAnimExt, int skiplocal = 0, int body = 0 );
	int DefaultReload( int iClipSize, int iAnim, float fDelay, int body = 0 );

	virtual void ItemPostFrame( void );
	virtual void PrimaryAttack( void ) { return; }
	virtual void SecondaryAttack( void ) { return; }
	virtual void Reload( void ) { return; }
	virtual void WeaponIdle( void ) { return; }
	virtual int UpdateClientData( CBasePlayer *pPlayer );
	virtual void RetireWeapon( void );
	virtual BOOL ShouldWeaponIdle( void ) { return FALSE; };
	virtual void Holster( int skiplocal = 0 );
	virtual BOOL UseDecrement( void ) { return FALSE; };

	int PrimaryAmmoIndex();
	int SecondaryAmmoIndex();

	void PrintState( void );

	virtual CBasePlayerItem *GetWeaponPtr( void ) { return (CBasePlayerItem *)this; };
	float GetNextAttackDelay( float delay );

	float m_flPumpTime;
	int m_fInSpecialReload;
	float m_flNextPrimaryAttack;
	float m_flNextSecondaryAttack;
	float m_flTimeWeaponIdle;
	int m_iPrimaryAmmoType;
	int m_iSecondaryAmmoType;
	int m_iClip;
	int m_iClientClip;
	int m_iClientWeaponState;
	int m_fInReload;

	int m_iDefaultAmmo;

	float m_flPrevPrimaryAttack;
	float m_flLastFireTime;
};

class CBasePlayerAmmo : public CBaseEntity
{
  public:
	virtual void Spawn( void );
	void EXPORT DefaultTouch( CBaseEntity *pOther );
	virtual BOOL AddAmmo( CBaseEntity *pOther ) { return TRUE; };

	CBaseEntity *Respawn( void );
	void EXPORT Materialize( void );
};

#define INITIALIZE_WORLD_WEAPON( weaponId, worldModel, defaultAmmo ) \
	do                                                               \
	{                                                                \
		Precache();                                                  \
		m_iId = ( weaponId );                                        \
		SET_MODEL( ENT( pev ), ( worldModel ) );                     \
		m_iDefaultAmmo = ( defaultAmmo );                            \
		FallInit();                                                  \
	} while ( 0 )

#include "weapons/weapon_box.h"

extern int gmsgWeapPickup;

extern DLL_GLOBAL short g_sModelIndexLaser;
extern DLL_GLOBAL const char *g_pModelNameLaser;

extern DLL_GLOBAL short g_sModelIndexLaserDot;
extern DLL_GLOBAL short g_sModelIndexFireball;
extern DLL_GLOBAL short g_sModelIndexSmoke;
extern DLL_GLOBAL short g_sModelIndexWExplosion;
extern DLL_GLOBAL short g_sModelIndexBubbles;
extern DLL_GLOBAL short g_sModelIndexBloodDrop;
extern DLL_GLOBAL short g_sModelIndexBloodSpray;

int MaxAmmoCarry( int iszName );
void EjectBrass( const Vector &vecOrigin, const Vector &vecVelocity, float rotation, int model, int soundtype );
void AddAmmoNameToAmmoRegistry( const char *szAmmoname );
void UTIL_PrecacheOtherWeapon( const char *szClassname );
void W_Precache( void );

#ifdef CLIENT_DLL
bool bIsMultiplayer( void );
void LoadVModel( char *szViewModel, CBasePlayer *m_pPlayer );
#define WEAPON_GET_MAX_AMMO( pszAmmoName, iDefaultCarry ) ( iDefaultCarry )
#else
#include "gameplay/gamerules.h"
#define WEAPON_GET_MAX_AMMO( pszAmmoName, iDefaultCarry ) ( g_pGameRules ? g_pGameRules->GetMaxAmmo( ( pszAmmoName ), ( iDefaultCarry ) ) : ( iDefaultCarry ) )
#endif

#endif
