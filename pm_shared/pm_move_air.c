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

void PM_AirAccelerate( vec3_t wishdir, float wishspeed, float accel )
{
	PM_AccelerateVector( wishdir, wishspeed, accel, 30.0f );
}






void PM_AirMove( void )
{
	vec3_t wishvel;
	vec3_t wishdir;
	float wishspeed;

	PM_ComputePlanarWishVelocity( wishvel, wishdir, &wishspeed );
	PM_AirAccelerate( wishdir, wishspeed, pmove->movevars->airaccelerate );

	VectorAdd( pmove->velocity, pmove->basevelocity, pmove->velocity );

	PM_FlyMove();
}





void PM_SpectatorMove( void )
{
	float speed, drop, friction, control, newspeed;
	float currentspeed, addspeed, accelspeed;
	int i;
	vec3_t wishvel;
	float fmove, smove;
	vec3_t wishdir;
	float wishspeed;

	if ( pmove->iuser1 == OBS_ROAMING )
	{

#ifdef CLIENT_DLL
		if ( iJumpSpectator )
		{
			VectorCopy( vJumpOrigin, pmove->origin );
			VectorCopy( vJumpAngles, pmove->angles );
			VectorCopy( vec3_origin, pmove->velocity );
			iJumpSpectator = 0;
			return;
		}
#endif

		speed = Length( pmove->velocity );
		if ( speed < 1 )
		{
			VectorCopy( vec3_origin, pmove->velocity );
		}
		else
		{
			drop = 0;

			friction = pmove->movevars->friction * 1.5;
			control  = speed < pmove->movevars->stopspeed ? pmove->movevars->stopspeed : speed;
			drop += control * friction * pmove->frametime;

			newspeed = speed - drop;
			if ( newspeed < 0 )
				newspeed = 0;
			newspeed /= speed;

			VectorScale( pmove->velocity, newspeed, pmove->velocity );
		}

		fmove = pmove->cmd.forwardmove;
		smove = pmove->cmd.sidemove;

		VectorNormalize( pmove->forward );
		VectorNormalize( pmove->right );

		for ( i = 0; i < 3; i++ )
		{
			wishvel[i] = pmove->forward[i] * fmove + pmove->right[i] * smove;
		}
		wishvel[2] += pmove->cmd.upmove;

		VectorCopy( wishvel, wishdir );
		wishspeed = VectorNormalize( wishdir );

		if ( wishspeed > pmove->movevars->spectatormaxspeed )
		{
			VectorScale( wishvel, pmove->movevars->spectatormaxspeed / wishspeed, wishvel );
			wishspeed = pmove->movevars->spectatormaxspeed;
		}

		currentspeed = DotProduct( pmove->velocity, wishdir );
		addspeed     = wishspeed - currentspeed;
		if ( addspeed <= 0 )
			return;

		accelspeed = pmove->movevars->accelerate * pmove->frametime * wishspeed;
		if ( accelspeed > addspeed )
			accelspeed = addspeed;

		for ( i = 0; i < 3; i++ )
			pmove->velocity[i] += accelspeed * wishdir[i];

		VectorMA( pmove->origin, pmove->frametime, pmove->velocity, pmove->origin );
	}
	else
	{

		int target;

		if ( pmove->iuser2 <= 0 )
			return;

		for ( target = 0; target < pmove->numphysent; target++ )
		{
			if ( pmove->physents[target].info == pmove->iuser2 )
				break;
		}

		if ( target == pmove->numphysent )
			return;

		VectorCopy( pmove->physents[target].angles, pmove->angles );
		VectorCopy( pmove->physents[target].origin, pmove->origin );

		VectorCopy( vec3_origin, pmove->velocity );
	}
}







