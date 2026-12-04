#pragma once

#ifndef WEAPON_PYTHON_H
#define WEAPON_PYTHON_H

class CPython : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 2; }
	int GetItemInfo( ItemInfo *p );
	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL HasPowerUp( void );
	int SightBody( void );
	BOOL CanShoot( int iAmmo );
	void Shot( int iAmmo, float flRefire );
#ifndef CLIENT_DLL
	void ItemPreFrame( void );
	void Lightning( BOOL bChain );
	void ThrowBall( float flWeaken );
	void RemoveDot( void );
	EHANDLE m_hDot;
#endif
	BOOL Deploy( void );
	void Holster( int skiplocal = 0 );
	void Reload( void );
	void WeaponIdle( void );

	virtual BOOL UseDecrement( void )
	{
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}
};

#endif
