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
#include "core/plane.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "ai/schedule.h"
#include "core/animation.h"
#include "ai/squadmonster.h"
#include "weapons/weapon_base.h"
#include "ai/soundent.h"
#include "ai/talkmonster.h"
#include "systems/effects.h"
#include "customentity.h"
#include "gameplay/gamerules.h"

int g_fGruntQuestion;

extern DLL_GLOBAL int g_iSkillLevel;

#include "monsters/hgrunt.h"

LINK_ENTITY_TO_CLASS( monster_human_grunt, CHGrunt );

TYPEDESCRIPTION CHGrunt::m_SaveData[] =
    {
        DEFINE_FIELD( CHGrunt, m_flNextGrenadeCheck, FIELD_TIME ),
        DEFINE_FIELD( CHGrunt, m_flNextPainTime, FIELD_TIME ),
        DEFINE_FIELD( CHGrunt, m_vecTossVelocity, FIELD_VECTOR ),
        DEFINE_FIELD( CHGrunt, m_fThrowGrenade, FIELD_BOOLEAN ),
        DEFINE_FIELD( CHGrunt, m_fStanding, FIELD_BOOLEAN ),
        DEFINE_FIELD( CHGrunt, m_fFirstEncounter, FIELD_BOOLEAN ),
        DEFINE_FIELD( CHGrunt, m_cClipSize, FIELD_INTEGER ),
        DEFINE_FIELD( CHGrunt, m_voicePitch, FIELD_INTEGER ),
        DEFINE_FIELD( CHGrunt, m_iSentence, FIELD_INTEGER ),
};

IMPLEMENT_SAVERESTORE( CHGrunt, CSquadMonster );

const char *CHGrunt::pGruntSentences[] =
    {
        "HG_GREN",
        "HG_ALERT",
        "HG_MONSTER",
        "HG_COVER",
        "HG_THROW",
        "HG_CHARGE",
        "HG_TAUNT",
};

