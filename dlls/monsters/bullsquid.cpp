/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   This source code contains proprietary and confidential information of
 *   Valve LLC and its suppliers.  Access to this code is restricted to
 *   persons who have executed a written SDK license with Valve.  Any access,
 *   use or distribution of this code by or to any unlicensed person is illegal.
 *
 ****/

#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "ai/schedule.h"
#include "ai/nodes.h"
#include "systems/effects.h"
#include "core/decals.h"
#include "ai/soundent.h"
#include "core/game.h"
#include "gameplay/gamerules.h"

#include "monsters/bullsquid.h"

int iSquidSpitSprite;

LINK_ENTITY_TO_CLASS( monster_bullchicken, CBullsquid );

TYPEDESCRIPTION CBullsquid::m_SaveData[] =
    {
        DEFINE_FIELD( CBullsquid, m_fCanThreatDisplay, FIELD_BOOLEAN ),
        DEFINE_FIELD( CBullsquid, m_flLastHurtTime, FIELD_TIME ),
        DEFINE_FIELD( CBullsquid, m_flNextSpitTime, FIELD_TIME ),
};

IMPLEMENT_SAVERESTORE( CBullsquid, CBaseMonster );

int CBullsquid::IgnoreConditions( void )
{
	int iIgnore = CBaseMonster::IgnoreConditions();

	if ( gpGlobals->time - m_flLastHurtTime <= 20 )
	{
		iIgnore = bits_COND_SMELL | bits_COND_SMELL_FOOD;
	}

	if ( m_hEnemy != NULL )
	{
		if ( FClassnameIs( m_hEnemy->pev, "monster_headcrab" ) )
		{
			iIgnore = bits_COND_SMELL | bits_COND_SMELL_FOOD;
		}
	}

	return iIgnore;
}

int CBullsquid::IRelationship( CBaseEntity *pTarget )
{
	if ( gpGlobals->time - m_flLastHurtTime < 5 && FClassnameIs( pTarget->pev, "monster_headcrab" ) )
	{
		return R_NO;
	}

	return CBaseMonster ::IRelationship( pTarget );
}

int CBullsquid ::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	float flDist;
	Vector vecApex;

	if ( m_hEnemy != NULL && IsMoving() && pevAttacker == m_hEnemy->pev && gpGlobals->time - m_flLastHurtTime > 3 )
	{
		flDist = ( pev->origin - m_hEnemy->pev->origin ).Length2D();

		if ( flDist > SQUID_SPRINT_DIST )
		{
			flDist = ( pev->origin - m_Route[m_iRouteIndex].vecLocation ).Length2D();

			if ( FTriangulate( pev->origin, m_Route[m_iRouteIndex].vecLocation, flDist * 0.5, m_hEnemy, &vecApex ) )
			{
				InsertWaypoint( vecApex, bits_MF_TO_DETOUR | bits_MF_DONT_SIMPLIFY );
			}
		}
	}

	if ( !FClassnameIs( pevAttacker, "monster_headcrab" ) )
	{
		m_flLastHurtTime = gpGlobals->time;
	}

	return CBaseMonster ::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

BOOL CBullsquid ::CheckRangeAttack1( float flDot, float flDist )
{
	if ( IsMoving() && flDist >= 512 )
	{
		return FALSE;
	}

	if ( flDist > 64 && flDist <= 784 && flDot >= 0.5 && gpGlobals->time >= m_flNextSpitTime )
	{
		if ( m_hEnemy != NULL )
		{
			if ( fabs( pev->origin.z - m_hEnemy->pev->origin.z ) > 256 )
			{
				return FALSE;
			}
		}

		if ( IsMoving() )
		{
			m_flNextSpitTime = gpGlobals->time + 5;
		}
		else
		{
			m_flNextSpitTime = gpGlobals->time + 0.5;
		}

		return TRUE;
	}

	return FALSE;
}

