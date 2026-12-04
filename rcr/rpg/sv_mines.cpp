
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "ai/monsters.h"
#include "ai/soundent.h"
#include "gameplay/gamerules.h"
#include "systems/turrets.h"
#include "weapons/weapon_base.h"
#include "weapons/weapon_damage.h"
#include "weapons/projectile_grenade.h"
#include "rcr/rpg/sv_mines.h"

#define SCI_TRIGGER_RADIUS 192
#define SCI_DETONATE_DELAY 0.75f
#define SCI_DAMAGE         250
#define SCI_HEALTH         35

#define TURRET_MINE_HEALTH 200
#define TURRET_MINE_RANGE  500

#include "mine_beam.h"

#define TURRET_BEAM_SPRITE   "sprites/laserbeam.spr"
#define TURRET_BEAM_AHEAD    0.1f
#define TURRET_BEAM_RIGHT    6.4f
#define TURRET_BEAM_UP       55.7f
#define TURRET_BEAM_PITCH    24.0f
#define TURRET_BEAM_LENGTH   192.0f

#define SPHERE_HEALTH        25
#define SPHERE_LIFE          30.0f
#define SPHERE_BLAST_DAMAGE  20
#define SPHERE_BLAST_RADIUS  72
#define SPHERE_HYSTERESIS    1.5f
#define SPHERE_FIRE_DOT      0.93f
#define SPHERE_CHARGE        2.0f
#define SPHERE_VICTIMS       3
#define SPHERE_CONE_DOT      0.5f
#define SPHERE_KILL_DAMAGE   1000
#define SPHERE_DISH_PITCH    30.0f
#define SPHERE_BEAMS         5
#define SPHERE_RIM_AHEAD     11.2f
#define SPHERE_RIM_RADIUS    4.7f
#define SPHERE_FOCUS_AHEAD   27.0f

#define CANDLE_HEALTH        30
#define CANDLE_LIFE          60.0f
#define CANDLE_KILLS         5
#define CANDLE_KILLED_DAMAGE 80
#define CANDLE_TRIGGER_DELAY 0.6f
#define CANDLE_VOLLEY        5
#define CANDLE_VOLLEY_DELAY  0.6f
#define CANDLE_PAUSE         8.0f
#define CANDLE_TUBE_OUT      9.6f
#define CANDLE_TUBE_UP       21.5f
#define CANDLE_TUBE_LEAN     18.0f
#define CANDLE_ROCKET_DAMAGE 75
#define CANDLE_ROCKET_LIFE   30.0f
#define CANDLE_ROCKET_BLIND  -0.95f

static const char *const s_szMine[]  = { "rpg_mine_sci", "rpg_mine_turret", "rpg_mine_sphere", "rpg_mine_candle" };
static const int s_iMineLimit[]      = { 10, 3, 10, 5 };
static const float s_flMineSpeed[]   = { 450, 450, 700, 650 };
static const float s_flMineBoost[]   = { 100, 100, 0, 110 };
static const char *const s_szShots[] = { "rpg_rm_rocket" };

static CBaseEntity *MineThrower( entvars_t *pev )
{
	if ( !pev->euser4 || pev->euser4->free )
		return NULL;
	return CBaseEntity::Instance( pev->euser4 );
}

static BOOL MineIsTarget( CBaseEntity *pTarget, entvars_t *pevSelf )
{
	if ( !pTarget || pTarget->pev == pevSelf || !( pTarget->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) )
		return FALSE;
	if ( ( pTarget->pev->flags & FL_NOTARGET ) || !pTarget->IsAlive() || pTarget->pev->deadflag != DEAD_NO )
		return FALSE;
	if ( pTarget->pev->takedamage == DAMAGE_NO || pTarget->pev->solid == SOLID_NOT || ( pTarget->pev->effects & EF_NODRAW ) )
		return FALSE;

	CBaseEntity *pWho = pTarget;
	if ( FClassnameIs( pTarget->pev, "rpg_mine_turret" ) )
		pWho = MineThrower( pTarget->pev );

	CBaseEntity *pThrower = MineThrower( pevSelf );
	if ( pThrower && pWho )
	{
		if ( pWho == pThrower )
			return FALSE;
		if ( pWho->IsPlayer() && g_pGameRules->PlayerRelationship( pThrower, pWho ) == GR_TEAMMATE )
			return FALSE;
	}
	return TRUE;
}

static BOOL MineCanSee( entvars_t *pevSelf, const Vector &vecFrom, CBaseEntity *pTarget )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, pTarget->Center(), ignore_monsters, ENT( pevSelf ), &tr );
	return tr.flFraction >= 1.0f || tr.pHit == pTarget->edict();
}

static void MineReleaseOwner( entvars_t *pev )
{
	if ( !pev->owner )
		return;
	entvars_t *pevOwner = VARS( pev->owner );
	for ( int i = 0; i < 3; i++ )
	{
		if ( pev->absmin[i] > pevOwner->absmax[i] + 4 || pev->absmax[i] < pevOwner->absmin[i] - 4 )
		{
			pev->owner = NULL;
			return;
		}
	}
}

static BOOL MineLanded( entvars_t *pev )
{
	if ( !( pev->flags & FL_ONGROUND ) )
		return FALSE;
	CBaseEntity *pGround = pev->groundentity ? CBaseEntity::Instance( pev->groundentity ) : NULL;
	if ( pGround && !pGround->IsBSPModel() )
	{
		pev->flags &= ~FL_ONGROUND;
		pev->velocity = Vector( RANDOM_FLOAT( -80, 80 ), RANDOM_FLOAT( -80, 80 ), 100 );
		return FALSE;
	}
	pev->velocity = g_vecZero;
	return TRUE;
}

static void MineTrail( CBaseEntity *pEntity, int iModel, int iLife, int iWidth, int r, int g, int b )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( pEntity->entindex() );
	WRITE_SHORT( iModel );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( 255 );
	MESSAGE_END();
}

static void MineSmallBlast( const Vector &vecOrigin, int iScale )
{
	MESSAGE_BEGIN( MSG_PAS, SVC_TEMPENTITY, vecOrigin );
	WRITE_BYTE( TE_EXPLOSION );
	WRITE_COORD( vecOrigin.x );
	WRITE_COORD( vecOrigin.y );
	WRITE_COORD( vecOrigin.z );
	WRITE_SHORT( g_sModelIndexFireball );
	WRITE_BYTE( iScale );
	WRITE_BYTE( 20 );
	WRITE_BYTE( TE_EXPLFLAG_NOSOUND | TE_EXPLFLAG_NODLIGHTS );
	MESSAGE_END();
}

class CRpgMine : public CGrenade
{
  public:
	int ObjectCaps( void ) { return CGrenade::ObjectCaps() | FCAP_DONT_SAVE; }
	int Classify( void ) { return CLASS_NONE; }

	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
	{
		if ( pev->takedamage == DAMAGE_NO )
			return 0;
		pev->health -= flDamage;
		if ( pev->health > 0 )
			return 1;
		pev->health     = 0;
		pev->takedamage = DAMAGE_NO;
		pev->deadflag   = DEAD_DEAD;
		Die();
		return 0;
	}

