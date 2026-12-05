/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/

#include "pm_local.h"







void PM_CheckVelocity()
{
	int i;

	for ( i = 0; i < 3; i++ )
	{
		if ( IS_NAN( pmove->velocity[i] ) )
		{
			pmove->Con_Printf( "PM  Got a NaN velocity %i\n", i );
			pmove->velocity[i] = 0;
		}
		if ( IS_NAN( pmove->origin[i] ) )
		{
			pmove->Con_Printf( "PM  Got a NaN origin on %i\n", i );
			pmove->origin[i] = 0;
		}

		if ( pmove->velocity[i] > pmove->movevars->maxvelocity )
		{
			pmove->Con_DPrintf( "PM  Got a velocity too high on %i\n", i );
			pmove->velocity[i] = pmove->movevars->maxvelocity;
		}
		else if ( pmove->velocity[i] < -pmove->movevars->maxvelocity )
		{
			pmove->Con_DPrintf( "PM  Got a velocity too low on %i\n", i );
			pmove->velocity[i] = -pmove->movevars->maxvelocity;
		}
	}
}










int PM_ClipVelocity( vec3_t in, vec3_t normal, vec3_t out, float overbounce )
{
	float backoff;
	float change;
	float angle;
	int i, blocked;

	angle = normal[2];

	blocked = 0x00;
	if ( angle > 0 )
		blocked |= 0x01;
	if ( !angle )
		blocked |= 0x02;

	backoff = DotProduct( in, normal ) * overbounce;

	for ( i = 0; i < 3; i++ )
	{
		change = normal[i] * backoff;
		out[i] = in[i] - change;
		if ( out[i] > -STOP_EPSILON && out[i] < STOP_EPSILON )
			out[i] = 0;
	}

	return blocked;
}

float PM_GetPlayerGravity( void )
{
	return pmove->gravity ? pmove->gravity : 1.0f;
}

void PM_AddCorrectGravity()
{
	float ent_gravity;

	if ( pmove->waterjumptime )
		return;

	ent_gravity = PM_GetPlayerGravity();

	pmove->velocity[2] -= ( ent_gravity * pmove->movevars->gravity * 0.5 * pmove->frametime );
	pmove->velocity[2] += pmove->basevelocity[2] * pmove->frametime;
	pmove->basevelocity[2] = 0;

	PM_CheckVelocity();
}

void PM_FixupGravityVelocity()
{
	float ent_gravity;

	if ( pmove->waterjumptime )
		return;

	ent_gravity = PM_GetPlayerGravity();

	pmove->velocity[2] -= ( ent_gravity * pmove->movevars->gravity * pmove->frametime * 0.5 );

	PM_CheckVelocity();
}







