#ifndef WEAPON_SHOTGUN_H
#define WEAPON_SHOTGUN_H

class CShotgun : public CBasePlayerWeapon
{
  public:
#ifndef CLIENT_DLL
	int Save( CSave &save );
	int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];
#endif

	void Spawn( void );
	void Precache( void );
	int iItemSlot() { return 3; }
	int GetItemInfo( ItemInfo *p );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL Deploy();
	void Holster( int skiplocal = 0 );
	void Reload( void );
	void WeaponIdle( void );
	void ItemPostFrame( void );
	BOOL CanHolster( void );
	BOOL HasPowerUp( void );
	BOOL CanShoot( int iAmmo );
	float Spend( int iAmmo );
	void Shot( int iAnim, int iSkipLocal );
	void FireSuit( void );
	void StartCrate( void );
#ifndef CLIENT_DLL
	void LaunchSci( void );
	void LaunchRunner( void );
	void ItemPreFrame( void );
#endif
	int m_fInReload;
	float m_flNextReload;
	float m_flCrateTime;
	void StopChargeSound( void );

	virtual BOOL UseDecrement( void )
	{
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}
	float m_flCrateSound;
	float m_flCrateWeaken;
};

#endif