	BOOL GoneWithThrower( void )
	{
		CBaseEntity *pThrower = MineThrower( pev );
		if ( pThrower && pThrower->IsAlive() )
			return FALSE;
		Vanish();
		return TRUE;
	}

	void Vanish( void )
	{
		pev->takedamage = DAMAGE_NO;
		pev->solid      = SOLID_NOT;
		MineSmallBlast( pev->origin, 6 );
		UTIL_Remove( this );
	}

	virtual void Die( void )
	{
		pev->owner = pev->euser4;
		SetTouch( NULL );
		SetThink( &CGrenade::Detonate );
		pev->nextthink = gpGlobals->time + 0.1f;
	}

	void Toss( int iMoveType, float flHealth, const char *pszModel, const Vector &vecMins, const Vector &vecMaxs )
	{
		pev->solid      = SOLID_BBOX;
		pev->movetype   = iMoveType;
		pev->takedamage = DAMAGE_AIM;
		pev->deadflag   = DEAD_NO;
		pev->health     = flHealth;
		SET_MODEL( ENT( pev ), pszModel );
		UTIL_SetSize( pev, vecMins, vecMaxs );
		UTIL_SetOrigin( pev, pev->origin );
	}
};

class CRpgSciMine : public CRpgMine
{
  public:
	void Spawn( void );
	void Precache( void );
	int BloodColor( void ) { return BLOOD_COLOR_RED; }
	void Die( void );
	void EXPORT IdleThink( void );
	void EXPORT JumpThink( void );
	void Stand( void );
	void Blow( void );
	void LookTo( const Vector &vecSpot );
	void Chat( void );
	void Say( const char *pszSentence );

	BOOL m_bBarney;
	BOOL m_bFlying;
	float m_flYaw;
	BOOL m_bAnswer;
	int m_iVoice;
	float m_flArm;
	float m_flTalk;
	float m_flBusy;
	float m_flBlow;
};
LINK_ENTITY_TO_CLASS( rpg_mine_sci, CRpgSciMine );

void CRpgSciMine::Precache( void )
{
	PRECACHE_MODEL( "models/scientist.mdl" );
	PRECACHE_MODEL( "models/barney.mdl" );
	PRECACHE_MODEL( "models/rcr_dive_sci.mdl" );
	PRECACHE_MODEL( "models/rcr_dive_barney.mdl" );
}

void CRpgSciMine::Spawn( void )
{
	Precache();
	m_bBarney = RANDOM_LONG( 0, 1 );
	Toss( MOVETYPE_TOSS, SCI_HEALTH, m_bBarney ? "models/rcr_dive_barney.mdl" : "models/rcr_dive_sci.mdl", Vector( -16, -16, 0 ), Vector( 16, 16, 72 ) );
	pev->solid      = SOLID_SLIDEBOX;
	pev->gravity    = 0.75f;
	pev->view_ofs   = Vector( 0, 0, 50 );
	m_bloodColor    = BLOOD_COLOR_RED;
	pev->dmg        = SCI_DAMAGE;
	if ( m_bBarney )
	{
		pev->body = 2;
		m_iVoice  = RANDOM_LONG( 95, 105 );
	}
	else
	{
		pev->body = RANDOM_LONG( 0, 3 );
		pev->skin = pev->body == 2 ? 1 : 0;
		m_iVoice  = RANDOM_LONG( 0, 1 ) ? 100 : RANDOM_LONG( 100, 115 );
	}
	int iFall     = LookupSequence( m_bBarney ? "fall_loop" : "fallingloop" );
	pev->sequence = iFall < 0 ? 0 : iFall;
	ResetSequenceInfo();
	m_fSequenceLoops = TRUE;
	m_bFlying        = TRUE;
	m_flYaw          = pev->angles.y;
	InitBoneControllers();
	m_bAnswer = FALSE;
	m_flBusy  = 0;
	m_flArm   = gpGlobals->time + 5.0f;
	m_flTalk  = gpGlobals->time + RANDOM_FLOAT( 5, 10 );
	SetThink( &CRpgSciMine::IdleThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRpgSciMine::LookTo( const Vector &vecSpot )
{
	float flYaw = UTIL_AngleDiff( UTIL_VecToYaw( vecSpot - pev->origin ), pev->angles.y );
	SetBoneController( 0, flYaw );
}

void CRpgSciMine::Say( const char *pszSentence )
{
	SENTENCEG_PlayRndSz( edict(), pszSentence, 1.0, ATTN_NORM, 0, m_iVoice );
}

void CRpgSciMine::Chat( void )
{
	if ( gpGlobals->time < m_flTalk )
		return;

	if ( m_bAnswer )
	{
		m_bAnswer = FALSE;
		m_flTalk  = gpGlobals->time + RANDOM_FLOAT( 6, 12 );
		m_flBusy  = gpGlobals->time + 3;
		Say( m_bBarney ? "BA_ANSWER" : "SC_ANSWER" );
		return;
	}

	m_flTalk              = gpGlobals->time + 2;
	CBaseEntity *pEntity  = NULL;
	CRpgSciMine *pPartner = NULL;
	float flBest          = 512;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, "rpg_mine_sci" ) ) != NULL )
	{
		CRpgSciMine *pOther = (CRpgSciMine *)pEntity;
		float flDist        = ( pOther->pev->origin - pev->origin ).Length();
		if ( pOther == this || flDist > flBest || pOther->m_bAnswer || pOther->m_flBusy > gpGlobals->time || !MineCanSee( pev, Center(), pOther ) )
			continue;
		pPartner = pOther;
		flBest   = flDist;
	}
	if ( !pPartner )
		return;

	m_flTalk           = gpGlobals->time + RANDOM_FLOAT( 8, 15 );
	m_flBusy           = gpGlobals->time + 3;
	pPartner->m_flTalk = pPartner->m_flBusy = m_flBusy;
	pPartner->m_bAnswer = TRUE;
	LookTo( pPartner->pev->origin );
	pPartner->LookTo( pev->origin );
	Say( m_bBarney ? "BA_QUESTION" : "SC_QUESTION" );
}

void CRpgSciMine::Stand( void )
{
	m_bFlying     = FALSE;
	LaunchDive_End( pev, m_bBarney ? "models/barney.mdl" : "models/scientist.mdl" );
	int iIdle     = LookupSequence( "idle1" );
	pev->sequence = iIdle < 0 ? 0 : iIdle;
	pev->frame    = 0;
	ResetSequenceInfo();
	m_fSequenceLoops = TRUE;
	pev->angles      = Vector( 0, m_flYaw, 0 );
}

