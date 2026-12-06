#pragma once

struct cl_entity_s;
struct ref_params_s;

struct WeaponHud
{
	const char *pszWeapon;
	const char *pszViewModel;
	const char *pszViewModel2;
	int ( *pfnViewSkin )( int iPulse );
	void ( *pfnViewModel )( cl_entity_s *view, ref_params_s *pparams, int iPulse );
	void ( *pfnLoadBadge )( const char *pszDir );
	int ( *pfnBadge )( bool bPowerUp );
	const char *pszRightBadge[2];
	int hRightBadge[2];
	const char *pszAlignedBadge;
	int hAlignedBadge;
	void ( *pfnOverlay )( void );
	WeaponHud *pNext;

	static WeaponHud *&List( void )
	{
		static WeaponHud *s_pList;
		return s_pList;
	}
	WeaponHud( const char *weapon, const char *model, const char *model2, int ( *skin )( int ),
	           void ( *view )( cl_entity_s *, ref_params_s *, int ), void ( *load )( const char * ), int ( *badge )( bool ), const char *right0 = NULL, const char *right1 = NULL, const char *aligned = NULL )
	    : pszWeapon( weapon ), pszViewModel( model ), pszViewModel2( model2 ), pfnViewSkin( skin ), pfnViewModel( view ),
	      pfnLoadBadge( load ), pfnBadge( badge ), pNext( List() )
	{
		pszRightBadge[0] = right0; pszRightBadge[1] = right1;
		hRightBadge[0] = hRightBadge[1] = 0;
		pszAlignedBadge = aligned;
		hAlignedBadge = 0;
		pfnOverlay = NULL;
		List() = this;
	}
};