void CHGrunt ::SpeakSentence( void )
{
	if ( m_iSentence == HGRUNT_SENT_NONE )
	{
		return;
	}

	if ( FOkToSpeak() )
	{
		SENTENCEG_PlayRndSz( ENT( pev ), pGruntSentences[m_iSentence], HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
		JustSpoke();
	}
}

int CHGrunt::IRelationship( CBaseEntity *pTarget )
{
	if ( FClassnameIs( pTarget->pev, "monster_alien_grunt" ) || ( FClassnameIs( pTarget->pev, "monster_gargantua" ) ) )
	{
		return R_NM;
	}

	return CSquadMonster::IRelationship( pTarget );
}

void CHGrunt ::GibMonster( void )
{
	Vector vecGunPos;
	Vector vecGunAngles;

	if ( GetBodygroup( 2 ) != 2 )
	{
		GetAttachment( 0, vecGunPos, vecGunAngles );

		CBaseEntity *pGun;
		if ( FBitSet( pev->weapons, HGRUNT_SHOTGUN ) )
		{
			pGun = DropItem( "weapon_shotgun", vecGunPos, vecGunAngles );
		}
		else
		{
			pGun = DropItem( "weapon_9mmAR", vecGunPos, vecGunAngles );
		}
		if ( pGun )
		{
			pGun->pev->velocity  = Vector( RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( 200, 300 ) );
			pGun->pev->avelocity = Vector( 0, RANDOM_FLOAT( 200, 400 ), 0 );
		}

		if ( FBitSet( pev->weapons, HGRUNT_GRENADELAUNCHER ) )
		{
			pGun = DropItem( "ammo_ARgrenades", vecGunPos, vecGunAngles );
			if ( pGun )
			{
				pGun->pev->velocity  = Vector( RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( -100, 100 ), RANDOM_FLOAT( 200, 300 ) );
				pGun->pev->avelocity = Vector( 0, RANDOM_FLOAT( 200, 400 ), 0 );
			}
		}
	}

	CBaseMonster ::GibMonster();
}

int CHGrunt ::ISoundMask( void )
{
	return bits_SOUND_WORLD |
	       bits_SOUND_COMBAT |
	       bits_SOUND_PLAYER |
	       bits_SOUND_DANGER;
}

BOOL CHGrunt ::FOkToSpeak( void )
{
	if ( gpGlobals->time <= CTalkMonster::g_talkWaitTime )
		return FALSE;

	if ( pev->spawnflags & SF_MONSTER_GAG )
	{
		if ( m_MonsterState != MONSTERSTATE_COMBAT )
		{
			return FALSE;
		}
	}


	return TRUE;
}

void CHGrunt ::JustSpoke( void )
{
	CTalkMonster::g_talkWaitTime = gpGlobals->time + RANDOM_FLOAT( 1.5, 2.0 );
	m_iSentence                  = HGRUNT_SENT_NONE;
}

void CHGrunt ::PrescheduleThink( void )
{
	if ( InSquad() && m_hEnemy != NULL )
	{
		if ( HasConditions( bits_COND_SEE_ENEMY ) )
		{
			MySquadLeader()->m_flLastEnemySightTime = gpGlobals->time;
		}
		else
		{
			if ( gpGlobals->time - MySquadLeader()->m_flLastEnemySightTime > 5 )
			{
				MySquadLeader()->m_fEnemyEluded = TRUE;
			}
		}
	}
}

BOOL CHGrunt ::FCanCheckAttacks( void )
{
	if ( !HasConditions( bits_COND_ENEMY_TOOFAR ) )
	{
		return TRUE;
	}
	else
	{
		return FALSE;
	}
}

BOOL CHGrunt ::CheckMeleeAttack1( float flDot, float flDist )
{
	CBaseMonster *pEnemy;

	if ( m_hEnemy != NULL )
	{
		pEnemy = m_hEnemy->MyMonsterPointer();

		if ( !pEnemy )
		{
			return FALSE;
		}
	}

	if ( flDist <= 64 && flDot >= 0.7 &&
	     pEnemy->Classify() != CLASS_ALIEN_BIOWEAPON &&
	     pEnemy->Classify() != CLASS_PLAYER_BIOWEAPON )
	{
		return TRUE;
	}
	return FALSE;
}

BOOL CHGrunt ::CheckRangeAttack1( float flDot, float flDist )
{
	if ( !HasConditions( bits_COND_ENEMY_OCCLUDED ) && flDist <= 2048 && flDot >= 0.5 && NoFriendlyFire() )
	{
		TraceResult tr;

		if ( !m_hEnemy->IsPlayer() && flDist <= 64 )
		{
			return FALSE;
		}

		Vector vecSrc = GetGunPosition();

		UTIL_TraceLine( vecSrc, m_hEnemy->BodyTarget( vecSrc ), ignore_monsters, ignore_glass, ENT( pev ), &tr );

		if ( tr.flFraction == 1.0 )
		{
			return TRUE;
		}
	}

	return FALSE;
}

BOOL CHGrunt ::CheckRangeAttack2( float flDot, float flDist )
{
	if ( !FBitSet( pev->weapons, ( HGRUNT_HANDGRENADE | HGRUNT_GRENADELAUNCHER ) ) )
	{
		return FALSE;
	}

	if ( m_flGroundSpeed != 0 )
	{
		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	if ( gpGlobals->time < m_flNextGrenadeCheck )
	{
		return m_fThrowGrenade;
	}

	if ( !FBitSet( m_hEnemy->pev->flags, FL_ONGROUND ) && m_hEnemy->pev->waterlevel == 0 && m_vecEnemyLKP.z > pev->absmax.z )
	{
		m_fThrowGrenade = FALSE;
		return m_fThrowGrenade;
	}

	Vector vecTarget;

	if ( FBitSet( pev->weapons, HGRUNT_HANDGRENADE ) )
	{
		if ( RANDOM_LONG( 0, 1 ) )
		{
			vecTarget = Vector( m_hEnemy->pev->origin.x, m_hEnemy->pev->origin.y, m_hEnemy->pev->absmin.z );
		}
		else
		{
			vecTarget = m_vecEnemyLKP;
		}
	}
	else
	{
		vecTarget = m_vecEnemyLKP + ( m_hEnemy->BodyTarget( pev->origin ) - m_hEnemy->pev->origin );
		if ( HasConditions( bits_COND_SEE_ENEMY ) )
			vecTarget = vecTarget + ( ( vecTarget - pev->origin ).Length() / gSkillData.hgruntGrenadeSpeed ) * m_hEnemy->pev->velocity;
	}

	const auto ApplyGrenadeDelay = [this]( float flDefaultDelay ) -> float {
		if ( g_pGameRules )
		{
			return g_pGameRules->FlMonsterGrenadeCheckDelay( this, flDefaultDelay );
		}
		return flDefaultDelay;
	};

	if ( InSquad() )
	{
		if ( SquadMemberInRange( vecTarget, 256 ) )
		{
			m_flNextGrenadeCheck = gpGlobals->time + ApplyGrenadeDelay( 1.0f );
			m_fThrowGrenade      = FALSE;
		}
	}

	if ( ( vecTarget - pev->origin ).Length2D() <= 256 )
	{
		m_flNextGrenadeCheck = gpGlobals->time + ApplyGrenadeDelay( 1.0f );
		m_fThrowGrenade      = FALSE;
		return m_fThrowGrenade;
	}

	if ( FBitSet( pev->weapons, HGRUNT_HANDGRENADE ) )
	{
		Vector vecToss = VecCheckToss( pev, GetGunPosition(), vecTarget, 0.5 );

		if ( vecToss != g_vecZero )
		{
			m_vecTossVelocity = vecToss;

			m_fThrowGrenade = TRUE;
			m_flNextGrenadeCheck = gpGlobals->time;
		}
		else
		{
			m_fThrowGrenade = FALSE;
			m_flNextGrenadeCheck = gpGlobals->time + ApplyGrenadeDelay( 1.0f );
		}
	}
	else
	{
		Vector vecToss = VecCheckThrow( pev, GetGunPosition(), vecTarget, gSkillData.hgruntGrenadeSpeed, 0.5 );

		if ( vecToss != g_vecZero )
		{
			m_vecTossVelocity = vecToss;

			m_fThrowGrenade = TRUE;
			m_flNextGrenadeCheck = gpGlobals->time + ApplyGrenadeDelay( 0.3f );
		}
		else
		{
			m_fThrowGrenade = FALSE;
			m_flNextGrenadeCheck = gpGlobals->time + ApplyGrenadeDelay( 1.0f );
		}
	}

	return m_fThrowGrenade;
}

void CHGrunt ::TraceAttack( entvars_t *pevAttacker, float flDamage, Vector vecDir, TraceResult *ptr, int bitsDamageType )
{
	if ( ptr->iHitgroup == 11 )
	{
		if ( GetBodygroup( 1 ) == HEAD_GRUNT && ( bitsDamageType & ( DMG_BULLET | DMG_SLASH | DMG_BLAST | DMG_CLUB ) ) )
		{
			flDamage -= 20;
			if ( flDamage <= 0 )
			{
				UTIL_Ricochet( ptr->vecEndPos, 1.0 );
				flDamage = 0.01;
			}
		}
		ptr->iHitgroup = HITGROUP_HEAD;
	}
	CSquadMonster::TraceAttack( pevAttacker, flDamage, vecDir, ptr, bitsDamageType );
}

int CHGrunt ::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	Forget( bits_MEMORY_INCOVER );

	return CSquadMonster ::TakeDamage( pevInflictor, pevAttacker, flDamage, bitsDamageType );
}

void CHGrunt ::SetYawSpeed( void )
{
	int ys;

	switch ( m_Activity )
	{
	case ACT_IDLE:
		ys = 150;
		break;
	case ACT_RUN:
		ys = 150;
		break;
	case ACT_WALK:
		ys = 180;
		break;
	case ACT_RANGE_ATTACK1:
		ys = 120;
		break;
	case ACT_RANGE_ATTACK2:
		ys = 120;
		break;
	case ACT_MELEE_ATTACK1:
		ys = 120;
		break;
	case ACT_MELEE_ATTACK2:
		ys = 120;
		break;
	case ACT_TURN_LEFT:
	case ACT_TURN_RIGHT:
		ys = 180;
		break;
	case ACT_GLIDE:
	case ACT_FLY:
		ys = 30;
		break;
	default:
		ys = 90;
		break;
	}

	pev->yaw_speed = ys;
}

void CHGrunt ::IdleSound( void )
{
	if ( FOkToSpeak() && ( g_fGruntQuestion || RANDOM_LONG( 0, 1 ) ) )
	{
		if ( !g_fGruntQuestion )
		{
			switch ( RANDOM_LONG( 0, 2 ) )
			{
			case 0:
				SENTENCEG_PlayRndSz( ENT( pev ), "HG_CHECK", HGRUNT_SENTENCE_VOLUME, ATTN_NORM, 0, m_voicePitch );
				g_fGruntQuestion = 1;
				break;
			case 1:
				SENTENCEG_PlayRndSz( ENT( pev ), "HG_QUEST", HGRUNT_SENTENCE_VOLUME, ATTN_NORM, 0, m_voicePitch );
				g_fGruntQuestion = 2;
				break;
			case 2:
				SENTENCEG_PlayRndSz( ENT( pev ), "HG_IDLE", HGRUNT_SENTENCE_VOLUME, ATTN_NORM, 0, m_voicePitch );
				break;
			}
		}
		else
		{
			switch ( g_fGruntQuestion )
			{
			case 1:
				SENTENCEG_PlayRndSz( ENT( pev ), "HG_CLEAR", HGRUNT_SENTENCE_VOLUME, ATTN_NORM, 0, m_voicePitch );
				break;
			case 2:
				SENTENCEG_PlayRndSz( ENT( pev ), "HG_ANSWER", HGRUNT_SENTENCE_VOLUME, ATTN_NORM, 0, m_voicePitch );
				break;
			}
			g_fGruntQuestion = 0;
		}
		JustSpoke();
	}
}

void CHGrunt ::CheckAmmo( void )
{
	if ( m_cAmmoLoaded <= 0 )
	{
		SetConditions( bits_COND_NO_AMMO_LOADED );
	}
}

int CHGrunt ::Classify( void )
{
	return CLASS_HUMAN_MILITARY;
}

CBaseEntity *CHGrunt ::Kick( void )
{
	TraceResult tr;

	UTIL_MakeVectors( pev->angles );
	Vector vecStart = pev->origin;
	vecStart.z += pev->size.z * 0.5;
	Vector vecEnd = vecStart + ( gpGlobals->v_forward * 70 );

	UTIL_TraceHull( vecStart, vecEnd, dont_ignore_monsters, head_hull, ENT( pev ), &tr );

	if ( tr.pHit )
	{
		CBaseEntity *pEntity = CBaseEntity::Instance( tr.pHit );
		return pEntity;
	}

	return NULL;
}


Vector CHGrunt ::GetGunPosition()
{
	if ( m_fStanding )
	{
		return pev->origin + Vector( 0, 0, 60 );
	}
	else
	{
		return pev->origin + Vector( 0, 0, 48 );
	}
}

void CHGrunt ::Shoot( void )
{
	if ( m_hEnemy == NULL )
	{
		return;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir    = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) + gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
	EjectBrass( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iBrassShell, TE_BOUNCE_SHELL );
	FireBullets( 1, vecShootOrigin, vecShootDir, VECTOR_CONE_10DEGREES, 2048, BULLET_MONSTER_MP5 );

	pev->effects |= EF_MUZZLEFLASH;

	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
}

void CHGrunt ::Shotgun( void )
{
	if ( m_hEnemy == NULL )
	{
		return;
	}

	Vector vecShootOrigin = GetGunPosition();
	Vector vecShootDir    = ShootAtEnemy( vecShootOrigin );

	UTIL_MakeVectors( pev->angles );

	Vector vecShellVelocity = gpGlobals->v_right * RANDOM_FLOAT( 40, 90 ) + gpGlobals->v_up * RANDOM_FLOAT( 75, 200 ) + gpGlobals->v_forward * RANDOM_FLOAT( -40, 40 );
	EjectBrass( vecShootOrigin - vecShootDir * 24, vecShellVelocity, pev->angles.y, m_iShotgunShell, TE_BOUNCE_SHOTSHELL );
	FireBullets( gSkillData.hgruntShotgunPellets, vecShootOrigin, vecShootDir, VECTOR_CONE_15DEGREES, 2048, BULLET_PLAYER_BUCKSHOT, 0 );

	pev->effects |= EF_MUZZLEFLASH;

	m_cAmmoLoaded--;

	Vector angDir = UTIL_VecToAngles( vecShootDir );
	SetBlending( 0, angDir.x );
}

void CHGrunt ::HandleAnimEvent( MonsterEvent_t *pEvent )
{
	Vector vecShootDir;
	Vector vecShootOrigin;

	switch ( pEvent->event )
	{
	case HGRUNT_AE_DROP_GUN:
	{
		Vector vecGunPos;
		Vector vecGunAngles;

		GetAttachment( 0, vecGunPos, vecGunAngles );

		SetBodygroup( GUN_GROUP, GUN_NONE );

		if ( FBitSet( pev->weapons, HGRUNT_SHOTGUN ) )
		{
			DropItem( "weapon_shotgun", vecGunPos, vecGunAngles );
		}
		else
		{
			DropItem( "weapon_9mmAR", vecGunPos, vecGunAngles );
		}
		if ( FBitSet( pev->weapons, HGRUNT_GRENADELAUNCHER ) )
		{
			DropItem( "ammo_ARgrenades", BodyTarget( pev->origin ), vecGunAngles );
		}
	}
	break;

	case HGRUNT_AE_RELOAD:
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "hgrunt/gr_reload1.wav", 1, ATTN_NORM );
		m_cAmmoLoaded = m_cClipSize;
		ClearConditions( bits_COND_NO_AMMO_LOADED );
		break;

	case HGRUNT_AE_GREN_TOSS:
	{
		UTIL_MakeVectors( pev->angles );
		CGrenade::ShootTimed( pev, GetGunPosition(), m_vecTossVelocity, 3.5 );

		m_fThrowGrenade = FALSE;
		float flDelay   = 6.0f;
		if ( g_pGameRules )
		{
			flDelay = g_pGameRules->FlMonsterGrenadeCheckDelay( this, flDelay );
		}
		m_flNextGrenadeCheck = gpGlobals->time + flDelay;
	}
	break;

	case HGRUNT_AE_GREN_LAUNCH:
	{
		EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/glauncher.wav", 0.8, ATTN_NORM );
		CGrenade::ShootContact( pev, GetGunPosition(), m_vecTossVelocity );
		m_fThrowGrenade = FALSE;
		float flDelay   = ( g_iSkillLevel == SKILL_HARD ) ? RANDOM_FLOAT( 2, 5 ) : 6.0f;
		if ( g_pGameRules )
		{
			flDelay = g_pGameRules->FlMonsterGrenadeCheckDelay( this, flDelay );
		}
		m_flNextGrenadeCheck = gpGlobals->time + flDelay;
	}
	break;

	case HGRUNT_AE_GREN_DROP:
	{
		UTIL_MakeVectors( pev->angles );
		CGrenade::ShootTimed( pev, pev->origin + gpGlobals->v_forward * 17 - gpGlobals->v_right * 27 + gpGlobals->v_up * 6, g_vecZero, 3 );
	}
	break;

	case HGRUNT_AE_BURST1:
	{
		if ( FBitSet( pev->weapons, HGRUNT_9MMAR ) )
		{
			Shoot();

			if ( RANDOM_LONG( 0, 1 ) )
			{
				EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "hgrunt/gr_mgun1.wav", 1, ATTN_NORM );
			}
			else
			{
				EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "hgrunt/gr_mgun2.wav", 1, ATTN_NORM );
			}
		}
		else
		{
			Shotgun();

			EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/sbarrel1.wav", 1, ATTN_NORM );
		}

		CSoundEnt::InsertSound( bits_SOUND_COMBAT, pev->origin, 384, 0.3 );
	}
	break;

	case HGRUNT_AE_BURST2:
	case HGRUNT_AE_BURST3:
		Shoot();
		break;

	case HGRUNT_AE_KICK:
	{
		CBaseEntity *pHurt = Kick();

		if ( pHurt )
		{
			UTIL_MakeVectors( pev->angles );
			pHurt->pev->punchangle.x = 15;
			pHurt->pev->velocity     = pHurt->pev->velocity + gpGlobals->v_forward * 100 + gpGlobals->v_up * 50;
			pHurt->TakeDamage( pev, pev, gSkillData.hgruntDmgKick, DMG_CLUB );
		}
	}
	break;

	case HGRUNT_AE_CAUGHT_ENEMY:
	{
		if ( FOkToSpeak() )
		{
			SENTENCEG_PlayRndSz( ENT( pev ), "HG_ALERT", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
			JustSpoke();
		}
	}

	default:
		CSquadMonster::HandleAnimEvent( pEvent );
		break;
	}
}