BOOL CBullsquid ::CheckMeleeAttack1( float flDot, float flDist )
{
	if ( m_hEnemy->pev->health <= gSkillData.bullsquidDmgWhip && flDist <= 85 && flDot >= 0.7 )
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CBullsquid ::CheckMeleeAttack2( float flDot, float flDist )
{
	if ( flDist <= 85 && flDot >= 0.7 && !HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CBullsquid ::FValidateHintType( short sHint )
{
	int i;

	static short sSquidHints[] =
	    {
	        HINT_WORLD_HUMAN_BLOOD,
	    };

	for ( i = 0; i < ARRAYSIZE( sSquidHints ); i++ )
	{
		if ( sSquidHints[i] == sHint )
		{
			return TRUE;
		}
	}

	ALERT( at_aiconsole, "Couldn't validate hint type" );
	return FALSE;
}

int CBullsquid ::ISoundMask( void )
{
	return bits_SOUND_WORLD |
	       bits_SOUND_COMBAT |
	       bits_SOUND_CARCASS |
	       bits_SOUND_MEAT |
	       bits_SOUND_GARBAGE |
	       bits_SOUND_PLAYER;
}

int CBullsquid ::Classify( void )
{
	return CLASS_ALIEN_PREDATOR;
}

#define SQUID_ATTN_IDLE (float)1.5
void CBullsquid ::IdleSound( void )
{
	switch ( RANDOM_LONG( 0, 4 ) )
	{
	case 0:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle1.wav", 1, SQUID_ATTN_IDLE );
		break;
	case 1:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle2.wav", 1, SQUID_ATTN_IDLE );
		break;
	case 2:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle3.wav", 1, SQUID_ATTN_IDLE );
		break;
	case 3:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle4.wav", 1, SQUID_ATTN_IDLE );
		break;
	case 4:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle5.wav", 1, SQUID_ATTN_IDLE );
		break;
	}
}

void CBullsquid ::PainSound( void )
{
	int iPitch = RANDOM_LONG( 85, 120 );

	switch ( RANDOM_LONG( 0, 3 ) )
	{
	case 0:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_pain1.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	case 1:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_pain2.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	case 2:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_pain3.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	case 3:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_pain4.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	}
}

void CBullsquid ::AlertSound( void )
{
	int iPitch = RANDOM_LONG( 140, 160 );

	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle1.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	case 1:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_idle2.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	}
}

void CBullsquid ::SetYawSpeed( void )
{
	int ys;

	ys = 0;

	switch ( m_Activity )
	{
	case ACT_WALK:
		ys = 90;
		break;
	case ACT_RUN:
		ys = 90;
		break;
	case ACT_IDLE:
		ys = 90;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 90;
		break;
	default:
		ys = 90;
		break;
	}

	pev->yaw_speed = ys;
}

void CBullsquid ::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch ( pEvent->event )
	{
	case BSQUID_AE_SPIT:
	{
		Vector vecSpitOffset;
		Vector vecSpitDir;

		UTIL_MakeVectors( pev->angles );

		vecSpitOffset = ( gpGlobals->v_right * 8 + gpGlobals->v_forward * 37 + gpGlobals->v_up * 23 );
		vecSpitOffset = ( pev->origin + vecSpitOffset );
		vecSpitDir    = ( ( m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs ) - vecSpitOffset ).Normalize();

		float flSpread = gSkillData.bullsquidSpitSpread;
		if ( g_pGameRules )
		{
			flSpread = g_pGameRules->FlMonsterProjectileSpread( this, "squidspit", flSpread );
		}

		vecSpitDir.x += RANDOM_FLOAT( -flSpread, flSpread );
		vecSpitDir.y += RANDOM_FLOAT( -flSpread, flSpread );
		vecSpitDir.z += RANDOM_FLOAT( -flSpread, 0 );

		AttackSound();

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecSpitOffset );
		WRITE_BYTE( TE_SPRITE_SPRAY );
		WRITE_COORD( vecSpitOffset.x );
		WRITE_COORD( vecSpitOffset.y );
		WRITE_COORD( vecSpitOffset.z );
		WRITE_COORD( vecSpitDir.x );
		WRITE_COORD( vecSpitDir.y );
		WRITE_COORD( vecSpitDir.z );
		WRITE_SHORT( iSquidSpitSprite );
		WRITE_BYTE( 15 );
		WRITE_BYTE( 210 );
		WRITE_BYTE( 25 );
		MESSAGE_END();

		CSquidSpit::Shoot( pev, vecSpitOffset, vecSpitDir * 900 );
	}
	break;

	case BSQUID_AE_BITE:
	{
		CBaseEntity *pHurt = CheckTraceHullAttack( 70, gSkillData.bullsquidDmgBite, DMG_SLASH );

		if ( pHurt )
		{
			pHurt->pev->velocity = pHurt->pev->velocity - gpGlobals->v_forward * 100;
			pHurt->pev->velocity = pHurt->pev->velocity + gpGlobals->v_up * 100;
		}
	}
	break;

	case BSQUID_AE_TAILWHIP:
	{
		CBaseEntity *pHurt = CheckTraceHullAttack( 70, gSkillData.bullsquidDmgWhip, DMG_CLUB | DMG_ALWAYSGIB );
		if ( pHurt )
		{
			pHurt->pev->punchangle.z = -20;
			pHurt->pev->punchangle.x = 20;
			pHurt->pev->velocity     = pHurt->pev->velocity + gpGlobals->v_right * 200;
			pHurt->pev->velocity     = pHurt->pev->velocity + gpGlobals->v_up * 100;
		}
	}
	break;

	case BSQUID_AE_BLINK:
	{
		pev->skin = 1;
	}
	break;

	case BSQUID_AE_HOP:
	{
		float flGravity = g_psv_gravity->value;

		if ( FBitSet( pev->flags, FL_ONGROUND ) )
		{
			pev->flags -= FL_ONGROUND;
		}

		pev->velocity.z += ( 0.625 * flGravity ) * 0.5;
	}
	break;

	case BSQUID_AE_THROW:
	{
		int iPitch;

		CBaseEntity *pHurt = CheckTraceHullAttack( 70, 0, 0 );

		if ( pHurt )
		{
			iPitch = RANDOM_FLOAT( 90, 110 );
			switch ( RANDOM_LONG( 0, 1 ) )
			{
			case 0:
				EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_bite2.wav", 1, ATTN_NORM, 0, iPitch );
				break;
			case 1:
				EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_bite3.wav", 1, ATTN_NORM, 0, iPitch );
				break;
			}


			UTIL_ScreenShake( pHurt->pev->origin, 25.0, 1.5, 0.7, 2 );

			if ( pHurt->IsPlayer() )
			{
				UTIL_MakeVectors( pev->angles );
				pHurt->pev->velocity = pHurt->pev->velocity + gpGlobals->v_forward * 300 + gpGlobals->v_up * 300;
			}
		}
	}
	break;

	default:
		CBaseMonster::HandleAnimEvent( pEvent );
	}
}

