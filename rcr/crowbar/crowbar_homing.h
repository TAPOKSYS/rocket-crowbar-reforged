#ifndef CROWBAR_HOMING_H
#define CROWBAR_HOMING_H

#include <math.h>

inline void CrowbarHomingTurn( const float cur[3], const float want[3], float maxRad, float out[3] )
{
	float dot = cur[0] * want[0] + cur[1] * want[1] + cur[2] * want[2];
	if ( dot > 1.0f )
		dot = 1.0f;
	if ( dot < -1.0f )
		dot = -1.0f;

	if ( acosf( dot ) <= maxRad )
	{
		for ( int i = 0; i < 3; i++ )
			out[i] = want[i];
		return;
	}

	float side[3];
	for ( int i = 0; i < 3; i++ )
		side[i] = want[i] - cur[i] * dot;
	float len = sqrtf( side[0] * side[0] + side[1] * side[1] + side[2] * side[2] );

	if ( len < 0.001f )
	{
		if ( fabsf( cur[2] ) < 0.9f )
		{
			side[0] = -cur[1];
			side[1] = cur[0];
			side[2] = 0.0f;
		}
		else
		{
			side[0] = 0.0f;
			side[1] = -cur[2];
			side[2] = cur[1];
		}
		len = sqrtf( side[0] * side[0] + side[1] * side[1] + side[2] * side[2] );
	}

	for ( int i = 0; i < 3; i++ )
		out[i] = cur[i] * cosf( maxRad ) + side[i] / len * sinf( maxRad );
}

#endif
