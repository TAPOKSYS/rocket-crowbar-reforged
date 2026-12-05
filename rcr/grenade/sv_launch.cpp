#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "rcr/grenade/sv_killname.h"
#include "rcr/grenade/sv_launch.h"
#include "shake.h"

#define LAUNCH_FALL_GRAVITY 2.0f // on the way down: the fall is twice as hard
#define LAUNCH_DAMAGE       100.0f

static int s_sRing, s_sDust;

void Launch_Precache( void )
{
	s_sRing = PRECACHE_MODEL( "sprites/shockwave.spr" );
	s_sDust = PRECACHE_MODEL( "sprites/steam1.spr" ); // smoke.spr is a trail sprite: it gives black squares here
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
	PRECACHE_SOUND( "common/bodysplat.wav" );
}

// the heavy fall lasts only till the landing, and only if nothing else has set the gravity
static void LaunchGravity( entvars_t *pev, BOOL bHeavy )
{
	if ( bHeavy && fabsf( pev->gravity - 1.0f ) < 0.001f )
		pev->gravity = LAUNCH_FALL_GRAVITY;
	else if ( !bHeavy && fabsf( pev->gravity - LAUNCH_FALL_GRAVITY ) < 0.001f )
		pev->gravity = 1.0f;
}

// dust and a ring on the floor under the one who hit it
static void Impact( entvars_t *pev )
{
	const Vector vecFloor = Vector( pev->origin.x, pev->origin.y, pev->absmin.z + 2.0f );
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFloor );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecFloor.x );
	WRITE_COORD( vecFloor.y );
	WRITE_COORD( vecFloor.z );
	WRITE_COORD( vecFloor.x );
	WRITE_COORD( vecFloor.y );
	WRITE_COORD( vecFloor.z + 360.0f ); // it reaches 120 units in its 0.3 s
	WRITE_SHORT( s_sRing );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 3 );
	WRITE_BYTE( 20 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 170 );
	WRITE_BYTE( 140 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
	for ( int i = 0; i < 4; i++ )
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFloor );
		WRITE_BYTE( TE_SMOKE );
		WRITE_COORD( vecFloor.x + RANDOM_FLOAT( -24, 24 ) );
		WRITE_COORD( vecFloor.y + RANDOM_FLOAT( -24, 24 ) );
		WRITE_COORD( vecFloor.z + 4.0f );
		WRITE_SHORT( s_sDust );
		WRITE_BYTE( 24 + RANDOM_LONG( 0, 12 ) ); // tenths
		WRITE_BYTE( 8 );
		MESSAGE_END();
	}
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/mortarhit.wav", 0.7, ATTN_NORM );
}

void CBasePlayer::LaunchThink( void )
{
	if ( !m_flLaunched )
		return;

	if ( pev->waterlevel >= 2 || pev->movetype != MOVETYPE_WALK )
	{
		m_flLaunched = 0;
		LaunchGravity( pev, FALSE );
	}
	else if ( !( pev->flags & FL_ONGROUND ) )
	{
		m_bLaunchedAir = TRUE;
		if ( pev->velocity.z < 0 )
			LaunchGravity( pev, TRUE );
	}
	else if ( m_bLaunchedAir )
	{
		m_flLaunched     = 0;
		LaunchGravity( pev, FALSE );
		m_flFallVelocity = 0;
		CBaseEntity *pBy = m_hLauncher;
		entvars_t *pevBy = pBy ? pBy->pev : VARS( eoNullEntity );
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "common/bodysplat.wav", 1, ATTN_NORM );
		CGrenadeKillName name( pevBy, pBy ? "grenade_launch" : NULL );
		TakeDamage( pevBy, pevBy, LAUNCH_DAMAGE, DMG_FALL );
		pev->punchangle.x = 0;
		Impact( pev );
		UTIL_ScreenShake( pev->origin, 16.0f, 120.0f, 1.2f, 400.0f );
		if ( IsAlive() )
			UTIL_ScreenFade( this, Vector( 0, 0, 0 ), 0.15f, 0.25f, 210, FFADE_IN );
	}
	else if ( gpGlobals->time > m_flLaunched + 0.5f )
		m_flLaunched = 0;
}