void CBullsquid ::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/bullsquid.mdl" );
	UTIL_SetSize( pev, Vector( -32, -32, 0 ), Vector( 32, 32, 64 ) );

	pev->solid      = SOLID_SLIDEBOX;
	pev->movetype   = MOVETYPE_STEP;
	m_bloodColor    = BLOOD_COLOR_GREEN;
	pev->effects    = 0;
	pev->health     = gSkillData.bullsquidHealth;
	m_flFieldOfView = 0.2;
	m_MonsterState  = MONSTERSTATE_NONE;

	m_fCanThreatDisplay = TRUE;
	m_flNextSpitTime    = gpGlobals->time;

	MonsterInit();
}

void CBullsquid ::Precache()
{
	PRECACHE_MODEL( "models/bullsquid.mdl" );

	PRECACHE_MODEL( "sprites/bigspit.spr" );

	iSquidSpitSprite = PRECACHE_MODEL( "sprites/tinyspit.spr" );

	PRECACHE_SOUND( "zombie/claw_miss2.wav" );

	PRECACHE_SOUND( "bullchicken/bc_attack2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_attack3.wav" );

	PRECACHE_SOUND( "bullchicken/bc_die1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_die2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_die3.wav" );

	PRECACHE_SOUND( "bullchicken/bc_idle1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_idle2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_idle3.wav" );
	PRECACHE_SOUND( "bullchicken/bc_idle4.wav" );
	PRECACHE_SOUND( "bullchicken/bc_idle5.wav" );

	PRECACHE_SOUND( "bullchicken/bc_pain1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_pain2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_pain3.wav" );
	PRECACHE_SOUND( "bullchicken/bc_pain4.wav" );

	PRECACHE_SOUND( "bullchicken/bc_attackgrowl.wav" );
	PRECACHE_SOUND( "bullchicken/bc_attackgrowl2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_attackgrowl3.wav" );

	PRECACHE_SOUND( "bullchicken/bc_acid1.wav" );

	PRECACHE_SOUND( "bullchicken/bc_bite2.wav" );
	PRECACHE_SOUND( "bullchicken/bc_bite3.wav" );

	PRECACHE_SOUND( "bullchicken/bc_spithit1.wav" );
	PRECACHE_SOUND( "bullchicken/bc_spithit2.wav" );
}