void CHGrunt ::Spawn()
{
	Precache();

	SET_MODEL( ENT( pev ), "models/hgrunt.mdl" );
	UTIL_SetSize( pev, VEC_HUMAN_HULL_MIN, VEC_HUMAN_HULL_MAX );

	pev->solid           = SOLID_SLIDEBOX;
	pev->movetype        = MOVETYPE_STEP;
	m_bloodColor         = BLOOD_COLOR_RED;
	pev->effects         = 0;
	pev->health          = gSkillData.hgruntHealth;
	m_flFieldOfView      = 0.2;
	m_MonsterState       = MONSTERSTATE_NONE;
	m_flNextGrenadeCheck = gpGlobals->time + 1;
	m_flNextPainTime     = gpGlobals->time;
	m_iSentence          = HGRUNT_SENT_NONE;

	m_afCapability = bits_CAP_SQUAD | bits_CAP_TURN_HEAD | bits_CAP_DOORS_GROUP;

	m_fEnemyEluded    = FALSE;
	m_fFirstEncounter = TRUE;

	m_HackedGunPos = Vector( 0, 0, 55 );

	if ( pev->weapons == 0 )
	{
		pev->weapons = HGRUNT_9MMAR | HGRUNT_HANDGRENADE;
	}

	if ( FBitSet( pev->weapons, HGRUNT_SHOTGUN ) )
	{
		SetBodygroup( GUN_GROUP, GUN_SHOTGUN );
		m_cClipSize = 8;
	}
	else
	{
		m_cClipSize = GRUNT_CLIP_SIZE;
	}
	m_cAmmoLoaded = m_cClipSize;

	if ( RANDOM_LONG( 0, 99 ) < 80 )
		pev->skin = 0;
	else
		pev->skin = 1;

	if ( FBitSet( pev->weapons, HGRUNT_SHOTGUN ) )
	{
		SetBodygroup( HEAD_GROUP, HEAD_SHOTGUN );
	}
	else if ( FBitSet( pev->weapons, HGRUNT_GRENADELAUNCHER ) )
	{
		SetBodygroup( HEAD_GROUP, HEAD_M203 );
		pev->skin = 1;
	}

	CTalkMonster::g_talkWaitTime = 0;

	MonsterInit();
}

