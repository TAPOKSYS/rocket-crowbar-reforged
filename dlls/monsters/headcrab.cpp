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
#include "core/game.h"
#include "gameplay/gamerules.h"

#define HC_AE_JUMPATTACK ( 2 )

Task_t tlHCRangeAttack1[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_WAIT_RANDOM, (float)0.5 },
};

Schedule_t slHCRangeAttack1[] =
    {
        { tlHCRangeAttack1,
          ARRAYSIZE( tlHCRangeAttack1 ),
          bits_COND_ENEMY_OCCLUDED |
              bits_COND_NO_AMMO_LOADED,
          0,
          "HCRangeAttack1" },
};

Task_t tlHCRangeAttack1Fast[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
};

Schedule_t slHCRangeAttack1Fast[] =
    {
        { tlHCRangeAttack1Fast,
          ARRAYSIZE( tlHCRangeAttack1Fast ),
          bits_COND_ENEMY_OCCLUDED |
              bits_COND_NO_AMMO_LOADED,
          0,
          "HCRAFast" },
};

#include "monsters/headcrab.h"

LINK_ENTITY_TO_CLASS( monster_headcrab, CHeadCrab );

DEFINE_CUSTOM_SCHEDULES( CHeadCrab ){
    slHCRangeAttack1,
    slHCRangeAttack1Fast,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHeadCrab, CBaseMonster );

const char *CHeadCrab::pIdleSounds[] =
    {
        "headcrab/hc_idle1.wav",
        "headcrab/hc_idle2.wav",
        "headcrab/hc_idle3.wav",
};
const char *CHeadCrab::pAlertSounds[] =
    {
        "headcrab/hc_alert1.wav",
};
const char *CHeadCrab::pPainSounds[] =
    {
        "headcrab/hc_pain1.wav",
        "headcrab/hc_pain2.wav",
        "headcrab/hc_pain3.wav",
};
const char *CHeadCrab::pAttackSounds[] =
    {
        "headcrab/hc_attack1.wav",
        "headcrab/hc_attack2.wav",
        "headcrab/hc_attack3.wav",
};

const char *CHeadCrab::pDeathSounds[] =
    {
        "headcrab/hc_die1.wav",
        "headcrab/hc_die2.wav",
};

const char *CHeadCrab::pBiteSounds[] =
    {
        "headcrab/hc_headbite.wav",
};

int CHeadCrab ::Classify( void )
{
	return CLASS_ALIEN_PREY;
}

Vector CHeadCrab ::Center( void )
{
	return Vector( pev->origin.x, pev->origin.y, pev->origin.z + 6 );
}

Vector CHeadCrab ::BodyTarget( const Vector &posSrc )
{
	return Center();
}

void CHeadCrab ::SetYawSpeed( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:
		ys = 30;
		break;
	case ACT_RUN:
	case ACT_WALK:
		ys = 20;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 60;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 30;
		break;
	default:
		ys = 30;
		break;
	}

	pev->yaw_speed = ys;
}

void CHeadCrab ::SetActivity( Activity NewActivity )
{
	CBaseMonster::SetActivity( NewActivity );

	if ( m_Activity == ACT_WALK || m_Activity == ACT_RUN )
	{
		float flSpeed = gSkillData.headcrabMoveSpeed;
		if ( g_pGameRules )
		{
			flSpeed = g_pGameRules->FlMonsterMoveSpeed( this, m_Activity, flSpeed );
		}
		pev->framerate = flSpeed;
	}
}

void CHeadCrab ::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch ( pEvent->event )
	{
	case HC_AE_JUMPATTACK:
	{
		ClearBits( pev->flags, FL_ONGROUND );

		UTIL_SetOrigin( pev, pev->origin + Vector( 0, 0, 1 ) );
		UTIL_MakeVectors( pev->angles );

		Vector vecJumpDir;
		if ( m_hEnemy != NULL )
		{
			float gravity = g_psv_gravity->value;
			if ( gravity <= 1 )
				gravity = 1;

			float height = ( m_hEnemy->pev->origin.z + m_hEnemy->pev->view_ofs.z - pev->origin.z );
			if ( height < 16 )
				height = 16;
			float speed = sqrt( 2 * gravity * height );
			float time  = speed / gravity;

			vecJumpDir = ( m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs - pev->origin );
			vecJumpDir = vecJumpDir * ( 1.0 / time );

			vecJumpDir.z = speed;

			float distance = vecJumpDir.Length();

			float flMaxJumpSpeed = gSkillData.headcrabJumpSpeed;
			if ( distance > flMaxJumpSpeed )
			{
				vecJumpDir = vecJumpDir * ( flMaxJumpSpeed / distance );
			}
		}
		else
		{
			vecJumpDir = Vector( gpGlobals->v_forward.x, gpGlobals->v_forward.y, gpGlobals->v_up.z ) * 350;
		}

		int iSound = RANDOM_LONG( 0, 2 );
		if ( iSound != 0 )
			EMIT_SOUND_DYN( edict(), CHAN_VOICE, pAttackSounds[iSound], GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );

		pev->velocity  = vecJumpDir;
		m_flNextAttack = gpGlobals->time + 2;
	}
	break;

	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CHeadCrab ::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/headcrab.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );

	pev->solid      = SOLID_SLIDEBOX;
	pev->movetype   = MOVETYPE_STEP;
	m_bloodColor    = BLOOD_COLOR_GREEN;
	pev->effects    = 0;
	pev->health     = gSkillData.headcrabHealth;
	pev->view_ofs   = Vector( 0, 0, 20 );
	pev->yaw_speed  = 5;
	m_flFieldOfView = 0.5;
	m_MonsterState  = MONSTERSTATE_NONE;

	MonsterInit();
}