void CRpgSciMine::IdleThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1f;
	StudioFrameAdvance();
	MineReleaseOwner( pev );

	BOOL bLanded = MineLanded( pev );
	if ( !bLanded && gpGlobals->time < m_flArm )
	{
		if ( m_bFlying )
			LaunchDive_Aim( pev );
		return;
	}
	if ( m_bFlying )
		Stand();

	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, Center(), SCI_TRIGGER_RADIUS ) ) != NULL )
	{
		if ( !MineIsTarget( pEntity, pev ) || !MineCanSee( pev, Center(), pEntity ) )
			continue;

		InitBoneControllers();
		Say( m_bBarney ? "BA_HELLO" : "SC_HELLO" );
		pev->movetype  = MOVETYPE_FLY;
		pev->solid     = SOLID_BBOX;
		pev->flags    &= ~FL_ONGROUND;
		pev->velocity  = Vector( 0, 0, 60 );
		pev->avelocity = Vector( 0, RANDOM_FLOAT( 700, 900 ), 0 );
		m_flBlow       = gpGlobals->time + SCI_DETONATE_DELAY;
		CSoundEnt::InsertSound( bits_SOUND_DANGER, Center(), 1000, 0.75f );
		SetThink( &CRpgSciMine::JumpThink );
		return;
	}

	Chat();

	if ( gpGlobals->time < m_flBusy )
		return;
	pEntity      = NULL;
	float flBest = 768;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, Center(), 768 ) ) != NULL )
	{
		float flDist = ( pEntity->pev->origin - pev->origin ).Length();
		if ( pEntity->IsPlayer() && pEntity->IsAlive() && flDist < flBest && MineCanSee( pev, Center(), pEntity ) )
		{
			flBest = flDist;
			LookTo( pEntity->pev->origin );
		}
	}
}

void CRpgSciMine::JumpThink( void )
{
	pev->nextthink = gpGlobals->time + 0.05f;
	StudioFrameAdvance();
	if ( gpGlobals->time >= m_flBlow )
		Blow();
}

void CRpgSciMine::Blow( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->avelocity  = g_vecZero;
	STOP_SOUND( edict(), CHAN_VOICE, "common/null.wav" );
	pev->owner = pev->euser4;
	Detonate();
}

void CRpgSciMine::Die( void )
{
	pev->avelocity = g_vecZero;
	CRpgMine::Die();
}

#define LAUNCH_SMALL_HALF  2.0f
#define LAUNCH_SMALL_SCALE 0.25f
#define LAUNCH_DIVE_BODY   39.0f
#define LAUNCH_TURRET_HALF 8.0f

static BOOL LaunchSmall_Is( entvars_t *pev )
{
	return pev->maxs.x <= LAUNCH_SMALL_HALF;
}

static void LaunchSmall_Grow( entvars_t *pev );

static void LaunchPass_Start( entvars_t *pev )
{
	pev->vuser4   = pev->origin;
	pev->iuser4   = pev->movetype;
	pev->movetype = MOVETYPE_NOCLIP;
}

Vector LaunchDive_Spot( const Vector &vecAt, edict_t *pShooter )
{
	TraceResult tr;
	UTIL_TraceLine( vecAt, vecAt - Vector( 0, 0, LAUNCH_DIVE_BODY ), ignore_monsters, pShooter, &tr );
	return tr.vecEndPos + Vector( 0, 0, 1 );
}

void LaunchDive_Aim( entvars_t *pev )
{
	if ( pev->velocity.Length2D() > 1.0f )
		pev->angles = Vector( 0, UTIL_VecToYaw( pev->velocity ) + 180, 0 );
}

void LaunchDive_End( entvars_t *pev, const char *pszModel )
{
	const Vector vecMins = pev->mins, vecMaxs = pev->maxs;
	SET_MODEL( ENT( pev ), pszModel );
	UTIL_SetSize( pev, vecMins, vecMaxs );
}

void LaunchSmall_Start( entvars_t *pev )
{
	pev->fuser4 = gpGlobals->time;
	pev->scale  = LAUNCH_SMALL_SCALE;
	UTIL_SetSize( pev, Vector( -LAUNCH_SMALL_HALF, -LAUNCH_SMALL_HALF, 0 ), Vector( LAUNCH_SMALL_HALF, LAUNCH_SMALL_HALF, LAUNCH_SMALL_HALF * 2 ) );
	UTIL_SetOrigin( pev, pev->origin );
	if ( !FClassnameIs( pev, "rpg_mine_turret" ) )
		LaunchSmall_Grow( pev );
	LaunchPass_Start( pev );
}

static void LaunchSmall_Grow( entvars_t *pev )
{
	const Vector vecSmallMins = pev->mins, vecSmallMaxs = pev->maxs;
	const Vector vecAt = pev->origin;
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, FClassnameIs( pev, "rpg_mine_turret" ) ? 64 : 72 ) );

	static const Vector s_vecWays[] = {
		Vector( 0, 0, 1 ), Vector( 1, 0, 0 ), Vector( -1, 0, 0 ), Vector( 0, 1, 0 ), Vector( 0, -1, 0 ),
		Vector( 0.7f, 0.7f, 0 ), Vector( -0.7f, 0.7f, 0 ), Vector( 0.7f, -0.7f, 0 ), Vector( -0.7f, -0.7f, 0 ),
		Vector( 0, 0, -1 ) };
	edict_t *pEdict = ENT( pev );
	const Vector vecLift( 0, 0, 1 );
	for ( int iFar = 0; iFar <= 40; iFar += 4 )
	{
		for ( int i = 0; i < ARRAYSIZE( s_vecWays ); i++ )
		{
			const Vector vecSpot = vecAt + s_vecWays[i] * (float)iFar;
			TraceResult tr;
			if ( iFar )
			{
				UTIL_TraceLine( vecAt + vecLift, vecSpot + vecLift, ignore_monsters, pEdict, &tr );
				if ( tr.flFraction < 1.0f || tr.fStartSolid )
					continue;
			}
			TRACE_MONSTER_HULL( pEdict, vecSpot, vecSpot, dont_ignore_monsters, pEdict, &tr );
			if ( !tr.fStartSolid && !tr.fAllSolid )
			{
				pev->scale = 0;
				UTIL_SetOrigin( pev, vecSpot );
				if ( iFar )
					pev->flags &= ~FL_ONGROUND;
				return;
			}
			if ( !iFar )
				break;
		}
	}
	UTIL_SetSize( pev, vecSmallMins, vecSmallMaxs );
	UTIL_SetOrigin( pev, vecAt );
	pev->scale = 0.5f;
}