void CHGrunt ::Precache()
{
	PRECACHE_MODEL( "models/hgrunt.mdl" );

	PRECACHE_SOUND( "hgrunt/gr_mgun1.wav" );
	PRECACHE_SOUND( "hgrunt/gr_mgun2.wav" );

	PRECACHE_SOUND( "hgrunt/gr_die1.wav" );
	PRECACHE_SOUND( "hgrunt/gr_die2.wav" );
	PRECACHE_SOUND( "hgrunt/gr_die3.wav" );

	PRECACHE_SOUND( "hgrunt/gr_pain1.wav" );
	PRECACHE_SOUND( "hgrunt/gr_pain2.wav" );
	PRECACHE_SOUND( "hgrunt/gr_pain3.wav" );
	PRECACHE_SOUND( "hgrunt/gr_pain4.wav" );
	PRECACHE_SOUND( "hgrunt/gr_pain5.wav" );

	PRECACHE_SOUND( "hgrunt/gr_reload1.wav" );

	PRECACHE_SOUND( "weapons/glauncher.wav" );

	PRECACHE_SOUND( "weapons/sbarrel1.wav" );

	PRECACHE_SOUND( "zombie/claw_miss2.wav" );

	if ( RANDOM_LONG( 0, 1 ) )
		m_voicePitch = 109 + RANDOM_LONG( 0, 7 );
	else
		m_voicePitch = 100;

	m_iBrassShell   = PRECACHE_MODEL( "models/shell.mdl" );
	m_iShotgunShell = PRECACHE_MODEL( "models/shotgunshell.mdl" );
}

void CHGrunt ::StartTask( Task_t *pTask )
{
	m_iTaskStatus = TASKSTATUS_RUNNING;

	switch ( pTask->iTask )
	{
	case TASK_GRUNT_CHECK_FIRE:
		if ( !NoFriendlyFire() )
		{
			SetConditions( bits_COND_GRUNT_NOFIRE );
		}
		TaskComplete();
		break;

	case TASK_GRUNT_SPEAK_SENTENCE:
		SpeakSentence();
		TaskComplete();
		break;

	case TASK_WALK_PATH:
	case TASK_RUN_PATH:
		Forget( bits_MEMORY_INCOVER );
		CSquadMonster ::StartTask( pTask );
		break;

	case TASK_RELOAD:
		m_IdealActivity = ACT_RELOAD;
		break;

	case TASK_GRUNT_FACE_TOSS_DIR:
		break;

	case TASK_FACE_IDEAL:
	case TASK_FACE_ENEMY:
		CSquadMonster ::StartTask( pTask );
		if ( pev->movetype == MOVETYPE_FLY )
		{
			m_IdealActivity = ACT_GLIDE;
		}
		break;

	case TASK_WAIT:
	case TASK_WAIT_FACE_ENEMY:
	{
		float flWait = pTask->flData;
		if ( g_pGameRules )
		{
			flWait = g_pGameRules->FlMonsterWaitTime( this, flWait );
		}
		m_flWaitFinished = gpGlobals->time + flWait;
		break;
	}

	default:
		CSquadMonster ::StartTask( pTask );
		break;
	}
}