void CHeadCrab ::Precache()
{
	PRECACHE_SOUND_ARRAY( pIdleSounds );
	PRECACHE_SOUND_ARRAY( pAlertSounds );
	PRECACHE_SOUND_ARRAY( pPainSounds );
	PRECACHE_SOUND_ARRAY( pAttackSounds );
	PRECACHE_SOUND_ARRAY( pDeathSounds );
	PRECACHE_SOUND_ARRAY( pBiteSounds );

	PRECACHE_MODEL( "models/headcrab.mdl" );
}

void CHeadCrab ::RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
	case TASK_RANGE_ATTACK2:
	{
		if ( m_fSequenceFinished )
		{
			TaskComplete();
			SetTouch( NULL );
			m_IdealActivity = ACT_IDLE;
		}
		break;
	}
	default:
	{
		CBaseMonster ::RunTask( pTask );
	}
	}
}

void CHeadCrab ::LeapTouch( CBaseEntity *pOther )
{
	if ( !pOther->pev->takedamage )
	{
		return;
	}

	if ( pOther->Classify() == Classify() )
	{
		return;
	}

	if ( !FBitSet( pev->flags, FL_ONGROUND ) )
	{
		EMIT_SOUND_DYN( edict(), CHAN_WEAPON, RANDOM_SOUND_ARRAY( pBiteSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );

		pOther->TakeDamage( pev, pev, GetDamageAmount(), DMG_SLASH );
	}

	SetTouch( NULL );
}

void CHeadCrab ::PrescheduleThink( void )
{
	if ( m_MonsterState == MONSTERSTATE_COMBAT && RANDOM_FLOAT( 0, 5 ) < 0.1 )
	{
		IdleSound();
	}
}

void CHeadCrab ::StartTask( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch ( pTask->iTask )
	{
	case TASK_RANGE_ATTACK1:
	{
		EMIT_SOUND_DYN( edict(), CHAN_WEAPON, pAttackSounds[0], GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
		m_IdealActivity = ACT_RANGE_ATTACK1;
		SetTouch( &CHeadCrab::LeapTouch );
		break;
	}
	default:
	{
		CBaseMonster ::StartTask( pTask );
	}
	}
}

BOOL CHeadCrab ::CheckRangeAttack1( float flDot, float flDist )
{
	if ( FBitSet( pev->flags, FL_ONGROUND ) && flDist <= gSkillData.headcrabAttackRange && flDot >= 0.65 )
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CHeadCrab ::CheckRangeAttack2( float flDot, float flDist )
{
	return FALSE;
}

int CHeadCrab ::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( bitsDamageType & DMG_ACID )
		flDamage = 0;

	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

#define CRAB_ATTN_IDLE (float)1.5
void CHeadCrab ::IdleSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pIdleSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

void CHeadCrab ::AlertSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pAlertSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

void CHeadCrab ::PainSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pPainSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

void CHeadCrab ::DeathSound( void )
{
	EMIT_SOUND_DYN( edict(), CHAN_VOICE, RANDOM_SOUND_ARRAY( pDeathSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );
}

Schedule_t *CHeadCrab ::GetScheduleOfType( int Type )
{
	switch ( Type )
	{
	case SCHED_RANGE_ATTACK1:
	{
		return &slHCRangeAttack1[0];
	}
	break;
	}

	return CBaseMonster::GetScheduleOfType( Type );
}

LINK_ENTITY_TO_CLASS( monster_babycrab, CBabyCrab );

void CBabyCrab ::Spawn( void )
{
	CHeadCrab::Spawn();
	SET_MODEL( ENT( pev ), "models/baby_headcrab.mdl" );
	pev->rendermode = kRenderTransTexture;
	pev->renderamt  = 192;
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );

	pev->health = gSkillData.headcrabHealth * 0.25;
}

void CBabyCrab ::Precache( void )
{
	PRECACHE_MODEL( "models/baby_headcrab.mdl" );
	CHeadCrab::Precache();
}

void CBabyCrab ::SetYawSpeed( void )
{
	pev->yaw_speed = 120;
}

BOOL CBabyCrab ::CheckRangeAttack1( float flDot, float flDist )
{
	if ( pev->flags & FL_ONGROUND )
	{
		if ( pev->groundentity && ( pev->groundentity->v.flags & ( FL_CLIENT | FL_MONSTER ) ) )
			return TRUE;

		const float flMaxRange = ( gSkillData.headcrabAttackRange > 0.0f ) ? ( 180.0f * ( gSkillData.headcrabAttackRange / 256.0f ) ) : 180.0f;
		if ( flDist <= flMaxRange && flDot >= 0.55 )
			return TRUE;
	}

	return FALSE;
}

Schedule_t *CBabyCrab ::GetScheduleOfType( int Type )
{
	switch ( Type )
	{
	case SCHED_FAIL:
		if ( m_hEnemy != NULL )
			return slHCRangeAttack1Fast;
		break;

	case SCHED_RANGE_ATTACK1:
	{
		return slHCRangeAttack1Fast;
	}
	break;
	}

	return CHeadCrab::GetScheduleOfType( Type );
}