void PM_Physics_Toss()
{
	pmtrace_t trace;
	vec3_t move;
	float backoff;

	PM_CheckWater();

	if ( pmove->velocity[2] > 0 )
		pmove->onground = -1;

	if ( pmove->onground != -1 )
	{
		if ( VectorCompare( pmove->basevelocity, vec3_origin ) &&
		     VectorCompare( pmove->velocity, vec3_origin ) )
			return;
	}

	PM_CheckVelocity();

	if ( pmove->movetype != MOVETYPE_FLY &&
	     pmove->movetype != MOVETYPE_BOUNCEMISSILE &&
	     pmove->movetype != MOVETYPE_FLYMISSILE )
		PM_AddGravity();

	VectorAdd( pmove->velocity, pmove->basevelocity, pmove->velocity );

	PM_CheckVelocity();
	VectorScale( pmove->velocity, pmove->frametime, move );
	VectorSubtract( pmove->velocity, pmove->basevelocity, pmove->velocity );

	trace = PM_PushEntity( move );

	PM_CheckVelocity();

	if ( trace.allsolid )
	{
		pmove->onground = trace.ent;
		VectorCopy( vec3_origin, pmove->velocity );
		return;
	}

	if ( trace.fraction == 1 )
	{
		PM_CheckWater();
		return;
	}

	if ( pmove->movetype == MOVETYPE_BOUNCE )
		backoff = 2.0 - pmove->friction;
	else if ( pmove->movetype == MOVETYPE_BOUNCEMISSILE )
		backoff = 2.0;
	else
		backoff = 1;

	PM_ClipVelocity( pmove->velocity, trace.plane.normal, pmove->velocity, backoff );

	if ( trace.plane.normal[2] > 0.7 )
	{
		float vel;
		vec3_t base;

		VectorClear( base );
		if ( pmove->velocity[2] < pmove->movevars->gravity * pmove->frametime )
		{
			pmove->onground    = trace.ent;
			pmove->velocity[2] = 0;
		}

		vel = DotProduct( pmove->velocity, pmove->velocity );


		if ( vel < ( 30 * 30 ) || ( pmove->movetype != MOVETYPE_BOUNCE && pmove->movetype != MOVETYPE_BOUNCEMISSILE ) )
		{
			pmove->onground = trace.ent;
			VectorCopy( vec3_origin, pmove->velocity );
		}
		else
		{
			VectorScale( pmove->velocity, ( 1.0 - trace.fraction ) * pmove->frametime * 0.9, move );
			trace = PM_PushEntity( move );
		}
		VectorSubtract( pmove->velocity, base, pmove->velocity )
	}

	PM_CheckWater();
}






void PM_NoClip()
{
	int i;
	vec3_t wishvel;
	float fmove, smove;

	fmove = pmove->cmd.forwardmove;
	smove = pmove->cmd.sidemove;

	VectorNormalize( pmove->forward );
	VectorNormalize( pmove->right );

	for ( i = 0; i < 3; i++ )
	{
		wishvel[i] = pmove->forward[i] * fmove + pmove->right[i] * smove;
	}
	wishvel[2] += pmove->cmd.upmove;

	VectorMA( pmove->origin, pmove->frametime, wishvel, pmove->origin );

	VectorClear( pmove->velocity );
}

#define BUNNYJUMP_MAX_SPEED_FACTOR 1.7f

void PM_PreventMegaBunnyJumping( void )
{
	float spd;
	float fraction;
	float maxscaledspeed;

	maxscaledspeed = BUNNYJUMP_MAX_SPEED_FACTOR * pmove->maxspeed;

	if ( maxscaledspeed <= 0.0f )
		return;

	spd = Length( pmove->velocity );

	if ( spd <= maxscaledspeed )
		return;

	fraction = ( maxscaledspeed / spd ) * 0.65;

	VectorScale( pmove->velocity, fraction, pmove->velocity );
}