void CBullsquid ::DeathSound( void )
{
	switch ( RANDOM_LONG( 0, 2 ) )
	{
	case 0:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_die1.wav", 1, ATTN_NORM );
		break;
	case 1:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_die2.wav", 1, ATTN_NORM );
		break;
	case 2:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_die3.wav", 1, ATTN_NORM );
		break;
	}
}

void CBullsquid ::AttackSound( void )
{
	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_attack2.wav", 1, ATTN_NORM );
		break;
	case 1:
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_attack3.wav", 1, ATTN_NORM );
		break;
	}
}

void CBullsquid ::RunAI( void )
{
	CBaseMonster ::RunAI();

	if ( pev->skin != 0 )
	{
		pev->skin = 0;
	}

	if ( RANDOM_LONG( 0, 39 ) == 0 )
	{
		pev->skin = 1;
	}

	if ( m_hEnemy != NULL && m_Activity == ACT_RUN )
	{
		if ( ( pev->origin - m_hEnemy->pev->origin ).Length2D() < SQUID_SPRINT_DIST )
		{
			pev->framerate = 1.25;
		}
	}
}


Task_t tlSquidRangeAttack1[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
};

Schedule_t slSquidRangeAttack1[] =
    {
        { tlSquidRangeAttack1,
          ARRAYSIZE( tlSquidRangeAttack1 ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_ENEMY_OCCLUDED |
              bits_COND_NO_AMMO_LOADED,
          0,
          "Squid Range Attack1" },
};

Task_t tlSquidChaseEnemy1[] =
    {
        { TASK_SET_FAIL_SCHEDULE, (float)SCHED_RANGE_ATTACK1 },
        { TASK_GET_PATH_TO_ENEMY, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
};

Schedule_t slSquidChaseEnemy[] =
    {
        { tlSquidChaseEnemy1,
          ARRAYSIZE( tlSquidChaseEnemy1 ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_SMELL_FOOD |
              bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_MELEE_ATTACK1 |
              bits_COND_CAN_MELEE_ATTACK2 |
              bits_COND_TASK_FAILED |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER |
              bits_SOUND_MEAT,
          "Squid Chase Enemy" },
};

Task_t tlSquidHurtHop[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_SOUND_WAKE, (float)0 },
        { TASK_SQUID_HOPTURN, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
};

Schedule_t slSquidHurtHop[] =
    {
        { tlSquidHurtHop,
          ARRAYSIZE( tlSquidHurtHop ),
          0,
          0,
          "SquidHurtHop" } };

Task_t tlSquidSeeCrab[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_SOUND_WAKE, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_EXCITED },
        { TASK_FACE_ENEMY, (float)0 },
};

Schedule_t slSquidSeeCrab[] =
    {
        { tlSquidSeeCrab,
          ARRAYSIZE( tlSquidSeeCrab ),
          bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE,
          0,
          "SquidSeeCrab" } };

Task_t tlSquidEat[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_EAT, (float)10 },
        { TASK_STORE_LASTPOSITION, (float)0 },
        { TASK_GET_PATH_TO_BESTSCENT, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_EAT, (float)50 },
        { TASK_GET_PATH_TO_LASTPOSITION, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_CLEAR_LASTPOSITION, (float)0 },
};

Schedule_t slSquidEat[] =
    {
        { tlSquidEat,
          ARRAYSIZE( tlSquidEat ),
          bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_NEW_ENEMY,

          bits_SOUND_MEAT |
              bits_SOUND_CARCASS,
          "SquidEat" } };

Task_t tlSquidSniffAndEat[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_EAT, (float)10 },
        { TASK_PLAY_SEQUENCE, (float)ACT_DETECT_SCENT },
        { TASK_STORE_LASTPOSITION, (float)0 },
        { TASK_GET_PATH_TO_BESTSCENT, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_PLAY_SEQUENCE, (float)ACT_EAT },
        { TASK_EAT, (float)50 },
        { TASK_GET_PATH_TO_LASTPOSITION, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_CLEAR_LASTPOSITION, (float)0 },
};