void CHGrunt ::RunTask( Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_GRUNT_FACE_TOSS_DIR:
	{
		MakeIdealYaw( pev->origin + m_vecTossVelocity * 64 );
		ChangeYaw( pev->yaw_speed );

		if ( FacingIdeal() )
		{
			m_iTaskStatus = TASKSTATUS_COMPLETE;
		}
		break;
	}
	default:
	{
		CSquadMonster ::RunTask( pTask );
		break;
	}
	}
}

void CHGrunt ::PainSound( void )
{
	if ( gpGlobals->time > m_flNextPainTime )
	{
		switch ( RANDOM_LONG( 0, 6 ) )
		{
		case 0:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_pain3.wav", 1, ATTN_NORM );
			break;
		case 1:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_pain4.wav", 1, ATTN_NORM );
			break;
		case 2:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_pain5.wav", 1, ATTN_NORM );
			break;
		case 3:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_pain1.wav", 1, ATTN_NORM );
			break;
		case 4:
			EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_pain2.wav", 1, ATTN_NORM );
			break;
		}

		m_flNextPainTime = gpGlobals->time + 1;
	}
}

void CHGrunt ::DeathSound( void )
{
	switch ( RANDOM_LONG( 0, 2 ) )
	{
	case 0:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_die1.wav", 1, ATTN_IDLE );
		break;
	case 1:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_die2.wav", 1, ATTN_IDLE );
		break;
	case 2:
		EMIT_SOUND( ENT( pev ), CHAN_VOICE, "hgrunt/gr_die3.wav", 1, ATTN_IDLE );
		break;
	}
}


Task_t tlGruntFail[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
        { TASK_WAIT, (float)2 },
        { TASK_WAIT_PVS, (float)0 },
};

Schedule_t slGruntFail[] =
    {
        { tlGruntFail,
          ARRAYSIZE( tlGruntFail ),
          bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2 |
              bits_COND_CAN_MELEE_ATTACK1 |
              bits_COND_CAN_MELEE_ATTACK2,
          0,
          "Grunt Fail" },
};

Task_t tlGruntCombatFail[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
        { TASK_WAIT_FACE_ENEMY, (float)2 },
        { TASK_WAIT_PVS, (float)0 },
};

Schedule_t slGruntCombatFail[] =
    {
        { tlGruntCombatFail,
          ARRAYSIZE( tlGruntCombatFail ),
          bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2,
          0,
          "Grunt Combat Fail" },
};

Task_t tlGruntVictoryDance[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_WAIT, (float)1.5 },
        { TASK_GET_PATH_TO_ENEMY_CORPSE, (float)0 },
        { TASK_WALK_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_VICTORY_DANCE },
};

Schedule_t slGruntVictoryDance[] =
    {
        { tlGruntVictoryDance,
          ARRAYSIZE( tlGruntVictoryDance ),
          bits_COND_NEW_ENEMY |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE,
          0,
          "GruntVictoryDance" },
};

Task_t tlGruntEstablishLineOfFire[] =
    {
        { TASK_SET_FAIL_SCHEDULE, (float)SCHED_GRUNT_ELOF_FAIL },
        { TASK_GET_PATH_TO_ENEMY, (float)0 },
        { TASK_GRUNT_SPEAK_SENTENCE, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
};

Schedule_t slGruntEstablishLineOfFire[] =
    {
        { tlGruntEstablishLineOfFire,
          ARRAYSIZE( tlGruntEstablishLineOfFire ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_MELEE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2 |
              bits_COND_CAN_MELEE_ATTACK2 |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER,
          "GruntEstablishLineOfFire" },
};

Task_t tlGruntFoundEnemy[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_PLAY_SEQUENCE_FACE_ENEMY, (float)ACT_SIGNAL1 },
};

Schedule_t slGruntFoundEnemy[] =
    {
        { tlGruntFoundEnemy,
          ARRAYSIZE( tlGruntFoundEnemy ),
          bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER,
          "GruntFoundEnemy" },
};

Task_t tlGruntCombatFace1[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_WAIT, (float)1.5 },
        { TASK_SET_SCHEDULE, (float)SCHED_GRUNT_SWEEP },
};

Schedule_t slGruntCombatFace[] =
    {
        { tlGruntCombatFace1,
          ARRAYSIZE( tlGruntCombatFace1 ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2,
          0,
          "Combat Face" },
};

Task_t tlGruntSignalSuppress[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_PLAY_SEQUENCE_FACE_ENEMY, (float)ACT_SIGNAL2 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
};

Schedule_t slGruntSignalSuppress[] =
    {
        { tlGruntSignalSuppress,
          ARRAYSIZE( tlGruntSignalSuppress ),
          bits_COND_ENEMY_DEAD |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_HEAR_SOUND |
              bits_COND_GRUNT_NOFIRE |
              bits_COND_NO_AMMO_LOADED,

          bits_SOUND_DANGER,
          "SignalSuppress" },
};

Task_t tlGruntSuppress[] =
    {
        { TASK_STOP_MOVING, 0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
};

Schedule_t slGruntSuppress[] =
    {
        { tlGruntSuppress,
          ARRAYSIZE( tlGruntSuppress ),
          bits_COND_ENEMY_DEAD |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_HEAR_SOUND |
              bits_COND_GRUNT_NOFIRE |
              bits_COND_NO_AMMO_LOADED,

          bits_SOUND_DANGER,
          "Suppress" },
};

Task_t tlGruntWaitInCover[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_SET_ACTIVITY, (float)ACT_IDLE },
        { TASK_WAIT_FACE_ENEMY, (float)1 },
};

Schedule_t slGruntWaitInCover[] =
    {
        { tlGruntWaitInCover,
          ARRAYSIZE( tlGruntWaitInCover ),
          bits_COND_NEW_ENEMY |
              bits_COND_HEAR_SOUND |
              bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2 |
              bits_COND_CAN_MELEE_ATTACK1 |
              bits_COND_CAN_MELEE_ATTACK2,

          bits_SOUND_DANGER,
          "GruntWaitInCover" },
};

Task_t tlGruntTakeCover1[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_SET_FAIL_SCHEDULE, (float)SCHED_GRUNT_TAKECOVER_FAILED },
        { TASK_WAIT, (float)0.2 },
        { TASK_FIND_COVER_FROM_ENEMY, (float)0 },
        { TASK_GRUNT_SPEAK_SENTENCE, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
        { TASK_SET_SCHEDULE, (float)SCHED_GRUNT_WAIT_FACE_ENEMY },
};

Schedule_t slGruntTakeCover[] =
    {
        { tlGruntTakeCover1,
          ARRAYSIZE( tlGruntTakeCover1 ),
          0,
          0,
          "TakeCover" },
};

Task_t tlGruntGrenadeCover1[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FIND_COVER_FROM_ENEMY, (float)99 },
        { TASK_FIND_FAR_NODE_COVER_FROM_ENEMY, (float)384 },
        { TASK_PLAY_SEQUENCE, (float)ACT_SPECIAL_ATTACK1 },
        { TASK_CLEAR_MOVE_WAIT, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_SET_SCHEDULE, (float)SCHED_GRUNT_WAIT_FACE_ENEMY },
};

