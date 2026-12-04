#include "hud.h"
#include "cl_util.h"
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"
#include <math.h>
#include <string.h>

#include "rcr/powerup/cl_light.h"

extern engine_studio_api_t IEngineStudio;

#define CELL_PULSE_TIME 1.6f
#define CELL_PULSE_LOW  0.65f

void PowerUpCell_StudioPartLight( const char *pszPart )
{
	if ( strcmp( pszPart, "rl_cell" ) )
		return;
	const float flWave  = 0.5f + 0.5f * sinf( gEngfuncs.GetClientTime() * ( 6.2831853f / CELL_PULSE_TIME ) );
	const float flLight = CELL_PULSE_LOW + ( 1.0f - CELL_PULSE_LOW ) * flWave;
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = (int)( 255 * flLight );
	light.shadelight = 0;
	light.color[0] = 1.0f;
	light.color[1] = 0.10f;
	light.color[2] = 0.05f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}
