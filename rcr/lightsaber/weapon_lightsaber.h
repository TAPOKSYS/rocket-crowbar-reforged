#ifndef WEAPON_LIGHTSABER_H
#define WEAPON_LIGHTSABER_H

#include "rcr/lightsaber/weapon_lightsaber_anim.h"

#define SABER_SWING_VICTIMS 8

class CLightsaber : public CBasePlayerWeapon
{
  public:
	void Spawn( void );
	void Precache( void );
	int iItemSlot( void ) { return 1; }
	int GetItemInfo( ItemInfo *p );
	BOOL Deploy( void );
	void Holster( int skiplocal = 0 );
	void ItemPostFrame( void );
	virtual BOOL UseDecrement( void ) { return FALSE; }

	float m_flChargeStart;

  private:
	void Cut( float flDamage, BOOL bPierce, BOOL bGib, const char *pszKillName );
	BOOL Sweep( void );
	BOOL WasHit( CBaseEntity *pEntity );
	void Touch( CBaseEntity *pHit, const Vector &vecAt );

	float m_flSwingEnd;
	float m_flSwingDamage;
	BOOL m_bSwingPierce, m_bSwingGib;
	const char *m_pszSwingKill;
	EHANDLE m_ahSwingHit[SABER_SWING_VICTIMS];
	int m_iSwingHits;

	float m_flNextSwing;
	float m_flNextHum;
	float m_flPoseBack;
	BOOL m_bHandOut;
	int m_iSwing;
};

#endif
