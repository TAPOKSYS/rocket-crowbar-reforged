#ifndef WEAPON_GAUSS_H
#define WEAPON_GAUSS_H

class CGauss : public CBasePlayerWeapon
{
  public:
#ifndef CLIENT_DLL
	int Save( CSave &save );
	int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];
#endif

	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 4; }
	int GetItemInfo( ItemInfo *p );

	BOOL Deploy( void );
	void Holster( int skiplocal = 0 );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	void WeaponIdle( void );

	void ItemPostFrame( void );
	BOOL HasPowerUp( void );
	BOOL CanShoot( int iAmmo );
	float Weaken( int iCost );
	void Shot( int iAmmo, float flPrimary, float flSecondary );
	void StartCharge( void );
	void StopCharge( void );

	int m_iBalls;
	int m_iGlow;
	int m_iBeam;
	int m_iSoundState;
	BOOL m_fPrimaryFire;
	float m_flChainWeaken;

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