Schedule_t slSquidSniffAndEat[] =
    {
        { tlSquidSniffAndEat,
          ARRAYSIZE( tlSquidSniffAndEat ),
          bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_NEW_ENEMY,

          bits_SOUND_MEAT |
              bits_SOUND_CARCASS,
          "SquidSniffAndEat" } };

Task_t tlSquidWallow[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_EAT, (float)10 },
        { TASK_STORE_LASTPOSITION, (float)0 },
        { TASK_GET_PATH_TO_BESTSCENT, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_INSPECT_FLOOR },
        { TASK_EAT, (float)50 },
        { TASK_GET_PATH_TO_LASTPOSITION, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_CLEAR_LASTPOSITION, (float)0 },
};

Schedule_t slSquidWallow[] =
    {
        { tlSquidWallow,
          ARRAYSIZE( tlSquidWallow ),
          bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_NEW_ENEMY,

          bits_SOUND_GARBAGE,

          "SquidWallow" } };

DEFINE_CUSTOM_SCHEDULES( CBullsquid ){
    slSquidRangeAttack1,
    slSquidChaseEnemy,
    slSquidHurtHop,
    slSquidSeeCrab,
    slSquidEat,
    slSquidSniffAndEat,
    slSquidWallow };

IMPLEMENT_CUSTOM_SCHEDULES( CBullsquid, CBaseMonster );

Schedule_t *CBullsquid ::GetSchedule( void )
{
	switch ( m_MonsterState )
	{
	case MONSTERSTATE_ALERT:
	{
		if ( HasConditions( bits_COND_LIGHT_DAMAGE | bits_COND_HEAVY_DAMAGE ) )
		{
			return GetScheduleOfType( SCHED_SQUID_HURTHOP );
		}

		if ( HasConditions( bits_COND_SMELL_FOOD ) )
		{
			CSound *pSound;

			pSound = PBestScent();

			if ( pSound )
			{
				if ( !FInViewCone( &pSound->m_vecOrigin ) || !FVisible( pSound->m_vecOrigin ) )
				{
					return GetScheduleOfType( SCHED_SQUID_SNIFF_AND_EAT );
				}

				return GetScheduleOfType( SCHED_SQUID_EAT );
			}

			ClearConditions( bits_COND_SMELL_FOOD );
		}

		if ( HasConditions( bits_COND_SMELL ) )
		{
			CSound *pSound;

			pSound = PBestScent();
			if ( pSound )
				return GetScheduleOfType( SCHED_SQUID_WALLOW );

			ClearConditions( bits_COND_SMELL );
		}

		break;
	}
	case MONSTERSTATE_COMBAT:
	{
		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			return CBaseMonster ::GetSchedule();
		}

		if ( HasConditions( bits_COND_NEW_ENEMY ) )
		{
			if ( m_fCanThreatDisplay && IRelationship( m_hEnemy ) == R_HT )
			{
				m_fCanThreatDisplay = FALSE;
				return GetScheduleOfType( SCHED_SQUID_SEECRAB );
			}
			else
			{
				return GetScheduleOfType( SCHED_WAKE_ANGRY );
			}
		}

		if ( HasConditions( bits_COND_SMELL_FOOD ) )
		{
			CSound *pSound;

			pSound = PBestScent();

			if ( pSound )
			{
				if ( !FInViewCone( &pSound->m_vecOrigin ) || !FVisible( pSound->m_vecOrigin ) )
				{
					return GetScheduleOfType( SCHED_SQUID_SNIFF_AND_EAT );
				}

				return GetScheduleOfType( SCHED_SQUID_EAT );
			}

			ClearConditions( bits_COND_SMELL_FOOD );
		}

		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
		{
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		}

		if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
		{
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
		}

		if ( HasConditions( bits_COND_CAN_MELEE_ATTACK2 ) )
		{
			return GetScheduleOfType( SCHED_MELEE_ATTACK2 );
		}

		return GetScheduleOfType( SCHED_CHASE_ENEMY );

		break;
	}
	}

	return CBaseMonster ::GetSchedule();
}