int PM_FlyMove( void )
{
	int bumpcount, numbumps;
	vec3_t dir;
	float d;
	int numplanes;
	vec3_t planes[MAX_CLIP_PLANES];
	vec3_t primal_velocity, original_velocity;
	vec3_t new_velocity;
	int i, j;
	pmtrace_t trace;
	vec3_t end;
	float time_left, allFraction;
	int blocked;

	numbumps = 4;

	blocked   = 0;
	numplanes = 0;
	VectorCopy( pmove->velocity, original_velocity );
	VectorCopy( pmove->velocity, primal_velocity );

	allFraction = 0;
	time_left   = pmove->frametime;

	for ( bumpcount = 0; bumpcount < numbumps; bumpcount++ )
	{
		if ( !pmove->velocity[0] && !pmove->velocity[1] && !pmove->velocity[2] )
			break;

		for ( i = 0; i < 3; i++ )
			end[i] = pmove->origin[i] + time_left * pmove->velocity[i];

		trace = pmove->PM_PlayerTrace( pmove->origin, end, PM_NORMAL, -1 );

		allFraction += trace.fraction;
		if ( trace.allsolid )
		{
			VectorCopy( vec3_origin, pmove->velocity );
			return 4;
		}

		if ( trace.fraction > 0 )
		{
			VectorCopy( trace.endpos, pmove->origin );
			VectorCopy( pmove->velocity, original_velocity );
			numplanes = 0;
		}

		if ( trace.fraction == 1 )
			break;


		PM_AddToTouched( trace, pmove->velocity );

		if ( trace.plane.normal[2] > 0.7 )
		{
			blocked |= 1;
		}
		if ( !trace.plane.normal[2] )
		{
			blocked |= 2;
		}

		time_left -= time_left * trace.fraction;

		if ( numplanes >= MAX_CLIP_PLANES )
		{
			VectorCopy( vec3_origin, pmove->velocity );

			break;
		}

		VectorCopy( trace.plane.normal, planes[numplanes] );
		numplanes++;

		if ( numplanes == 1 &&
		     pmove->movetype == MOVETYPE_WALK &&
		     ( ( pmove->onground == -1 ) || ( pmove->friction != 1 ) ) )
		{
			for ( i = 0; i < numplanes; i++ )
			{
				if ( planes[i][2] > 0.7 )
				{
					PM_ClipVelocity( original_velocity, planes[i], new_velocity, 1 );
					VectorCopy( new_velocity, original_velocity );
				}
				else
					PM_ClipVelocity( original_velocity, planes[i], new_velocity, 1.0 + pmove->movevars->bounce * ( 1 - pmove->friction ) );
			}

			VectorCopy( new_velocity, pmove->velocity );
			VectorCopy( new_velocity, original_velocity );
		}
		else
		{
			for ( i = 0; i < numplanes; i++ )
			{
				PM_ClipVelocity(
				    original_velocity,
				    planes[i],
				    pmove->velocity,
				    1 );
				for ( j = 0; j < numplanes; j++ )
					if ( j != i )
					{
						if ( DotProduct( pmove->velocity, planes[j] ) < 0 )
							break;
					}
				if ( j == numplanes )
					break;
			}

			if ( i != numplanes )
			{
				;
			}
			else
			{
				if ( numplanes != 2 )
				{
					VectorCopy( vec3_origin, pmove->velocity );

					break;
				}
				CrossProduct( planes[0], planes[1], dir );
				d = DotProduct( dir, pmove->velocity );
				VectorScale( dir, d, pmove->velocity );
			}

			if ( DotProduct( pmove->velocity, primal_velocity ) <= 0 )
			{
				VectorCopy( vec3_origin, pmove->velocity );
				break;
			}
		}
	}

	if ( allFraction == 0 )
	{
		VectorCopy( vec3_origin, pmove->velocity );
	}

	return blocked;
}








void PM_ComputePlanarWishVelocity( vec3_t wishvel, vec3_t wishdir, float *pWishspeed )
{
	int i;
	float fmove = pmove->cmd.forwardmove;
	float smove = pmove->cmd.sidemove;
	float wishspeed;

	pmove->forward[2] = 0;
	pmove->right[2]   = 0;

	VectorNormalize( pmove->forward );
	VectorNormalize( pmove->right );

	for ( i = 0; i < 2; i++ )
	{
		wishvel[i] = pmove->forward[i] * fmove + pmove->right[i] * smove;
	}
	wishvel[2] = 0;

	VectorCopy( wishvel, wishdir );
	wishspeed = VectorNormalize( wishdir );

	if ( wishspeed > pmove->maxspeed )
	{
		VectorScale( wishvel, pmove->maxspeed / wishspeed, wishvel );
		wishspeed = pmove->maxspeed;
	}

	if ( pWishspeed )
	{
		*pWishspeed = wishspeed;
	}
}







void PM_AccelerateVector( vec3_t wishdir, float wishspeed, float accel, float speedcap )
{
	int i;
	float addspeed, accelspeed, currentspeed;
	float targetspeed = wishspeed;

	if ( pmove->dead )
		return;

	if ( pmove->waterjumptime )
		return;

	if ( speedcap > 0.0f && targetspeed > speedcap )
		targetspeed = speedcap;

	currentspeed = DotProduct( pmove->velocity, wishdir );

	addspeed = targetspeed - currentspeed;

	if ( addspeed <= 0 )
		return;

	accelspeed = accel * pmove->frametime * wishspeed * pmove->friction;

	if ( accelspeed > addspeed )
		accelspeed = addspeed;

	for ( i = 0; i < 3; i++ )
	{
		pmove->velocity[i] += accelspeed * wishdir[i];
	}
}





void PM_Accelerate( vec3_t wishdir, float wishspeed, float accel )
{
	PM_AccelerateVector( wishdir, wishspeed, accel, 0.0f );
}