class CRpgTurretMine : public CSentry
{
  public:
	void Spawn( void );
	int ObjectCaps( void ) { return ( CSentry::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | FCAP_DONT_SAVE; }
	void Think( void );
	int IRelationship( CBaseEntity *pTarget );
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Shoot( Vector &vecSrc, Vector &vecDirToEnemy );
	void EXPORT FlyThink( void );
	void Destroy( void );
	void UpdateOnRemove( void );
	void BeamUpdate( void );
	void BeamOff( void );

	float m_flGiveUp;
	CBeam *m_pBeam;
};
LINK_ENTITY_TO_CLASS( rpg_mine_turret, CRpgTurretMine );

void CRpgTurretMine::Spawn( void )
{
	CSentry::Spawn();
	m_pBeam       = NULL;
	pev->health   = TURRET_MINE_HEALTH;
	pev->movetype = MOVETYPE_TOSS;
	pev->gravity  = 0.75f;
	m_iAutoStart  = FALSE;
	UTIL_SetSize( pev, Vector( -16, -16, 0 ), Vector( 16, 16, 64 ) );
	SetUse( NULL );
	SetTouch( NULL );
	m_flGiveUp = gpGlobals->time + 10;
	SetThink( &CRpgTurretMine::FlyThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRpgTurretMine::Think( void )
{
	if ( pev->deadflag == DEAD_NO && !( pev->flags & FL_KILLME ) )
	{
		CBaseEntity *pThrower = MineThrower( pev );
		if ( !pThrower || !pThrower->IsAlive() )
		{
			Destroy();
			return;
		}
		MineReleaseOwner( pev );
	}
	CSentry::Think();
	BeamUpdate();
}

void CRpgTurretMine::BeamOff( void )
{
	if ( m_pBeam )
	{
		UTIL_Remove( m_pBeam );
		m_pBeam = NULL;
	}
}

void CRpgTurretMine::UpdateOnRemove( void )
{
	BeamOff();
	CSentry::UpdateOnRemove();
}

void CRpgTurretMine::BeamUpdate( void )
{
	if ( !m_iOn || pev->deadflag != DEAD_NO || ( pev->flags & FL_KILLME ) || ( pev->sequence != TURRET_ANIM_SPIN && pev->sequence != TURRET_ANIM_FIRE ) )
	{
		BeamOff();
		return;
	}

	UTIL_MakeVectors( Vector( 0, m_vecCurAngles.y, 0 ) );
	const Vector vecFrom = pev->origin + gpGlobals->v_forward * TURRET_BEAM_AHEAD + gpGlobals->v_right * TURRET_BEAM_RIGHT + Vector( 0, 0, TURRET_BEAM_UP );

	if ( !m_pBeam )
	{
		m_pBeam = CBeam::BeamCreate( TURRET_BEAM_SPRITE, 10 );
		m_pBeam->pev->spawnflags |= SF_BEAM_TEMPORARY;
		m_pBeam->SetColor( 255, 8, 3 );
		m_pBeam->pev->renderfx = TURRET_BEAM_RENDERFX;
		m_pBeam->PointsInit( vecFrom, vecFrom );
	}

	const BOOL fLock = m_hEnemy != NULL && m_hEnemy->IsAlive() && IRelationship( m_hEnemy ) != R_NO;
	Vector vecTo;
	if ( fLock )
		vecTo = m_hEnemy->Center();
	else
	{
		UTIL_MakeVectors( Vector( TURRET_BEAM_PITCH, m_vecCurAngles.y, 0 ) );
		vecTo = vecFrom + gpGlobals->v_forward * TURRET_BEAM_LENGTH;
	}

	TraceResult tr;
	UTIL_TraceLine( vecFrom, vecTo, ignore_monsters, edict(), &tr );
	m_pBeam->SetStartPos( vecFrom );
	m_pBeam->SetEndPos( tr.vecEndPos );
	m_pBeam->SetWidth( fLock ? 12 : 30 );
	m_pBeam->SetBrightness( TURRET_BEAM_OPACITY );
	m_pBeam->RelinkBeam();
}

void CRpgTurretMine::FlyThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1f;

	if ( LaunchSmall_Is( pev ) || !MineLanded( pev ) )
	{
		if ( gpGlobals->time > m_flGiveUp )
			Destroy();
		return;
	}

	pev->movetype = MOVETYPE_FLY;
	pev->flags &= ~FL_ONGROUND;
	UTIL_SetSize( pev, Vector( -16, -16, -m_iRetractHeight ), Vector( 16, 16, m_iRetractHeight ) );
	Initialize();
	m_iAutoStart = TRUE;
	SetThink( &CBaseTurret::Deploy );
	pev->nextthink = gpGlobals->time + 0.1f;
}

int CRpgTurretMine::IRelationship( CBaseEntity *pTarget )
{
	if ( !MineIsTarget( pTarget, pev ) || ( pTarget->pev->origin - pev->origin ).Length() > TURRET_MINE_RANGE )
		return R_NO;
	return R_HT;
}

void CRpgTurretMine::Shoot( Vector &vecSrc, Vector &vecDirToEnemy )
{
	CBaseEntity *pThrower = MineThrower( pev );
	if ( !pThrower )
		return;

	if ( m_hEnemy == NULL || IRelationship( m_hEnemy ) == R_NO )
	{
		m_hEnemy = NULL;
		return;
	}

	FireBullets( 1, vecSrc, vecDirToEnemy, TURRET_SPREAD, TURRET_RANGE, BULLET_MONSTER_MP5, 1, 0, pThrower->pev );

	char szSound[32];
	snprintf( szSound, sizeof( szSound ), "weapons/hks%ld.wav", (long)RANDOM_LONG( 1, 3 ) );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, szSound, 1, ATTN_NORM );
	pev->effects |= EF_MUZZLEFLASH;
}

int CRpgTurretMine::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( pev->takedamage == DAMAGE_NO )
		return 0;
	pev->health -= flDamage;
	if ( pev->health > 0 )
		return 1;
	Destroy();
	return 0;
}

void CRpgTurretMine::Destroy( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->deadflag   = DEAD_DEAD;
	ClearBits( pev->flags, FL_MONSTER );
	EMIT_SOUND( ENT( pev ), CHAN_BODY, "turret/tu_die.wav", 1.0, ATTN_NORM );
	MineSmallBlast( pev->origin + Vector( 0, 0, 32 ), 8 );
	UTIL_Sparks( pev->origin + Vector( 0, 0, 40 ) );
	UTIL_Remove( this );
}

static void SphereBeam( const Vector &vecFrom, const Vector &vecTo, int iSprite, int iLife, int iWidth, int iNoise, int iBright )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFrom );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecFrom.x );
	WRITE_COORD( vecFrom.y );
	WRITE_COORD( vecFrom.z );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	WRITE_SHORT( iSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( iNoise );
	WRITE_BYTE( 60 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 60 );
	WRITE_BYTE( iBright );
	WRITE_BYTE( 0 );
	MESSAGE_END();
}

static void SphereGlow( const Vector &vecAt, int iSprite, int iLife, int iScale, int iBright )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecAt );
	WRITE_BYTE( TE_GLOWSPRITE );
	WRITE_COORD( vecAt.x );
	WRITE_COORD( vecAt.y );
	WRITE_COORD( vecAt.z );
	WRITE_SHORT( iSprite );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iScale );
	WRITE_BYTE( iBright );
	MESSAGE_END();
}

class CRpgSphereMine : public CRpgMine
{
  public:
	void Spawn( void );
	void Precache( void );
	void Die( void );
	void EXPORT FloatThink( void );
	void EXPORT ActiveThink( void );
	void EXPORT BlowThink( void );
	void EXPORT BounceMineTouch( CBaseEntity *pOther );
	void Drag( float flInterval );
	Vector DishDir( void );
	void ChargeEffect( float flPart );
	BOOL FireLaser( void );

	EHANDLE m_hTarget;
	float m_flDropRate;
	float m_flRange;
	float m_flStart;
	float m_flLast;
	float m_flCharge;
	float m_flNextBeam;
	int m_iBeam;
	int m_iGlow;
};
LINK_ENTITY_TO_CLASS( rpg_mine_sphere, CRpgSphereMine );