Schedule_t *CBullsquid ::GetScheduleOfType( int Type )
{
	switch ( Type )
	{
	case SCHED_RANGE_ATTACK1:
		return &slSquidRangeAttack1[0];
		break;
	case SCHED_SQUID_HURTHOP:
		return &slSquidHurtHop[0];
		break;
	case SCHED_SQUID_SEECRAB:
		return &slSquidSeeCrab[0];
		break;
	case SCHED_SQUID_EAT:
		return &slSquidEat[0];
		break;
	case SCHED_SQUID_SNIFF_AND_EAT:
		return &slSquidSniffAndEat[0];
		break;
	case SCHED_SQUID_WALLOW:
		return &slSquidWallow[0];
		break;
	case SCHED_CHASE_ENEMY:
		return &slSquidChaseEnemy[0];
		break;
	}

	return CBaseMonster ::GetScheduleOfType( Type );
}

void CBullsquid ::StartTask( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch ( pTask->iTask )
	{
	case TASK_MELEE_ATTACK2:
	{
		switch ( RANDOM_LONG( 0, 2 ) )
		{
		case 0:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_attackgrowl.wav", 1, ATTN_NORM );
			break;
		case 1:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_attackgrowl2.wav", 1, ATTN_NORM );
			break;
		case 2:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "bullchicken/bc_attackgrowl3.wav", 1, ATTN_NORM );
			break;
		}

		CBaseMonster ::StartTask( pTask );
		break;
	}
	case TASK_SQUID_HOPTURN:
	{
		SetActivity( ACT_HOP );
		MakeIdealYaw( m_vecEnemyLKP );
		break;
	}
	case TASK_GET_PATH_TO_ENEMY:
	{
		if ( BuildRoute( m_hEnemy->pev->origin, bits_MF_TO_ENEMY, m_hEnemy ) )
		{
			m_iTaskStatus = TASKSTATUS_COMPLETE;
		}
		else
		{
			ALERT( at_aiconsole, "GetPathToEnemy failed!!\n" );
			TaskFail();
		}
		break;
	}
	default:
	{
		CBaseMonster ::StartTask( pTask );
		break;
	}
	}
}

void CBullsquid ::RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_SQUID_HOPTURN:
	{
		MakeIdealYaw( m_vecEnemyLKP );
		ChangeYaw( pev->yaw_speed );

		if ( m_fSequenceFinished )
		{
			m_iTaskStatus = TASKSTATUS_COMPLETE;
		}
		break;
	}
	default:
	{
		CBaseMonster ::RunTask( pTask );
		break;
	}
	}
}

MONSTERSTATE CBullsquid ::GetIdealState( void )
{
	int iConditions;

	iConditions = IScheduleFlags();

	switch ( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:


		{
			if ( m_hEnemy != NULL && ( iConditions & bits_COND_LIGHT_DAMAGE || iConditions & bits_COND_HEAVY_DAMAGE ) && FClassnameIs( m_hEnemy->pev, "monster_headcrab" ) )
			{
				m_hEnemy            = NULL;
				m_IdealMonsterState = MONSTERSTATE_ALERT;
			}
			break;
		}
	}

	m_IdealMonsterState = CBaseMonster ::GetIdealState();

	return m_IdealMonsterState;
}