Schedule_t slGruntGrenadeCover[] =
    {
        { tlGruntGrenadeCover1,
          ARRAYSIZE( tlGruntGrenadeCover1 ),
          0,
          0,
          "GrenadeCover" },
};

Task_t tlGruntTossGrenadeCover1[] =
    {
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_RANGE_ATTACK2, (float)0 },
        { TASK_SET_SCHEDULE, (float)SCHED_TAKE_COVER_FROM_ENEMY },
};

Schedule_t slGruntTossGrenadeCover[] =
    {
        { tlGruntTossGrenadeCover1,
          ARRAYSIZE( tlGruntTossGrenadeCover1 ),
          0,
          0,
          "TossGrenadeCover" },
};

Task_t tlGruntTakeCoverFromBestSound[] =
    {
        { TASK_SET_FAIL_SCHEDULE, (float)SCHED_COWER },
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FIND_COVER_FROM_BEST_SOUND, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
        { TASK_TURN_LEFT, (float)179 },
};

Schedule_t slGruntTakeCoverFromBestSound[] =
    {
        { tlGruntTakeCoverFromBestSound,
          ARRAYSIZE( tlGruntTakeCoverFromBestSound ),
          0,
          0,
          "GruntTakeCoverFromBestSound" },
};

Task_t tlGruntHideReload[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_SET_FAIL_SCHEDULE, (float)SCHED_RELOAD },
        { TASK_FIND_COVER_FROM_ENEMY, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_REMEMBER, (float)bits_MEMORY_INCOVER },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_RELOAD },
};

Schedule_t slGruntHideReload[] =
    {
        { tlGruntHideReload,
          ARRAYSIZE( tlGruntHideReload ),
          bits_COND_HEAVY_DAMAGE |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER,
          "GruntHideReload" } };

Task_t tlGruntSweep[] =
    {
        { TASK_TURN_LEFT, (float)179 },
        { TASK_WAIT, (float)1 },
        { TASK_TURN_LEFT, (float)179 },
        { TASK_WAIT, (float)1 },
};

Schedule_t slGruntSweep[] =
    {
        { tlGruntSweep,
          ARRAYSIZE( tlGruntSweep ),

          bits_COND_NEW_ENEMY |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_CAN_RANGE_ATTACK1 |
              bits_COND_CAN_RANGE_ATTACK2 |
              bits_COND_HEAR_SOUND,

          bits_SOUND_WORLD |
              bits_SOUND_DANGER |
              bits_SOUND_PLAYER,

          "Grunt Sweep" },
};

Task_t tlGruntRangeAttack1A[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_PLAY_SEQUENCE_FACE_ENEMY, (float)ACT_CROUCH },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
};

Schedule_t slGruntRangeAttack1A[] =
    {
        { tlGruntRangeAttack1A,
          ARRAYSIZE( tlGruntRangeAttack1A ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_ENEMY_OCCLUDED |
              bits_COND_HEAR_SOUND |
              bits_COND_GRUNT_NOFIRE |
              bits_COND_NO_AMMO_LOADED,

          bits_SOUND_DANGER,
          "Range Attack1A" },
};

Task_t tlGruntRangeAttack1B[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_PLAY_SEQUENCE_FACE_ENEMY, (float)ACT_IDLE_ANGRY },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_GRUNT_CHECK_FIRE, (float)0 },
        { TASK_RANGE_ATTACK1, (float)0 },
};

Schedule_t slGruntRangeAttack1B[] =
    {
        { tlGruntRangeAttack1B,
          ARRAYSIZE( tlGruntRangeAttack1B ),
          bits_COND_NEW_ENEMY |
              bits_COND_ENEMY_DEAD |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_ENEMY_OCCLUDED |
              bits_COND_NO_AMMO_LOADED |
              bits_COND_GRUNT_NOFIRE |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER,
          "Range Attack1B" },
};

Task_t tlGruntRangeAttack2[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_GRUNT_FACE_TOSS_DIR, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_RANGE_ATTACK2 },
        { TASK_SET_SCHEDULE, (float)SCHED_GRUNT_WAIT_FACE_ENEMY },
};

Schedule_t slGruntRangeAttack2[] =
    {
        { tlGruntRangeAttack2,
          ARRAYSIZE( tlGruntRangeAttack2 ),
          0,
          0,
          "RangeAttack2" },
};

Task_t tlGruntRepel[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FACE_IDEAL, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_GLIDE },
};

Schedule_t slGruntRepel[] =
    {
        { tlGruntRepel,
          ARRAYSIZE( tlGruntRepel ),
          bits_COND_SEE_ENEMY |
              bits_COND_NEW_ENEMY |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER |
              bits_SOUND_COMBAT |
              bits_SOUND_PLAYER,
          "Repel" },
};

Task_t tlGruntRepelAttack[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_FACE_ENEMY, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_FLY },
};

Schedule_t slGruntRepelAttack[] =
    {
        { tlGruntRepelAttack,
          ARRAYSIZE( tlGruntRepelAttack ),
          bits_COND_ENEMY_OCCLUDED,
          0,
          "Repel Attack" },
};

Task_t tlGruntRepelLand[] =
    {
        { TASK_STOP_MOVING, (float)0 },
        { TASK_PLAY_SEQUENCE, (float)ACT_LAND },
        { TASK_GET_PATH_TO_LASTPOSITION, (float)0 },
        { TASK_RUN_PATH, (float)0 },
        { TASK_WAIT_FOR_MOVEMENT, (float)0 },
        { TASK_CLEAR_LASTPOSITION, (float)0 },
};

Schedule_t slGruntRepelLand[] =
    {
        { tlGruntRepelLand,
          ARRAYSIZE( tlGruntRepelLand ),
          bits_COND_SEE_ENEMY |
              bits_COND_NEW_ENEMY |
              bits_COND_LIGHT_DAMAGE |
              bits_COND_HEAVY_DAMAGE |
              bits_COND_HEAR_SOUND,

          bits_SOUND_DANGER |
              bits_SOUND_COMBAT |
              bits_SOUND_PLAYER,
          "Repel Land" },
};