void CRpgSphereMine::Precache( void )
{
	PRECACHE_MODEL( "models/rpg_sphere.mdl" );
	m_iBeam = PRECACHE_MODEL( "sprites/laserbeam.spr" );
	m_iGlow = PRECACHE_MODEL( "sprites/glow01.spr" );
	PRECACHE_SOUND( "ambience/particle_suck1.wav" );
	PRECACHE_SOUND( "debris/beamstart7.wav" );
	PRECACHE_SOUND( "weapons/mortarhit.wav" );
	PRECACHE_SOUND( "debris/beamstart4.wav" );
}

void CRpgSphereMine::Spawn( void )
{
	Precache();
	Toss( MOVETYPE_BOUNCEMISSILE, SPHERE_HEALTH, "models/rpg_sphere.mdl", Vector( -12, -12, -12 ), Vector( 12, 12, 12 ) );
	m_flDropRate     = RANDOM_FLOAT( 0.09f, 0.095f );
	m_flRange        = RANDOM_FLOAT( 420, 540 );
	m_flStart = m_flLast = gpGlobals->time;
	m_flCharge           = 0;
	m_flNextBeam         = 0;
	SetTouch( &CRpgSphereMine::BounceMineTouch );
	SetThink( &CRpgSphereMine::FloatThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRpgSphereMine::BounceMineTouch( CBaseEntity *pOther )
{
	pev->velocity = pev->velocity * 0.8f;
}

void CRpgSphereMine::Drag( float flInterval )
{
	if ( pev->velocity.Length() <= 2 )
		pev->velocity = g_vecZero;
	else
		pev->velocity = pev->velocity * ( 1 - min( max( flInterval * m_flDropRate, 0.05f ), 1.0f ) );
}

void CRpgSphereMine::FloatThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1f;
	if ( GoneWithThrower() )
		return;
	MineReleaseOwner( pev );
	float flAge = gpGlobals->time - m_flStart;
	Drag( flAge );
	if ( pev->velocity.Length() < 50 || flAge > 8 )
	{
		m_flLast = gpGlobals->time;
		SetThink( &CRpgSphereMine::ActiveThink );
	}
}

void CRpgSphereMine::ActiveThink( void )
{
	float flInterval = gpGlobals->time - m_flLast;
	m_flLast         = gpGlobals->time;
	pev->nextthink   = gpGlobals->time + 0.05f;
	if ( GoneWithThrower() )
		return;
	if ( gpGlobals->time - m_flStart > SPHERE_LIFE )
	{
		Vanish();
		return;
	}
	MineReleaseOwner( pev );
	Drag( flInterval );

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget && ( !MineIsTarget( pTarget, pev ) || !MineCanSee( pev, pev->origin, pTarget ) ||
	                  ( !m_flCharge && ( pTarget->Center() - pev->origin ).Length() > m_flRange * SPHERE_HYSTERESIS ) ) )
		m_hTarget = pTarget = NULL;

	if ( !pTarget )
	{
		UTIL_MakeAimVectors( pev->angles );
		Vector vecForward    = gpGlobals->v_forward;
		float flBest         = -1;
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flRange ) ) != NULL )
		{
			Vector vecTo = pEntity->Center() - pev->origin;
			float flDist = vecTo.Length();
			if ( flDist > m_flRange || !MineIsTarget( pEntity, pev ) )
				continue;
			float flScore = ( DotProduct( vecTo.Normalize(), vecForward ) + 1 ) + max( 1 - flDist / m_flRange, 0.0f ) * 3;
			if ( flScore > flBest && MineCanSee( pev, pev->origin, pEntity ) )
			{
				flBest    = flScore;
				m_hTarget = pEntity;
			}
		}
		pTarget = m_hTarget;
	}

	if ( !pTarget )
	{
		m_flCharge = 0;
		return;
	}

	Vector vecDir    = ( pTarget->Center() - pev->origin ).Normalize();
	Vector vecAngles = UTIL_VecToAngles( vecDir );
	pev->angles.x    = UTIL_ApproachAngle( vecAngles.x - SPHERE_DISH_PITCH, pev->angles.x, flInterval * 360 );
	pev->angles.y    = UTIL_ApproachAngle( vecAngles.y, pev->angles.y, flInterval * 360 );
	pev->angles.z    = 0;
	BOOL bFacing     = DotProduct( vecDir, DishDir() ) > SPHERE_FIRE_DOT;

	if ( !m_flCharge )
	{
		if ( !bFacing )
			return;
		m_flCharge = gpGlobals->time;
		EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "ambience/particle_suck1.wav", 1.0, ATTN_NORM, 0, 120 );
	}

	float flPart = ( gpGlobals->time - m_flCharge ) / SPHERE_CHARGE;
	if ( flPart < 1 || !bFacing )
	{
		if ( gpGlobals->time >= m_flNextBeam )
		{
			m_flNextBeam = gpGlobals->time + 0.1f;
			ChargeEffect( min( flPart, 1.0f ) );
		}
		return;
	}

	if ( FireLaser() )
		Vanish();
	else
		m_flCharge = 0;
}

Vector CRpgSphereMine::DishDir( void )
{
	Vector vecAngles = pev->angles;
	vecAngles.x += SPHERE_DISH_PITCH;
	UTIL_MakeAimVectors( vecAngles );
	return gpGlobals->v_forward;
}

void CRpgSphereMine::ChargeEffect( float flPart )
{
	Vector vecDish  = DishDir();
	Vector vecRight = gpGlobals->v_right;
	Vector vecUp    = gpGlobals->v_up;
	Vector vecFocus = pev->origin + vecDish * SPHERE_FOCUS_AHEAD;
	for ( int i = 0; i < SPHERE_BEAMS; i++ )
	{
		float flAngle = i * 2 * M_PI / SPHERE_BEAMS;
		Vector vecFrom = pev->origin + vecDish * SPHERE_RIM_AHEAD +
		                 ( vecUp * cos( flAngle ) + vecRight * sin( flAngle ) ) * SPHERE_RIM_RADIUS;
		SphereBeam( vecFrom, vecFocus, m_iBeam, 2, 1 + (int)( flPart * 3 ), 0, 90 + (int)( flPart * 165 ) );
	}
	SphereGlow( vecFocus, m_iGlow, 2, 1 + (int)( flPart * 6 ), 100 + (int)( flPart * 155 ) );
}

