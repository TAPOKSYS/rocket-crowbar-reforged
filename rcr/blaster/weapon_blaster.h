#pragma once

#ifndef WEAPON_BLASTER_H
#define WEAPON_BLASTER_H

class CBlaster : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 1; }
	int GetItemInfo( ItemInfo *p );
	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL HasPowerUp( void );
	BOOL CanShoot( int iAmmo );
	void Shot( int iAmmo, float flRefire, const char *pszSound );
	BOOL Deploy( void );
	void Holster( int skiplocal = 0 );
	void Reload( void );
	void WeaponIdle( void );
	void ItemPostFrame( void );
#ifndef CLIENT_DLL
	void Bolts( BOOL bFire );
	void Beam( float flWeaken, float flDamage, float flFrac );
	void Ships( void );
#endif

	virtual BOOL UseDecrement( void )
	{
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}

  private:
	BOOL m_bCharging;
	BOOL m_bReadyClick;
	float m_flChargeStart;
};

#endif
