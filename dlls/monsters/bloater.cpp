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

#include "monsters/bloater.h"

LINK_ENTITY_TO_CLASS( monster_bloater, CBloater );

int CBloater ::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}

void CBloater ::SetYawSpeed( void )
{
	int ys;

	ys = 120;

	pev->yaw_speed = ys;
}

int CBloater ::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	PainSound();
	return CBaseMonster::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CBloater ::PainSound( void )
{
}

void CBloater ::AlertSound( void )
{
}

void CBloater ::IdleSound( void )
{
}

void CBloater ::AttackSnd( void )
{
}

void CBloater ::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	switch ( pEvent->event )
	{
	case BLOATER_AE_ATTACK_MELEE1:
	{
		AttackSnd();
	}
	break;

	default:
		CBaseMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CBloater ::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/floater.mdl" );
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid    = SOLID_SLIDEBOX;
	pev->movetype = MOVETYPE_FLY;
	pev->spawnflags |= FL_FLY;
	m_bloodColor    = BLOOD_COLOR_GREEN;
	pev->health     = 40;
	pev->view_ofs   = VEC_VIEW;
	m_flFieldOfView = 0.5;
	m_MonsterState  = MONSTERSTATE_NONE;

	MonsterInit();
}

void CBloater ::Precache()
{
	PRECACHE_MODEL( "models/floater.mdl" );
}