BOOL CRpgSphereMine::FireLaser( void )
{
	Vector vecDish  = DishDir();
	Vector vecFocus = pev->origin + vecDish * SPHERE_FOCUS_AHEAD;

	CBaseEntity *pVictim[SPHERE_VICTIMS];
	float flDot[SPHERE_VICTIMS];
	int iVictims         = 0;
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flRange * SPHERE_HYSTERESIS ) ) != NULL )
	{
		if ( !MineIsTarget( pEntity, pev ) )
			continue;
		float flThis = DotProduct( ( pEntity->Center() - pev->origin ).Normalize(), vecDish );
		if ( flThis < SPHERE_CONE_DOT || !MineCanSee( pev, pev->origin, pEntity ) )
			continue;
		int i = iVictims;
		while ( i > 0 && flDot[i - 1] < flThis )
			i--;
		if ( i >= SPHERE_VICTIMS )
			continue;
		if ( iVictims < SPHERE_VICTIMS )
			iVictims++;
		for ( int k = iVictims - 1; k > i; k-- )
		{
			pVictim[k] = pVictim[k - 1];
			flDot[k]   = flDot[k - 1];
		}
		pVictim[i] = pEntity;
		flDot[i]   = flThis;
	}

	if ( !iVictims )
		return FALSE;
	EMIT_SOUND_DYN( ENT( pev ), CHAN_WEAPON, "debris/beamstart7.wav", 1.0, 0.5, 0, 90 );
	SphereGlow( vecFocus, m_iGlow, 5, 12, 255 );

	CBaseEntity *pThrower = MineThrower( pev );
	for ( int i = 0; i < iVictims; i++ )
	{
		Vector vecHit = pVictim[i]->Center();
		SphereBeam( vecFocus, vecHit, m_iBeam, 6, 60, 0, 255 );
		SphereBeam( vecFocus, vecHit, m_iBeam, 6, 15, 12, 255 );
		MineSmallBlast( vecHit, 20 );
		EMIT_AMBIENT_SOUND( ENT( pev ), vecHit, "weapons/mortarhit.wav", 1.0, ATTN_NORM, 0, 100 );
		pVictim[i]->TakeDamage( pev, pThrower ? pThrower->pev : pev, SPHERE_KILL_DAMAGE, DMG_ENERGYBEAM | DMG_ALWAYSGIB );
	}
	return TRUE;
}

void CRpgSphereMine::Die( void )
{
	SetTouch( NULL );
	SetThink( &CRpgSphereMine::BlowThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRpgSphereMine::BlowThink( void )
{
	CBaseEntity *pThrower = MineThrower( pev );
	pev->owner            = NULL;
	pev->solid            = SOLID_NOT;
	MineSmallBlast( pev->origin, 12 );
	EMIT_AMBIENT_SOUND( ENT( pev ), pev->origin, "debris/beamstart4.wav", 1.0, ATTN_NORM, 0, 90 );
	::RadiusDamage( pev->origin, pev, pThrower ? pThrower->pev : pev, SPHERE_BLAST_DAMAGE, SPHERE_BLAST_RADIUS, CLASS_NONE, DMG_BLAST );
	UTIL_Remove( this );
}

static void RpgMine_CandleKills( CBaseEntity *pCandle, int iKills );

class CRpgCandleRocket : public CGrenade
{
  public:
	void Spawn( void );
	void Precache( void );
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }
	void EXPORT HomeThink( void );
	void EXPORT BoomTouch( CBaseEntity *pOther );

	EHANDLE m_hTarget;
	EHANDLE m_hCandle;
	float m_flAccel;
	float m_flSearch;
	float m_flDie;
	float m_flLast;
	int m_iTrail;
};
LINK_ENTITY_TO_CLASS( rpg_rm_rocket, CRpgCandleRocket );

void CRpgCandleRocket::Precache( void )
{
	PRECACHE_MODEL( "models/rpgrocket.mdl" );
	PRECACHE_SOUND( "weapons/rocket1.wav" );
	m_iTrail = PRECACHE_MODEL( "sprites/smoke.spr" );
}

void CRpgCandleRocket::Spawn( void )
{
	Precache();
	pev->solid    = SOLID_BBOX;
	pev->movetype = MOVETYPE_FLY;
	SET_MODEL( ENT( pev ), "models/rpgrocket.mdl" );
	UTIL_SetSize( pev, g_vecZero, g_vecZero );
	UTIL_SetOrigin( pev, pev->origin );
	pev->speed  = RANDOM_FLOAT( 1200, 1300 );
	m_flAccel   = RANDOM_FLOAT( 10600, 11000 );
	m_flSearch  = RANDOM_FLOAT( 550, 650 );
	m_flDie     = gpGlobals->time + CANDLE_ROCKET_LIFE;
	m_flLast    = gpGlobals->time;
	pev->dmg    = CANDLE_ROCKET_DAMAGE;
	pev->effects |= EF_LIGHT;
	SetThink( &CRpgCandleRocket::HomeThink );
	SetTouch( &CRpgCandleRocket::BoomTouch );
	pev->nextthink = gpGlobals->time + 0.05f;
	MineTrail( this, m_iTrail, 30, 4, 224, 224, 255 );
	EMIT_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav", 1, ATTN_NORM );
}

void CRpgCandleRocket::HomeThink( void )
{
	float flInterval = gpGlobals->time - m_flLast;
	m_flLast         = gpGlobals->time;
	pev->nextthink   = gpGlobals->time + 0.05f;

	if ( gpGlobals->time > m_flDie )
	{
		BoomTouch( this );
		return;
	}

	Vector vecHeading    = pev->velocity.Normalize();
	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget && ( !MineIsTarget( pTarget, pev ) || ( pTarget->Center() - pev->origin ).Length() > m_flSearch * 1.4f ) )
		m_hTarget = pTarget = NULL;

	if ( !pTarget )
	{
		float flBest         = -1;
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, m_flSearch ) ) != NULL )
		{
			if ( !MineIsTarget( pEntity, pev ) )
				continue;
			Vector vecTo = pEntity->Center() - pev->origin;
			float flDot  = DotProduct( vecHeading, vecTo.Normalize() );
			if ( flDot < CANDLE_ROCKET_BLIND )
				continue;
			float flScore = ( flDot + 1 ) * 1.5f + max( 1 - vecTo.Length() / m_flSearch, 0.0f ) * 2;
			if ( flScore > flBest && MineCanSee( pev, pev->origin, pEntity ) )
			{
				flBest    = flScore;
				m_hTarget = pEntity;
			}
		}
		pTarget = m_hTarget;
	}

	if ( pTarget )
	{
		Vector vecDir = ( pTarget->Center() - pev->origin ).Normalize();
		float flAhead = ( DotProduct( vecHeading, vecDir ) + 1 ) * 0.5f;
		pev->velocity = pev->velocity + vecDir * m_flAccel * flInterval * ( flAhead * 0.35f + 0.65f );
	}
	pev->velocity = pev->velocity.Normalize() * pev->speed;
	pev->angles   = UTIL_VecToAngles( pev->velocity );
}

void CRpgCandleRocket::BoomTouch( CBaseEntity *pOther )
{
	STOP_SOUND( ENT( pev ), CHAN_VOICE, "weapons/rocket1.wav" );
	SetTouch( NULL );
	pev->owner = pev->euser4;

	CBaseEntity *pNear[32];
	int iNear            = 0;
	CBaseEntity *pEntity = NULL;
	while ( iNear < ARRAYSIZE( pNear ) && ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, pev->dmg * 2.5f + 64 ) ) != NULL )
	{
		if ( MineIsTarget( pEntity, pev ) && strncmp( STRING( pEntity->pev->classname ), "rpg_mine_", 9 ) )
			pNear[iNear++] = pEntity;
	}

	ExplodeTouch( pOther );

	int iKills = 0;
	for ( int i = 0; i < iNear; i++ )
	{
		if ( !pNear[i]->IsAlive() || pNear[i]->pev->deadflag != DEAD_NO )
			iKills++;
	}
	if ( iKills )
		RpgMine_CandleKills( m_hCandle, iKills );
}

