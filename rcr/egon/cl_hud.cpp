#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>

#include "rcr/egon/cl_hud.h"
#include "hud/weapon_hud.h"
#include <stdio.h>

static int EgonUranium( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	if ( !pHeld || strcmp( pHeld->szName, "weapon_egon" ) )
		return -1;
	return gWR.CountAmmo( pHeld->iAmmoType );
}

int HUD_EgonLamps( void )
{
	const int n = EgonUranium();
	return n <= 0 ? 0 : ( n >= 100 ? 6 : ( n * 6 + 99 ) / 100 );
}

int HUD_HasPowerUp( void );

int Egon_ViewSkin( int iPulse )
{
	return HUD_EgonLamps() + 7 * ( HUD_HasPowerUp() ? iPulse : 0 );
}

static HSPRITE s_hClot, s_hBomb;

static void Egon_LoadBadge( const char *pszDir )
{
	s_hClot = s_hBomb = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_egon_clot.spr", pszDir );
	s_hClot = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_egon_bomb.spr", pszDir );
	s_hBomb = SPR_Load( szPath );
}

static int Egon_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hBomb : s_hClot;
}

static WeaponHud s_hud( "weapon_egon", "v_egon", NULL, Egon_ViewSkin, NULL, Egon_LoadBadge, Egon_Badge, "hud_egon_right_0", "hud_egon_right_1", "hud_egon_lr" );
