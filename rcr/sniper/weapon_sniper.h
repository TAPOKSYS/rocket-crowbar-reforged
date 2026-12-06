#ifndef WEAPON_SNIPER_H
#define WEAPON_SNIPER_H

class CSniper : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 2; }
	int GetItemInfo( ItemInfo *p );
	BOOL Deploy( void );
	void Holster( int skiplocal = 0 );
	void PrimaryAttack( void );
	void Reload( void );
	void WeaponIdle( void );
	void ItemPostFrame( void );
	virtual BOOL UseDecrement( void )
	{
#if defined( CLIENT_WEAPONS )
		return TRUE;
#else
		return FALSE;
#endif
	}

  private:
	BOOL Ready( void );
	void Spend( float flRefire, int iAnim );
	void Zoom( int iFov );
	void Shoot( BOOL bPierce );
	void Explode( void );

	BOOL m_bHeld;
	BOOL m_bHeldPower;
};

#endif