class CRpgCandleMine : public CRpgMine
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT WaitThink( void );

	float m_flRange;
	float m_flNext;
	int m_iLeft;
	float m_flExpire;
	int m_iKills;
};
LINK_ENTITY_TO_CLASS( rpg_mine_candle, CRpgCandleMine );

void CRpgCandleMine::Precache( void )
{
	PRECACHE_MODEL( "models/rpg_candle.mdl" );
	PRECACHE_SOUND( "weapons/rocketfire1.wav" );
}

void CRpgCandleMine::Spawn( void )
{
	Precache();
	Toss( MOVETYPE_TOSS, CANDLE_HEALTH, "models/rpg_candle.mdl", Vector( -16, -16, 0 ), Vector( 16, 16, 34 ) );
	pev->gravity     = 0.75f;
	pev->dmg         = CANDLE_KILLED_DAMAGE;
	m_flRange        = RANDOM_FLOAT( 400, 450 );
	m_flNext         = gpGlobals->time + 1;
	m_iLeft          = 0;
	m_flExpire       = gpGlobals->time + CANDLE_LIFE;
	m_iKills         = 0;
	SetThink( &CRpgCandleMine::WaitThink );
	pev->nextthink = gpGlobals->time + 0.1f;
}

void CRpgCandleMine::WaitThink( void )
{
	pev->nextthink = gpGlobals->time + 0.1f;
	if ( GoneWithThrower() )
		return;
	if ( gpGlobals->time >= m_flExpire )
	{
		Vanish();
		return;
	}
	MineReleaseOwner( pev );
	if ( !MineLanded( pev ) || gpGlobals->time < m_flNext )
		return;

	Vector vecEye = pev->origin + Vector( 0, 0, 34 );
	if ( m_iLeft == 0 )
	{
		pev->body          = 0;
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecEye, m_flRange ) ) != NULL )
		{
			if ( !MineIsTarget( pEntity, pev ) || !MineCanSee( pev, vecEye, pEntity ) )
				continue;
			m_iLeft  = CANDLE_VOLLEY;
			m_flNext = gpGlobals->time + CANDLE_TRIGGER_DELAY;
			return;
		}
		return;
	}

	m_iLeft--;
	m_flNext = gpGlobals->time + ( m_iLeft ? CANDLE_VOLLEY_DELAY : CANDLE_PAUSE );
	EMIT_SOUND( ENT( pev ), CHAN_WEAPON, "weapons/rocketfire1.wav", 1.0, ATTN_NORM );

	const int iTube = CANDLE_VOLLEY - 1 - m_iLeft;
	pev->body |= 1 << iTube;
	const float flTurn = ( pev->angles.y + iTube * 360.0f / CANDLE_VOLLEY ) * ( 3.14159265f / 180.0f );
	const float flLean = CANDLE_TUBE_LEAN * ( 3.14159265f / 180.0f );
	const Vector vecOut( cos( flTurn ), sin( flTurn ), 0 );
	const Vector vecMouth = pev->origin + vecOut * CANDLE_TUBE_OUT + Vector( 0, 0, CANDLE_TUBE_UP );

	CBaseEntity *pRocket = CBaseEntity::Create( "rpg_rm_rocket", vecMouth, Vector( -90, 0, 0 ), edict() );
	if ( pRocket )
	{
		pRocket->pev->euser4 = pev->euser4;
		( (CRpgCandleRocket *)pRocket )->m_hCandle = this;
		pRocket->pev->fuser2 = pev->fuser2;
		const Vector vecDir   = vecOut * sin( flLean ) + Vector( 0, 0, cos( flLean ) );
		pRocket->pev->velocity = vecDir * pRocket->pev->speed;
		pRocket->pev->angles   = UTIL_VecToAngles( vecDir );
	}
}

static void RpgMine_CandleKills( CBaseEntity *pCandle, int iKills )
{
	if ( !pCandle || pCandle->pev->deadflag != DEAD_NO || ( pCandle->pev->flags & FL_KILLME ) )
		return;
	CRpgCandleMine *pMine = (CRpgCandleMine *)pCandle;
	pMine->m_iKills += iKills;
	if ( pMine->m_iKills >= CANDLE_KILLS )
		pMine->Vanish();
}

void RpgMine_Precache( void )
{
	PRECACHE_MODEL( TURRET_BEAM_SPRITE );
	for ( int i = 0; i < ARRAYSIZE( s_szMine ); i++ )
		UTIL_PrecacheOther( s_szMine[i] );
	for ( int i = 0; i < ARRAYSIZE( s_szShots ); i++ )
		UTIL_PrecacheOther( s_szShots[i] );
}

void RpgMine_Throw( CBasePlayer *pPlayer, int iType, float flWeaken )
{
	CBaseEntity *pEntity = NULL, *pOldest = NULL;
	int iCount = 0;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, s_szMine[iType] ) ) != NULL )
	{
		if ( pEntity->pev->euser4 != pPlayer->edict() || ( pEntity->pev->flags & FL_KILLME ) )
			continue;
		iCount++;
		if ( !pOldest || pEntity->pev->fuser4 < pOldest->pev->fuser4 )
			pOldest = pEntity;
	}
	if ( iCount >= s_iMineLimit[iType] && pOldest )
		UTIL_Remove( pOldest );

	UTIL_MakeVectors( pPlayer->pev->v_angle );
	Vector vecForward = gpGlobals->v_forward;
	Vector vecSrc     = pPlayer->GetGunPosition() + vecForward * 16;
	if ( iType == RPG_MINE_SPHERE || iType == RPG_MINE_CANDLE )
		vecSrc = vecSrc + gpGlobals->v_right * 8 + gpGlobals->v_up * -8;

	TraceResult tr;
	UTIL_TraceLine( pPlayer->GetGunPosition(), vecSrc, ignore_monsters, pPlayer->edict(), &tr );
	if ( tr.flFraction < 1.0f )
		vecSrc = pPlayer->GetGunPosition();
	CBaseEntity *pMine = CBaseEntity::Create( (char *)s_szMine[iType], vecSrc, Vector( 0, pPlayer->pev->v_angle.y, 0 ), pPlayer->edict() );
	if ( !pMine )
		return;
	pMine->pev->euser4   = pPlayer->edict();
	pMine->pev->fuser4   = gpGlobals->time;
	if ( iType == RPG_MINE_CANDLE )
		pMine->pev->fuser2 = flWeaken;
	if ( iType == RPG_MINE_SCI )
		UTIL_SetOrigin( pMine->pev, LaunchDive_Spot( vecSrc, pPlayer->edict() ) );
	if ( iType == RPG_MINE_TURRET )
		UTIL_SetOrigin( pMine->pev, vecSrc - Vector( 0, 0, LAUNCH_TURRET_HALF ) );
	if ( iType == RPG_MINE_SCI || iType == RPG_MINE_TURRET )
		LaunchSmall_Start( pMine->pev );
	if ( iType == RPG_MINE_SPHERE )
		LaunchPass_Start( pMine->pev );
	pMine->pev->velocity = vecForward * s_flMineSpeed[iType];
	pMine->pev->velocity.z += s_flMineBoost[iType];
	if ( iType == RPG_MINE_SCI )
		LaunchDive_Aim( pMine->pev );
}

