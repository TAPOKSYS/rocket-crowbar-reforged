#ifndef WEAPON_HORNETGUN_H
#define WEAPON_HORNETGUN_H

class CHgun : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 4; }
	int GetItemInfo( ItemInfo *p );
	int AddToPlayer( CBasePlayer *pPlayer );

	void PrimaryAttack( void );
	void SecondaryAttack( void );
	BOOL Deploy( void );
	BOOL IsUseable( void );
	void Holster( int skiplocal = 0 );
	void Reload( void );
	void WeaponIdle( void );
	float m_flNextAnimTime;

	float m_flRechargeTime;

	float m_flChargeStart;
	int m_iChargeAmmo;

	int m_iSwarmLeft;
	int m_iSwarmSize;
	float m_flNextBug;

#ifndef CLIENT_DLL
	void ItemPreFrame( void );
	float Spend( int iCost );
	void NextAttacks( float flPrimary, float flSecondary );
	void RechargeAfter( float flDelay );
	void ShotEffects( void );
	void FreezeShot( float flDamage, float flThreshold, float flTime, float flStrength );
	void ReleaseCharge( BOOL bBackfire );
	void StopCharge( void );
	void NextBug( void );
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
	unsigned short m_usHornetFire;
};

#endif