DEFINE_CUSTOM_SCHEDULES( CHGrunt ){
    slGruntFail,
    slGruntCombatFail,
    slGruntVictoryDance,
    slGruntEstablishLineOfFire,
    slGruntFoundEnemy,
    slGruntCombatFace,
    slGruntSignalSuppress,
    slGruntSuppress,
    slGruntWaitInCover,
    slGruntTakeCover,
    slGruntGrenadeCover,
    slGruntTossGrenadeCover,
    slGruntTakeCoverFromBestSound,
    slGruntHideReload,
    slGruntSweep,
    slGruntRangeAttack1A,
    slGruntRangeAttack1B,
    slGruntRangeAttack2,
    slGruntRepel,
    slGruntRepelAttack,
    slGruntRepelLand,
};

IMPLEMENT_CUSTOM_SCHEDULES( CHGrunt, CSquadMonster );

void CHGrunt ::SetActivity( Activity NewActivity )
{
	int iSequence = ACTIVITY_NOT_AVAILABLE;
	void *pmodel  = GET_MODEL_PTR( ENT( pev ) );

	switch ( NewActivity )
	{
	case ACT_RANGE_ATTACK1:
		if ( FBitSet( pev->weapons, HGRUNT_9MMAR ) )
		{
			if ( m_fStanding )
			{
				iSequence = LookupSequence( "standing_mp5" );
			}
			else
			{
				iSequence = LookupSequence( "crouching_mp5" );
			}
		}
		else
		{
			if ( m_fStanding )
			{
				iSequence = LookupSequence( "standing_shotgun" );
			}
			else
			{
				iSequence = LookupSequence( "crouching_shotgun" );
			}
		}
		break;
	case ACT_RANGE_ATTACK2:
		if ( pev->weapons & HGRUNT_HANDGRENADE )
		{
			iSequence = LookupSequence( "throwgrenade" );
		}
		else
		{
			iSequence = LookupSequence( "launchgrenade" );
		}
		break;
	case ACT_RUN:
		if ( pev->health <= HGRUNT_LIMP_HEALTH )
		{
			iSequence = LookupActivity( ACT_RUN_HURT );
		}
		else
		{
			iSequence = LookupActivity( NewActivity );
		}
		break;
	case ACT_WALK:
		if ( pev->health <= HGRUNT_LIMP_HEALTH )
		{
			iSequence = LookupActivity( ACT_WALK_HURT );
		}
		else
		{
			iSequence = LookupActivity( NewActivity );
		}
		break;
	case ACT_IDLE:
		if ( m_MonsterState == MONSTERSTATE_COMBAT )
		{
			NewActivity = ACT_IDLE_ANGRY;
		}
		iSequence = LookupActivity( NewActivity );
		break;
	default:
		iSequence = LookupActivity( NewActivity );
		break;
	}

	m_Activity = NewActivity;

	if ( iSequence > ACTIVITY_NOT_AVAILABLE )
	{
		if ( pev->sequence != iSequence || !m_fSequenceLoops )
		{
			pev->frame = 0;
		}

		pev->sequence = iSequence;
		ResetSequenceInfo();
		if ( ( NewActivity == ACT_SMALL_FLINCH || NewActivity == ACT_BIG_FLINCH ) && g_pGameRules )
		{
			pev->framerate = g_pGameRules->FlMonsterCastSpeed( this, NewActivity, pev->framerate );
		}
		SetYawSpeed();
	}
	else
	{
		ALERT( at_console, "%s has no sequence for act:%d\n", STRING( pev->classname ), NewActivity );
		pev->sequence = 0;
	}
}