void PM_WalkMove()
{
	int clip;
	int oldonground;

	vec3_t wishvel;
	float spd;
	vec3_t wishdir;
	float wishspeed;

	vec3_t dest, start;
	vec3_t original, originalvel;
	vec3_t down, downvel;
	float downdist, updist;

	pmtrace_t trace;

	PM_ComputePlanarWishVelocity( wishvel, wishdir, &wishspeed );

	pmove->velocity[2] = 0;
	PM_Accelerate( wishdir, wishspeed, pmove->movevars->accelerate );
	pmove->velocity[2] = 0;

	VectorAdd( pmove->velocity, pmove->basevelocity, pmove->velocity );

	spd = Length( pmove->velocity );

	if ( spd < 1.0f )
	{
		VectorClear( pmove->velocity );
		return;
	}

	oldonground = pmove->onground;

	dest[0] = pmove->origin[0] + pmove->velocity[0] * pmove->frametime;
	dest[1] = pmove->origin[1] + pmove->velocity[1] * pmove->frametime;
	dest[2] = pmove->origin[2];

	VectorCopy( dest, start );
	trace = pmove->PM_PlayerTrace( pmove->origin, dest, PM_NORMAL, -1 );
	if ( trace.fraction == 1 )
	{
		VectorCopy( trace.endpos, pmove->origin );
		return;
	}

	if ( oldonground == -1 &&
	     pmove->waterlevel == 0 )
		return;

	if ( pmove->waterjumptime )
		return;

	VectorCopy( pmove->origin, original );
	VectorCopy( pmove->velocity, originalvel );

	clip = PM_FlyMove();

	VectorCopy( pmove->origin, down );
	VectorCopy( pmove->velocity, downvel );

	VectorCopy( original, pmove->origin );
	VectorCopy( originalvel, pmove->velocity );

	VectorCopy( pmove->origin, dest );
	dest[2] += pmove->movevars->stepsize;

	trace = pmove->PM_PlayerTrace( pmove->origin, dest, PM_NORMAL, -1 );
	if ( !trace.startsolid && !trace.allsolid )
	{
		VectorCopy( trace.endpos, pmove->origin );
	}

	clip = PM_FlyMove();

	VectorCopy( pmove->origin, dest );
	dest[2] -= pmove->movevars->stepsize;

	trace = pmove->PM_PlayerTrace( pmove->origin, dest, PM_NORMAL, -1 );

	if ( trace.plane.normal[2] < 0.7 )
	{
		VectorCopy( down, pmove->origin );
		VectorCopy( downvel, pmove->velocity );
	}
	else
	{
		if ( !trace.startsolid && !trace.allsolid )
		{
			VectorCopy( trace.endpos, pmove->origin );
		}
		VectorCopy( pmove->origin, pmove->up );

		downdist = ( down[0] - original[0] ) * ( down[0] - original[0] ) + ( down[1] - original[1] ) * ( down[1] - original[1] );
		updist   = ( pmove->up[0] - original[0] ) * ( pmove->up[0] - original[0] ) + ( pmove->up[1] - original[1] ) * ( pmove->up[1] - original[1] );

		if ( downdist > updist )
		{
			VectorCopy( down, pmove->origin );
			VectorCopy( downvel, pmove->velocity );
		}
		else
		{
			pmove->velocity[2] = downvel[2];
		}
	}
}







void PM_Friction( void )
{
	float *vel;
	float speed, newspeed, control;
	float friction;
	float drop;
	vec3_t newvel;

	if ( pmove->waterjumptime )
		return;

	vel = pmove->velocity;

	speed = sqrt( vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2] );

	if ( speed < 0.1f )
	{
		return;
	}

	drop = 0;

	if ( pmove->onground != -1 )
	{
		vec3_t start, stop;
		pmtrace_t trace;

		start[0] = stop[0] = pmove->origin[0] + vel[0] / speed * 16;
		start[1] = stop[1] = pmove->origin[1] + vel[1] / speed * 16;
		start[2]           = pmove->origin[2] + pmove->player_mins[pmove->usehull][2];
		stop[2]            = start[2] - 34;

		trace = pmove->PM_PlayerTrace( start, stop, PM_NORMAL, -1 );

		if ( trace.fraction == 1.0 )
			friction = pmove->movevars->friction * pmove->movevars->edgefriction;
		else
			friction = pmove->movevars->friction;


		friction *= pmove->friction;

		control = ( speed < pmove->movevars->stopspeed ) ? pmove->movevars->stopspeed : speed;
		drop += control * friction * pmove->frametime;
	}


	newspeed = speed - drop;
	if ( newspeed < 0 )
		newspeed = 0;

	newspeed /= speed;

	newvel[0] = vel[0] * newspeed;
	newvel[1] = vel[1] * newspeed;
	newvel[2] = vel[2] * newspeed;

	VectorCopy( newvel, pmove->velocity );
}






void PM_AddGravity()
{
	float ent_gravity = PM_GetPlayerGravity();

	pmove->velocity[2] -= ( ent_gravity * pmove->movevars->gravity * pmove->frametime );
	pmove->velocity[2] += pmove->basevelocity[2] * pmove->frametime;
	pmove->basevelocity[2] = 0;
	PM_CheckVelocity();
}