LINK_ENTITY_TO_CLASS( squidspit, CSquidSpit );

TYPEDESCRIPTION CSquidSpit::m_SaveData[] =
    {
        DEFINE_FIELD( CSquidSpit, m_maxFrame, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CSquidSpit, CBaseEntity );

void CSquidSpit::Spawn( void )
{
	pev->movetype  = MOVETYPE_FLY;
	pev->classname = MAKE_STRING( "squidspit" );

	pev->solid      = SOLID_BBOX;
	pev->rendermode = kRenderTransAlpha;
	pev->renderamt  = 255;

	SET_MODEL( ENT( pev ), "sprites/bigspit.spr" );
	pev->frame = 0;
	pev->scale = 0.5;

	UTIL_SetSize( pev, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );

	m_maxFrame = (float)MODEL_FRAMES( pev->modelindex ) - 1;
}

void CSquidSpit::Animate( void )
{
	pev->nextthink = gpGlobals->time + 0.1;

	if ( pev->frame++ )
	{
		if ( pev->frame > m_maxFrame )
		{
			pev->frame = 0;
		}
	}
}

void CSquidSpit::Shoot( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity )
{
	CSquidSpit *pSpit = GetClassPtr( (CSquidSpit *)NULL );
	pSpit->Spawn();

	UTIL_SetOrigin( pSpit->pev, vecStart );
	pSpit->pev->velocity = vecVelocity;
	pSpit->pev->owner    = ENT( pevOwner );

	pSpit->SetThink( &CSquidSpit::Animate );
	pSpit->pev->nextthink = gpGlobals->time + 0.1;

	if ( g_pGameRules )
	{
		g_pGameRules->OnEntitySpawned( pSpit );
	}
}

void CSquidSpit::Touch( CBaseEntity *pOther )
{
	TraceResult tr = UTIL_GetGlobalTrace();
	int iPitch;

	iPitch = RANDOM_FLOAT( 90, 110 );

	EMIT_SOUND_DYN( ENT( pev ), CHAN_VOICE, "bullchicken/bc_acid1.wav", 1, ATTN_NORM, 0, iPitch );

	switch ( RANDOM_LONG( 0, 1 ) )
	{
	case 0:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_spithit1.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	case 1:
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "bullchicken/bc_spithit2.wav", 1, ATTN_NORM, 0, iPitch );
		break;
	}

	if ( !pOther->pev->takedamage )
	{

		UTIL_TraceLine( pev->origin, pev->origin + pev->velocity * 10, dont_ignore_monsters, ENT( pev ), &tr );
		UTIL_DecalTrace( &tr, DECAL_SPIT1 + RANDOM_LONG( 0, 1 ) );

		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, tr.vecEndPos );
		WRITE_BYTE( TE_SPRITE_SPRAY );
		WRITE_COORD( tr.vecEndPos.x );
		WRITE_COORD( tr.vecEndPos.y );
		WRITE_COORD( tr.vecEndPos.z );
		WRITE_COORD( tr.vecPlaneNormal.x );
		WRITE_COORD( tr.vecPlaneNormal.y );
		WRITE_COORD( tr.vecPlaneNormal.z );
		WRITE_SHORT( iSquidSpitSprite );
		WRITE_BYTE( 5 );
		WRITE_BYTE( 30 );
		WRITE_BYTE( 80 );
		MESSAGE_END();
	}
	else
	{
		pOther->TakeDamage( pev, pev, gSkillData.bullsquidDmgSpit, DMG_GENERIC );
	}

	if ( g_pGameRules )
	{
		g_pGameRules->OnMonsterProjectileImpact( this, tr );
	}

	SetThink( &CSquidSpit::SUB_Remove );
	pev->nextthink = gpGlobals->time;
}
