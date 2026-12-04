#include "view_local.h"
#include <math.h>
#include "rcr/shotgun/cl_hud.h"

int HUD_HasPowerUp( void );
int HUD_FlashlightOn( void );

void Shotgun_ViewModel( struct cl_entity_s *view, struct ref_params_s *pparams, int )
{
	view->curstate.skin = HUD_ShotgunLamps() + ( HUD_HasPowerUp() ? 7 : 0 );
	view->curstate.body = HUD_FlashlightOn();
	const float f       = HUD_CrateCharge();
	if ( f >= 0.0f )
	{
		const float t = pparams->time;
		const float a = 0.04f + 0.22f * f;
		for ( int k = 0; k < 3; k++ )
			view->origin[k] += a * ( sinf( t * 83.0f ) * pparams->right[k] + sinf( t * 101.0f + 1.7f ) * pparams->up[k] +
			                         0.6f * sinf( t * 67.0f ) * pparams->forward[k] );
		view->angles[ROLL] += 4.0f * a * sinf( t * 71.0f );
		view->angles[PITCH] += 2.0f * a * sinf( t * 93.0f );
	}
}