void PM_Jump( void )
{
	int i;
	qboolean tfc = false;

	qboolean cansuperjump = false;

	if ( pmove->dead )
	{
		pmove->oldbuttons |= IN_JUMP;
		return;
	}

	tfc = atoi( pmove->PM_Info_ValueForKey( pmove->physinfo, "tfc" ) ) == 1 ? true : false;

	if ( tfc &&
	     ( pmove->deadflag == ( DEAD_DISCARDBODY + 1 ) ) )
	{
		return;
	}

	if ( pmove->waterjumptime )
	{
		pmove->waterjumptime -= pmove->cmd.msec;
		if ( pmove->waterjumptime < 0 )
		{
			pmove->waterjumptime = 0;
		}
		return;
	}

	if ( pmove->waterlevel >= 2 )
	{
		pmove->onground = -1;

		if ( pmove->watertype == CONTENTS_WATER )
			pmove->velocity[2] = 100;
		else if ( pmove->watertype == CONTENTS_SLIME )
			pmove->velocity[2] = 80;
		else
			pmove->velocity[2] = 50;

		if ( pmove->flSwimTime <= 0 )
		{
			pmove->flSwimTime = 1000;
			PM_PlayWadeSound( 1.0f );
		}

		return;
	}

	if ( pmove->onground == -1 )
	{
		pmove->oldbuttons |= IN_JUMP;
		return;
	}

	if ( pmove->oldbuttons & IN_JUMP )
		return;

	pmove->onground = -1;

	PM_PreventMegaBunnyJumping();

	if ( tfc )
	{
		pmove->PM_PlaySound( CHAN_BODY, "player/plyrjmp8.wav", 0.5, ATTN_NORM, 0, PITCH_NORM );
	}
	else
	{
		PM_PlayStepSound( PM_MapTextureTypeStepType( pmove->chtexturetype ), 1.0 );
	}

	cansuperjump = atoi( pmove->PM_Info_ValueForKey( pmove->physinfo, "slj" ) ) == 1 ? true : false;

	{
		float jumpHeight = 45.0f;

		if ( ( pmove->bInDuck || ( pmove->flags & FL_DUCKING ) ) &&
		     cansuperjump &&
		     ( pmove->cmd.buttons & IN_DUCK ) &&
		     ( pmove->flDuckTime > 0 ) &&
		     Length( pmove->velocity ) > 50 )
		{
			pmove->punchangle[0] = -5;

			for ( i = 0; i < 2; i++ )
			{
				pmove->velocity[i] = pmove->forward[i] * PLAYER_LONGJUMP_SPEED * 1.6;
			}

			jumpHeight = 56.0f;
		}

		pmove->velocity[2] = sqrt( 2 * 800 * jumpHeight );
	}

	PM_FixupGravityVelocity();

	pmove->oldbuttons |= IN_JUMP;
}

void PM_CheckFalling( void )
{
	if ( pmove->onground != -1 &&
	     !pmove->dead &&
	     pmove->flFallVelocity >= PLAYER_FALL_PUNCH_THRESHHOLD )
	{
		float fvol = 0.5;

		if ( pmove->waterlevel > 0 )
		{
		}
		else if ( pmove->flFallVelocity > PLAYER_MAX_SAFE_FALL_SPEED )
		{
			pmove->PM_PlaySound( CHAN_VOICE, "player/pl_fallpain3.wav", 1, ATTN_NORM, 0, PITCH_NORM );
			fvol = 1.0;
		}
		else if ( pmove->flFallVelocity > PLAYER_MAX_SAFE_FALL_SPEED / 2 )
		{
			qboolean tfc = false;
			tfc          = atoi( pmove->PM_Info_ValueForKey( pmove->physinfo, "tfc" ) ) == 1 ? true : false;

			if ( tfc )
			{
				pmove->PM_PlaySound( CHAN_VOICE, "player/pl_fallpain3.wav", 1, ATTN_NORM, 0, PITCH_NORM );
			}

			fvol = 0.85;
		}
		else if ( pmove->flFallVelocity < PLAYER_MIN_BOUNCE_SPEED )
		{
			fvol = 0;
		}

		if ( fvol > 0.0 )
		{
			pmove->flTimeStepSound = 0;

			PM_UpdateStepSound();

			PM_PlayStepSound( PM_MapTextureTypeStepType( pmove->chtexturetype ), fvol );

			pmove->punchangle[2] = pmove->flFallVelocity * 0.013;

			if ( pmove->punchangle[0] > 8 )
			{
				pmove->punchangle[0] = 8;
			}
		}
	}

	if ( pmove->onground != -1 )
	{
		pmove->flFallVelocity = 0;
	}
}
