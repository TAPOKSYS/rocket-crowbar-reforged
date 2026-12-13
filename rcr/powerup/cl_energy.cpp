#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "rcr/powerup/cl_energy.h"
#include "rcr/powerup/numbers.h"

static int s_iEnergy;

static int MsgFunc_PwrEn( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	s_iEnergy = READ_SHORT();
	return 1;
}

static int MsgFunc_PwrSound( const char *, int, void * )
{
	gEngfuncs.pfnClientCmd( "playvol " POWERUP_SOUND " " POWERUP_SOUND_VOLUME "\n" );
	return 1;
}

void HUD_PowerUpEnergyInit( void )
{
	gEngfuncs.pfnHookUserMsg( "PwrEn", MsgFunc_PwrEn );
	gEngfuncs.pfnHookUserMsg( "PwrSound", MsgFunc_PwrSound );
}

int HUD_PowerUpEnergy( void )
{
	return s_iEnergy;
}
