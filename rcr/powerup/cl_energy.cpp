#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "rcr/powerup/cl_energy.h"

static int s_iEnergy;

static int MsgFunc_PwrEn( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	s_iEnergy = READ_SHORT();
	return 1;
}

void HUD_PowerUpEnergyInit( void )
{
	gEngfuncs.pfnHookUserMsg( "PwrEn", MsgFunc_PwrEn );
}

int HUD_PowerUpEnergy( void )
{
	return s_iEnergy;
}