Schedule_t *CHGrunt ::GetSchedule( void )
{

	m_iSentence = HGRUNT_SENT_NONE;

	if ( pev->movetype == MOVETYPE_FLY && m_MonsterState != MONSTERSTATE_PRONE )
	{
		if ( pev->flags & FL_ONGROUND )
		{
			pev->movetype = MOVETYPE_STEP;
			return GetScheduleOfType( SCHED_GRUNT_REPEL_LAND );
		}
		else
		{
			if ( m_MonsterState == MONSTERSTATE_COMBAT )
				return GetScheduleOfType( SCHED_GRUNT_REPEL_ATTACK );
			else
				return GetScheduleOfType( SCHED_GRUNT_REPEL );
		}
	}

	if ( HasConditions( bits_COND_HEAR_SOUND ) )
	{
		CSound *pSound;
		pSound = PBestSound();

		ASSERT( pSound != NULL );
		if ( pSound )
		{
			if ( pSound->m_iType & bits_SOUND_DANGER )
			{


				if ( FOkToSpeak() )
				{
					SENTENCEG_PlayRndSz( ENT( pev ), "HG_GREN", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
					JustSpoke();
				}
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_BEST_SOUND );
			}





		}
	}
	switch ( m_MonsterState )
	{
	case MONSTERSTATE_COMBAT:
	{
		if ( HasConditions( bits_COND_ENEMY_DEAD ) )
		{
			return CBaseMonster ::GetSchedule();
		}

		if ( HasConditions( bits_COND_NEW_ENEMY ) )
		{
			if ( InSquad() )
			{
				MySquadLeader()->m_fEnemyEluded = FALSE;

				if ( !IsLeader() )
				{
					return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
				}
				else
				{
					if ( FOkToSpeak() )
					{
						if ( ( m_hEnemy != NULL ) && m_hEnemy->IsPlayer() )
							SENTENCEG_PlayRndSz( ENT( pev ), "HG_ALERT", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
						else if ( ( m_hEnemy != NULL ) &&
						          ( m_hEnemy->Classify() != CLASS_PLAYER_ALLY ) &&
						          ( m_hEnemy->Classify() != CLASS_HUMAN_PASSIVE ) &&
						          ( m_hEnemy->Classify() != CLASS_MACHINE ) )
							SENTENCEG_PlayRndSz( ENT( pev ), "HG_MONST", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );

						JustSpoke();
					}

					if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
					{
						return GetScheduleOfType( SCHED_GRUNT_SUPPRESS );
					}
					else
					{
						return GetScheduleOfType( SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE );
					}
				}
			}
		}
		else if ( HasConditions( bits_COND_NO_AMMO_LOADED ) )
		{
			return GetScheduleOfType( SCHED_GRUNT_COVER_AND_RELOAD );
		}

		else if ( HasConditions( bits_COND_LIGHT_DAMAGE ) )
		{
			int iPercent = RANDOM_LONG( 0, 99 );

			if ( iPercent <= 90 && m_hEnemy != NULL )
			{

				if ( FOkToSpeak() )
				{
					m_iSentence = HGRUNT_SENT_COVER;
				}
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
			}
			else
			{
				return GetScheduleOfType( SCHED_SMALL_FLINCH );
			}
		}
		else if ( HasConditions( bits_COND_CAN_MELEE_ATTACK1 ) )
		{
			return GetScheduleOfType( SCHED_MELEE_ATTACK1 );
		}

		else if ( FBitSet( pev->weapons, HGRUNT_GRENADELAUNCHER ) && HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && OccupySlot( bits_SLOTS_HGRUNT_GRENADE ) )
		{
			return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
		}
		else if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
		{
			if ( InSquad() )
			{
				if ( MySquadLeader()->m_fEnemyEluded && !HasConditions( bits_COND_ENEMY_FACING_ME ) )
				{
					MySquadLeader()->m_fEnemyEluded = FALSE;
					return GetScheduleOfType( SCHED_GRUNT_FOUND_ENEMY );
				}
			}

			if ( OccupySlot( bits_SLOTS_HGRUNT_ENGAGE ) )
			{
				return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
			}
			else if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && OccupySlot( bits_SLOTS_HGRUNT_GRENADE ) )
			{
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			}
			else
			{
				return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
			}
		}
		else if ( HasConditions( bits_COND_ENEMY_OCCLUDED ) )
		{
			if ( HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && OccupySlot( bits_SLOTS_HGRUNT_GRENADE ) )
			{
				if ( FOkToSpeak() )
				{
					SENTENCEG_PlayRndSz( ENT( pev ), "HG_THROW", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
					JustSpoke();
				}
				return GetScheduleOfType( SCHED_RANGE_ATTACK2 );
			}
			else if ( OccupySlot( bits_SLOTS_HGRUNT_ENGAGE ) )
			{
				if ( FOkToSpeak() )
				{
					m_iSentence = HGRUNT_SENT_CHARGE;
				}

				return GetScheduleOfType( SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE );
			}
			else
			{
				if ( FOkToSpeak() && RANDOM_LONG( 0, 1 ) )
				{
					SENTENCEG_PlayRndSz( ENT( pev ), "HG_TAUNT", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
					JustSpoke();
				}
				return GetScheduleOfType( SCHED_STANDOFF );
			}
		}

		if ( HasConditions( bits_COND_SEE_ENEMY ) && !HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) )
		{
			return GetScheduleOfType( SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE );
		}
	}
	}

	return CSquadMonster ::GetSchedule();
}

Schedule_t *CHGrunt ::GetScheduleOfType( int Type )
{
	switch ( Type )
	{
	case SCHED_TAKE_COVER_FROM_ENEMY:
	{
		if ( InSquad() )
		{
			if ( g_iSkillLevel == SKILL_HARD && HasConditions( bits_COND_CAN_RANGE_ATTACK2 ) && OccupySlot( bits_SLOTS_HGRUNT_GRENADE ) )
			{
				if ( FOkToSpeak() )
				{
					SENTENCEG_PlayRndSz( ENT( pev ), "HG_THROW", HGRUNT_SENTENCE_VOLUME, GRUNT_ATTN, 0, m_voicePitch );
					JustSpoke();
				}
				return slGruntTossGrenadeCover;
			}
			else
			{
				return &slGruntTakeCover[0];
			}
		}
		else
		{
			if ( RANDOM_LONG( 0, 1 ) )
			{
				return &slGruntTakeCover[0];
			}
			else
			{
				return &slGruntGrenadeCover[0];
			}
		}
	}
	case SCHED_TAKE_COVER_FROM_BEST_SOUND:
	{
		return &slGruntTakeCoverFromBestSound[0];
	}
	case SCHED_GRUNT_TAKECOVER_FAILED:
	{
		if ( HasConditions( bits_COND_CAN_RANGE_ATTACK1 ) && OccupySlot( bits_SLOTS_HGRUNT_ENGAGE ) )
		{
			return GetScheduleOfType( SCHED_RANGE_ATTACK1 );
		}

		return GetScheduleOfType( SCHED_FAIL );
	}
	break;
	case SCHED_GRUNT_ELOF_FAIL:
	{
		return GetScheduleOfType( SCHED_TAKE_COVER_FROM_ENEMY );
	}
	break;
	case SCHED_GRUNT_ESTABLISH_LINE_OF_FIRE:
	{
		return &slGruntEstablishLineOfFire[0];
	}
	break;
	case SCHED_RANGE_ATTACK1:
	{
		if ( RANDOM_LONG( 0, 9 ) == 0 )
			m_fStanding = RANDOM_LONG( 0, 1 );

		if ( m_fStanding )
			return &slGruntRangeAttack1B[0];
		else
			return &slGruntRangeAttack1A[0];
	}
	case SCHED_RANGE_ATTACK2:
	{
		return &slGruntRangeAttack2[0];
	}
	case SCHED_COMBAT_FACE:
	{
		return &slGruntCombatFace[0];
	}
	case SCHED_GRUNT_WAIT_FACE_ENEMY:
	{
		return &slGruntWaitInCover[0];
	}
	case SCHED_GRUNT_SWEEP:
	{
		return &slGruntSweep[0];
	}
	case SCHED_GRUNT_COVER_AND_RELOAD:
	{
		return &slGruntHideReload[0];
	}
	case SCHED_GRUNT_FOUND_ENEMY:
	{
		return &slGruntFoundEnemy[0];
	}
	case SCHED_VICTORY_DANCE:
	{
		if ( InSquad() )
		{
			if ( !IsLeader() )
			{
				return &slGruntFail[0];
			}
		}

		return &slGruntVictoryDance[0];
	}
	case SCHED_GRUNT_SUPPRESS:
	{
		if ( m_hEnemy->IsPlayer() && m_fFirstEncounter )
		{
			m_fFirstEncounter = FALSE;
			return &slGruntSignalSuppress[0];
		}
		else
		{
			return &slGruntSuppress[0];
		}
	}
	case SCHED_FAIL:
	{
		if ( m_hEnemy != NULL )
		{
			return &slGruntCombatFail[0];
		}

		return &slGruntFail[0];
	}
	case SCHED_GRUNT_REPEL:
	{
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return &slGruntRepel[0];
	}
	case SCHED_GRUNT_REPEL_ATTACK:
	{
		if ( pev->velocity.z > -128 )
			pev->velocity.z -= 32;
		return &slGruntRepelAttack[0];
	}
	case SCHED_GRUNT_REPEL_LAND:
	{
		return &slGruntRepelLand[0];
	}
	default:
	{
		return CSquadMonster ::GetScheduleOfType( Type );
	}
	}
}
