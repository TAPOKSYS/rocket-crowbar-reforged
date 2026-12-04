#pragma once

#include "core/cbase.h"
#include "weapons/weapon_base.h"

class CMP5 : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 3; }
	int GetItemInfo( ItemInfo *p );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	int SecondaryAmmoIndex( void );
	BOOL Deploy( void );
	BOOL CanHolster( void );
	void Holster( int skiplocal = 0 );
	BOOL HasPowerUp( void );
	BOOL CanShoot( int iAmmo );
	void ExplosiveBlaster( void );
	void StartPulse( void );
#ifndef CLIENT_DLL
	void ShootBolt( const char *pszClass, float flSpeed, float flWeaken );
	void ItemPreFrame( void );
#endif
	float m_flPulseTime;
	float m_flPulseWeaken;
	void Reload( void );
	void WeaponIdle( void );
	float m_flNextAnimTime;
	int m_iShell;

	virtual BOOL UseDecrement( void )
	{
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}
};