static BOOL LaunchPass_IsFree( entvars_t *pev, const Vector &vecAt )
{
	TraceResult tr;
	TRACE_MONSTER_HULL( ENT( pev ), vecAt, vecAt, dont_ignore_monsters, ENT( pev ), &tr );
	if ( tr.fStartSolid || tr.fAllSolid )
		return FALSE;
	const int iContents = UTIL_PointContents( vecAt + ( pev->mins + pev->maxs ) * 0.5f );
	return iContents != CONTENTS_SOLID && iContents != CONTENTS_SKY;
}

static BOOL LaunchPass_Wide( entvars_t *pev, const Vector &vecFloor )
{
	static const Vector s_vecAround[] = { Vector( 10, 0, 0 ), Vector( -10, 0, 0 ), Vector( 0, 10, 0 ), Vector( 0, -10, 0 ) };
	int iHeld = 0;
	for ( int i = 0; i < ARRAYSIZE( s_vecAround ); i++ )
	{
		const Vector vecAt = vecFloor + s_vecAround[i];
		TraceResult tr;
		UTIL_TraceLine( vecAt + Vector( 0, 0, 4 ), vecAt - Vector( 0, 0, 18 ), ignore_monsters, ENT( pev ), &tr );
		if ( tr.fStartSolid || tr.flFraction < 1.0f )
			iHeld++;
	}
	return iHeld >= 3;
}

static void LaunchPass_Solid( entvars_t *pev )
{
	pev->movetype = pev->iuser4;
	pev->flags &= ~FL_ONGROUND;
	if ( LaunchPass_IsFree( pev, pev->origin ) )
		return;

	Vector vecLevel( pev->velocity.x, pev->velocity.y, 0 );
	vecLevel = vecLevel.Normalize();
	for ( int iFar = 4; iFar <= (int)LAUNCH_PASS_THICK + 32; iFar += 4 )
	{
		for ( int iUp = 0; iUp <= 36; iUp += 12 )
		{
			const Vector vecSpot = pev->origin + vecLevel * (float)iFar + Vector( 0, 0, iUp );
			if ( LaunchPass_IsFree( pev, vecSpot ) )
			{
				UTIL_SetOrigin( pev, vecSpot );
				return;
			}
		}
	}
	pev->velocity.x = pev->velocity.y = 0;
	UTIL_SetOrigin( pev, pev->vuser4 );
}

static void LaunchPass_Ghost( entvars_t *pev )
{
	if ( gpGlobals->time - pev->fuser4 >= LAUNCH_PASS_TIME )
	{
		LaunchPass_Solid( pev );
		return;
	}

	if ( pev->iuser4 != MOVETYPE_BOUNCEMISSILE )
	{
		const float flGravity = CVAR_GET_FLOAT( "sv_gravity" ) * ( pev->gravity ? pev->gravity : 1.0f );
		pev->velocity.z -= flGravity * gpGlobals->frametime;
	}

	const Vector vecMiddle = ( pev->mins + pev->maxs ) * 0.5f;
	Vector vecNext = pev->origin + pev->velocity * gpGlobals->frametime;
	TraceResult tr;

	UTIL_TraceLine( pev->origin + vecMiddle, vecNext + vecMiddle, dont_ignore_monsters, ENT( pev ), &tr );
	if ( tr.pHit && tr.pHit != pev->owner && ( tr.pHit->v.flags & ( FL_CLIENT | FL_MONSTER ) ) )
	{
		LaunchPass_Solid( pev );
		return;
	}

	if ( pev->velocity.z < 0 )
	{
		const Vector vecFoot( vecMiddle.x, vecMiddle.y, pev->mins.z );
		UTIL_TraceLine( pev->origin + vecFoot + Vector( 0, 0, 1 ), vecNext + vecFoot, ignore_monsters, ENT( pev ), &tr );
		if ( tr.fStartSolid )
			pev->velocity.z = 0;
		else if ( tr.flFraction < 1.0f && tr.vecPlaneNormal.z > 0.7f && LaunchPass_Wide( pev, tr.vecEndPos ) )
		{
			UTIL_SetOrigin( pev, tr.vecEndPos - vecFoot + Vector( 0, 0, 1 ) );
			LaunchPass_Solid( pev );
			return;
		}
	}
	else
	{
		const Vector vecHead( vecMiddle.x, vecMiddle.y, pev->maxs.z );
		UTIL_TraceLine( pev->origin + vecHead, vecNext + vecHead, ignore_monsters, ENT( pev ), &tr );
		if ( !tr.fStartSolid && tr.flFraction < 1.0f && tr.vecPlaneNormal.z < -0.7f )
			pev->velocity.z = 0;
	}

	vecNext = pev->origin + pev->velocity * gpGlobals->frametime;
	const int iContents = UTIL_PointContents( vecNext + vecMiddle );
	if ( iContents == CONTENTS_SKY || ( iContents == CONTENTS_SOLID && ( vecNext - pev->vuser4 ).Length() > (int)LAUNCH_PASS_THICK + 32 ) )
	{
		pev->velocity.x = pev->velocity.y = 0;
		UTIL_SetOrigin( pev, pev->vuser4 );
		LaunchPass_Solid( pev );
		return;
	}
	if ( LaunchPass_IsFree( pev, pev->origin ) )
		pev->vuser4 = pev->origin;
}

void LaunchPass_Frame( void )
{
	static const char *const s_szThrown[] = { "rpg_mine_sci", "rpg_mine_turret", "rpg_mine_sphere" };
	for ( int i = 0; i < ARRAYSIZE( s_szThrown ); i++ )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, s_szThrown[i] ) ) != NULL )
		{
			entvars_t *pev = pEntity->pev;
			if ( ( pev->flags & FL_KILLME ) || pev->solid == SOLID_NOT || ( pev->effects & EF_NODRAW ) )
				continue;
			if ( pev->movetype == MOVETYPE_NOCLIP )
				LaunchPass_Ghost( pev );
			if ( LaunchSmall_Is( pev ) )
			{
				const float flAge = gpGlobals->time - pev->fuser4;
				if ( flAge >= LAUNCH_PASS_TIME )
					LaunchSmall_Grow( pev );
				else
					pev->scale = LAUNCH_SMALL_SCALE + ( 1.0f - LAUNCH_SMALL_SCALE ) * flAge / LAUNCH_PASS_TIME;
			}
		}
	}
}

static void RemoveByThrower( const char *pszClassname, edict_t *pThrower )
{
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityByClassname( pEntity, pszClassname ) ) != NULL )
	{
		if ( pEntity->pev->euser4 == pThrower )
		{
			STOP_SOUND( pEntity->edict(), CHAN_VOICE, "weapons/rocket1.wav" );
			UTIL_Remove( pEntity );
		}
	}
}

void RpgMine_RemoveAll( edict_t *pThrower )
{
	for ( int i = 0; i < ARRAYSIZE( s_szMine ); i++ )
		RemoveByThrower( s_szMine[i], pThrower );
	for ( int i = 0; i < ARRAYSIZE( s_szShots ); i++ )
		RemoveByThrower( s_szShots[i], pThrower );
}
