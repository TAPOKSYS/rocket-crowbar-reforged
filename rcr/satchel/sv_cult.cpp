#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "items/item_evolution.h"
#include "rcr/effects/sv_effects.h"
#include "core/player.h"
#include "shake.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "rcr/satchel/numbers.h"
#include "rcr/satchel/sv_common.h"
#include "rcr/satchel/sv_cult.h"

#define CRAB_THINK 0.05f
#define TRAIL_POINTS 160
#define KILL_NAME  "headcrab"

struct Servant
{
	int iUser;
	EHANDLE hMaster;
	int iMaster;
	float flHealth;
	float flLast;
	float flNextShow;
	char szModel[64];
};

static Servant s_aServant[33];
static bool s_bDraining;

struct Trail
{
	Vector aPoint[TRAIL_POINTS];
	int iNext;
	int iCount;
};

static Trail s_aTrail[33];
static float s_flNextTrail;

static CBasePlayer *PlayerAt( int i )
{
	CBaseEntity *pEnt = UTIL_PlayerByIndex( i );
	return ( pEnt && !FStringNull( pEnt->pev->netname ) ) ? (CBasePlayer *)pEnt : NULL;
}

static Servant *Record( edict_t *pEdict )
{
	if ( !pEdict )
		return NULL;
	const int i = ENTINDEX( pEdict );
	if ( i < 1 || i > 32 || s_aServant[i].iUser == 0 || s_aServant[i].iUser != GETPLAYERUSERID( pEdict ) )
		return NULL;
	return &s_aServant[i];
}

static CBasePlayer *Master( const Servant &s )
{
	CBaseEntity *pEnt = (CBaseEntity *)const_cast<EHANDLE &>( s.hMaster );
	if ( !pEnt || GETPLAYERUSERID( pEnt->edict() ) != s.iMaster )
		return NULL;
	return (CBasePlayer *)pEnt;
}

bool Cult_Allied( edict_t *pOne, edict_t *pOther )
{
	if ( !pOne || !pOther || pOne == pOther )
		return false;
	const Servant *p = Record( pOne );
	if ( p && Master( *p ) && Master( *p )->edict() == pOther )
		return true;
	p = Record( pOther );
	return p && Master( *p ) && Master( *p )->edict() == pOne;
}

bool Cult_CanTakeDamage( CBaseEntity *pVictim, CBaseEntity *pAttacker )
{
	if ( s_bDraining || !pVictim || !pAttacker )
		return true;
	return !Cult_Allied( pVictim->edict(), pAttacker->edict() );
}

bool Cult_IsServant( CBaseEntity *pPlayer )
{
	return pPlayer && Record( pPlayer->edict() ) != NULL;
}

bool Cult_ServantEdict( edict_t *pEdict )
{
	return Record( pEdict ) != NULL;
}

static void SetModel( CBasePlayer *pPlayer, const char *pszModel )
{
	if ( g_pGameRules->IsTeamplay() )
		return;
	g_engfuncs.pfnSetClientKeyValue( pPlayer->entindex(), g_engfuncs.pfnGetInfoKeyBuffer( pPlayer->edict() ),
	                                 "model", (char *)pszModel );
}

static bool HasServant( CBasePlayer *pOwner )
{
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = PlayerAt( i );
		const Servant *p     = pPlayer ? Record( pPlayer->edict() ) : NULL;
		if ( p && Master( *p ) == pOwner )
			return true;
	}
	return false;
}

static void Release( int i, CBasePlayer *pPlayer )
{
	if ( pPlayer )
	{
		SetModel( pPlayer, s_aServant[i].szModel );
		UTIL_ScreenFade( pPlayer, Vector( 40, 170, 40 ), 0.5f, 0, 60, FFADE_IN );
		if ( pPlayer->IsAlive() )
			ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "The headcrab fell off. You are free\n" );
	}
	s_aServant[i].iUser   = 0;
	s_aServant[i].hMaster = NULL;
}

static void Initiate( CBasePlayer *pVictim, CBasePlayer *pMaster )
{
	const int i = pVictim->entindex();
	Servant &s  = s_aServant[i];

	const char *pszModel = g_engfuncs.pfnInfoKeyValue( g_engfuncs.pfnGetInfoKeyBuffer( pVictim->edict() ), "model" );
	strncpy( s.szModel, pszModel, sizeof( s.szModel ) - 1 );
	s.szModel[sizeof( s.szModel ) - 1] = '\0';

	s.iUser      = GETPLAYERUSERID( pVictim->edict() );
	s.hMaster    = pMaster;
	s.iMaster    = GETPLAYERUSERID( pMaster->edict() );
	s.flHealth   = SLAVE_HEALTH;
	s.flLast     = gpGlobals->time;
	s.flNextShow = 0;

	pVictim->pev->health     = SLAVE_HEALTH;
	pVictim->pev->armorvalue = 0;
	SetModel( pVictim, SLAVE_MODEL );

	EMIT_SOUND( pVictim->edict(), CHAN_VOICE, "headcrab/hc_headbite.wav", 1, ATTN_NORM );
	ClientPrint( pMaster->pev, HUD_PRINTCENTER, UTIL_VarArgs( "%s serves you now\n", STRING( pVictim->pev->netname ) ) );
	UTIL_LogPrintf( "Cult: %s serves %s\n", STRING( pVictim->pev->netname ), STRING( pMaster->pev->netname ) );
}

static void ShowService( CBasePlayer *pPlayer, CBasePlayer *pMaster )
{
	if ( pPlayer->pev->flags & FL_FAKECLIENT )
		return;
	UTIL_ScreenFade( pPlayer, Vector( 40, 170, 40 ), 0.2f, 1.0f, 45, FFADE_IN );

	hudtextparms_t text;
	memset( &text, 0, sizeof( text ) );
	text.x = -1;
	text.y = 0.2f;
	text.r1 = 120, text.g1 = 255, text.b1 = 100, text.a1 = 255;
	text.holdTime = 1.1f;
	text.channel  = 3;
	UTIL_HudMessage( pPlayer, text, UTIL_VarArgs( "YOU SERVE %s\nKill to stay alive", STRING( pMaster->pev->netname ) ) );
}

static void RecordTrails( void )
{
	if ( gpGlobals->time < s_flNextTrail && s_flNextTrail - gpGlobals->time < 1.0f )
		return;
	s_flNextTrail = gpGlobals->time + 0.2f;

	for ( int i = 1; i <= gpGlobals->maxClients && i <= 32; i++ )
	{
		Trail &t             = s_aTrail[i];
		CBasePlayer *pPlayer = PlayerAt( i );
		if ( !pPlayer || !pPlayer->IsAlive() || pPlayer->IsObserver() )
		{
			t.iCount = 0;
			continue;
		}
		if ( t.iCount )
		{
			const float fl = ( pPlayer->pev->origin - t.aPoint[( t.iNext + TRAIL_POINTS - 1 ) % TRAIL_POINTS] ).Length();
			if ( fl < 40 )
				continue;
			if ( fl > 300 )
				t.iCount = 0;
		}
		t.aPoint[t.iNext] = pPlayer->pev->origin;
		t.iNext           = ( t.iNext + 1 ) % TRAIL_POINTS;
		if ( t.iCount < TRAIL_POINTS )
			t.iCount++;
	}
}

void Cult_Frame( void )
{
	RecordTrails();

	for ( int i = 1; i <= gpGlobals->maxClients && i <= 32; i++ )
	{
		Servant &s = s_aServant[i];
		if ( s.iUser == 0 )
			continue;
		CBasePlayer *pPlayer = PlayerAt( i );
		if ( !pPlayer || GETPLAYERUSERID( pPlayer->edict() ) != s.iUser )
		{
			s.iUser = 0;
			continue;
		}
		CBasePlayer *pMaster = Master( s );
		if ( !pPlayer->IsAlive() || TestMode_BlocksEffects( pPlayer ) || !pMaster || !pMaster->IsAlive() || pMaster->IsObserver() || gpGlobals->time < s.flLast )
		{
			Release( i, pPlayer );
			continue;
		}

		const float flTime = gpGlobals->time - s.flLast;
		s.flLast           = gpGlobals->time;
		s.flHealth -= flTime * SLAVE_DRAIN;
		if ( pPlayer->pev->health < ceil( s.flHealth + flTime * SLAVE_DRAIN ) )
			s.flHealth = pPlayer->pev->health - flTime * SLAVE_DRAIN;
		pPlayer->pev->armorvalue = 0;
		Fx_Tile( pPlayer, FX_CRAB );

		if ( s.flHealth <= 0 )
		{
			pPlayer->pev->health = 1;
			s_bDraining          = true;
			pPlayer->TakeDamage( pPlayer->pev, pMaster->pev, 1000, DMG_NEVERGIB );
			s_bDraining = false;
			Release( i, pPlayer );
			continue;
		}
		pPlayer->pev->health = ceil( s.flHealth );

		if ( gpGlobals->time >= s.flNextShow )
		{
			s.flNextShow = gpGlobals->time + 1.0f;
			ShowService( pPlayer, pMaster );
		}
	}
}

const char *Cult_CreditKill( CBasePlayer *pVictim, entvars_t **ppKiller, entvars_t **ppInflictor )
{
	if ( s_bDraining && Record( pVictim->edict() ) )
		return KILL_NAME;

	if ( !*ppKiller || !( ( *ppKiller )->flags & FL_CLIENT ) || *ppKiller == pVictim->pev )
		return NULL;
	edict_t *pKiller = ENT( *ppKiller );
	Servant *p       = Record( pKiller );
	if ( !p )
		return NULL;
	CBasePlayer *pMaster = Master( *p );
	if ( !pMaster || pMaster == pVictim )
		return NULL;

	CBasePlayer *pServant = PlayerAt( ENTINDEX( pKiller ) );
	if ( pServant && pServant->IsAlive() )
	{
		p->flHealth             = min< float >( p->flHealth + SLAVE_KILL_GAIN, SLAVE_HEALTH );
		pServant->pev->health   = ceil( p->flHealth );
	}
	*ppKiller    = pMaster->pev;
	*ppInflictor = pMaster->pev;
	return KILL_NAME;
}


class CCultCrab : public CBaseAnimating
{
  public:
	void Spawn( void );
	void Precache( void );
	int Classify( void ) { return CLASS_ALIEN_PREY; }
	int BloodColor( void ) { return BLOOD_COLOR_YELLOW; }
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void EXPORT HuntThink( void );
	void ShortenLife( float flBy ) { m_flEnd -= flBy; }
	void Launch( const Vector &vecVelocity );

	EHANDLE m_hMaster;

  private:
	void Die( void );
	void Anim( int iActivity );
	CBasePlayer *FindVictim( CBasePlayer *pMaster );
	bool Sees( CBaseEntity *pOther );
	bool SeesPoint( const Vector &vecAt );
	bool TrailGoal( int iPlayer, Vector &vecGoal );
	void Search( CBasePlayer *pVictim );

	SatchelSteer m_Steer;
	Vector m_vecDetour;
	Vector m_vecCheck;
	float m_flDetourUntil;
	float m_flNextCheck;

	float m_flEnd;
	float m_flFall;
	float m_flNextSearch;
	float m_flNextJump;
	bool m_bInAir;
	Vector m_vecFly;
	EHANDLE m_hVictim;
};

LINK_ENTITY_TO_CLASS( monster_rcr_cultcrab, CCultCrab );

void CCultCrab::Precache( void )
{
	PRECACHE_MODEL( "models/rcr_crab.mdl" );
	PRECACHE_MODEL( "models/player/" SLAVE_MODEL "/" SLAVE_MODEL ".mdl" );
	PRECACHE_SOUND( "headcrab/hc_attack1.wav" );
	PRECACHE_SOUND( "headcrab/hc_headbite.wav" );
	PRECACHE_SOUND( "headcrab/hc_die1.wav" );
}

void CCultCrab::Anim( int iActivity )
{
	const int iSequence = LookupActivity( iActivity );
	if ( iSequence >= 0 && pev->sequence != iSequence )
	{
		pev->sequence = iSequence;
		pev->frame    = 0;
		ResetSequenceInfo();
	}
}

void CCultCrab::Spawn( void )
{
	Precache();
	pev->movetype   = MOVETYPE_NOCLIP;
	pev->solid      = SOLID_BBOX;
	pev->takedamage = DAMAGE_YES;
	pev->health     = CRAB_HEALTH;
	SET_MODEL( ENT( pev ), "models/rcr_crab.mdl" );
	UTIL_SetSize( pev, Vector( -12, -12, 0 ), Vector( 12, 12, 24 ) );
	UTIL_SetOrigin( pev, pev->origin );
	pev->sequence = -1;
	Anim( ACT_RUN );

	m_flEnd = gpGlobals->time + CRAB_LIFE_TIME;
	SetThink( &CCultCrab::HuntThink );
	pev->nextthink = gpGlobals->time + CRAB_THINK;
}

void CCultCrab::Launch( const Vector &vecVelocity )
{
	m_vecFly = vecVelocity;
	m_bInAir = true;
	Anim( ACT_RANGE_ATTACK1 );
	EMIT_SOUND( edict(), CHAN_VOICE, "headcrab/hc_attack1.wav", 1, ATTN_NORM );
}

int CCultCrab::TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType )
{
	if ( pev->takedamage == DAMAGE_NO )
		return 0;
	pev->health -= flDamage;
	if ( pev->health <= 0 )
		Die();
	return 1;
}

void CCultCrab::Die( void )
{
	pev->takedamage = DAMAGE_NO;
	pev->solid      = SOLID_NOT;
	EMIT_SOUND( edict(), CHAN_VOICE, "headcrab/hc_die1.wav", 1, ATTN_NORM );
	UTIL_BloodDrips( pev->origin + Vector( 0, 0, 12 ), g_vecZero, BLOOD_COLOR_YELLOW, 80 );
	pev->effects |= EF_NODRAW;
	SetThink( &CBaseEntity::SUB_Remove );
	pev->nextthink = gpGlobals->time + 0.5f;
}

bool CCultCrab::SeesPoint( const Vector &vecAt )
{
	TraceResult tr;
	UTIL_TraceLine( pev->origin + Vector( 0, 0, 20 ), vecAt, ignore_monsters, edict(), &tr );
	return tr.flFraction >= 1.0f;
}

bool CCultCrab::Sees( CBaseEntity *pOther )
{
	return SeesPoint( pOther->EyePosition() );
}

CBasePlayer *CCultCrab::FindVictim( CBasePlayer *pMaster )
{
	CBasePlayer *pBest = NULL;
	float flBest       = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pTry = PlayerAt( i );
		if ( !pTry || TestMode_BlocksEffects( pTry ) || !Satchel_IsEnemy( pMaster, pTry ) || Record( pTry->edict() ) )
			continue;
		const float fl = ( pTry->pev->origin - pev->origin ).Length() * ( Sees( pTry ) ? 0.3f : 1.0f );
		if ( !pBest || fl < flBest )
		{
			pBest  = pTry;
			flBest = fl;
		}
	}
	return pBest;
}

bool CCultCrab::TrailGoal( int iPlayer, Vector &vecGoal )
{
	const Trail &t = s_aTrail[iPlayer];
	for ( int k = 1; k <= t.iCount; k++ )
	{
		const Vector &vecAt = t.aPoint[( t.iNext + TRAIL_POINTS - k ) % TRAIL_POINTS];
		if ( !SeesPoint( vecAt ) )
			continue;
		if ( ( vecAt - pev->origin ).Length2D() < 48 )
		{
			if ( k == 1 )
				return false;
			vecGoal = t.aPoint[( t.iNext + TRAIL_POINTS - k + 1 ) % TRAIL_POINTS];
			return true;
		}
		vecGoal = vecAt;
		return true;
	}
	return false;
}

void CCultCrab::Search( CBasePlayer *pVictim )
{
	Anim( ACT_RUN );

	Vector vecGoal;
	bool bDetour = gpGlobals->time < m_flDetourUntil;
	if ( !bDetour )
	{
		if ( pVictim && Sees( pVictim ) )
			vecGoal = pVictim->pev->origin;
		else if ( pVictim && TrailGoal( pVictim->entindex(), vecGoal ) )
		{
		}
		else if ( pVictim )
			vecGoal = pVictim->pev->origin;
		else
		{
			bDetour = true;
			const float fl  = RANDOM_FLOAT( 0, 2 * M_PI );
			m_vecDetour     = pev->origin + Vector( cos( fl ) * 700, sin( fl ) * 700, 0 );
			m_flDetourUntil = gpGlobals->time + 2.5f;
		}
	}
	if ( bDetour )
		vecGoal = m_vecDetour;

	const Vector vecRun = Satchel_Round( this, vecGoal, &m_Steer );
	const bool bFree    = Satchel_Crawl( this, vecRun, CRAB_SPEED, CRAB_THINK, &m_flFall, CRAB_LEDGE );

	bool bStuck = !bFree && !m_Steer.iSide;
	if ( gpGlobals->time >= m_flNextCheck )
	{
		if ( m_flNextCheck != 0 && ( pev->origin - m_vecCheck ).Length() < 40 )
			bStuck = true;
		m_vecCheck    = pev->origin;
		m_flNextCheck = gpGlobals->time + 0.8f;
	}
	if ( bStuck )
	{
		m_Steer.iSide = -m_Steer.iSide;
		m_Steer.flUntil = gpGlobals->time + 1.0f;
		const float fl  = RANDOM_FLOAT( 0, 2 * M_PI );
		m_vecDetour     = pev->origin + Vector( cos( fl ) * 500, sin( fl ) * 500, 0 );
		m_flDetourUntil = gpGlobals->time + RANDOM_FLOAT( 0.6f, 1.4f );
	}
}

void CCultCrab::HuntThink( void )
{
	pev->nextthink = gpGlobals->time + CRAB_THINK;
	StudioFrameAdvance();

	CBasePlayer *pMaster = (CBasePlayer *)(CBaseEntity *)m_hMaster;
	if ( !pMaster || !pMaster->IsAlive() || gpGlobals->time >= m_flEnd || !IsInWorld() )
	{
		Die();
		return;
	}

	CBasePlayer *pVictim = (CBasePlayer *)(CBaseEntity *)m_hVictim;
	if ( pVictim && ( TestMode_BlocksEffects( pVictim ) || !Satchel_IsEnemy( pMaster, pVictim ) || Record( pVictim->edict() ) ) )
		pVictim = NULL;

	if ( m_bInAir )
	{
		CBasePlayer *pNear = FindVictim( pMaster );
		if ( pNear && ( pNear->pev->origin - pev->origin ).Length() < 52 )
		{
			PowerUp_AttackHit( pNear, pev, pMaster->pev );
			Initiate( pNear, pMaster );
			UTIL_Remove( this );
			return;
		}
		if ( !Satchel_Fly( this, m_vecFly, CRAB_THINK ) )
		{
			m_bInAir      = false;
			m_flFall      = 0;
			m_flNextJump  = gpGlobals->time + 1.0f;
			Anim( ACT_RUN );
		}
		return;
	}

	if ( gpGlobals->time >= m_flNextSearch )
	{
		m_flNextSearch = gpGlobals->time + ( pVictim ? 1.0f : 0.3f );
		pVictim        = FindVictim( pMaster );
	}
	m_hVictim = pVictim;
	if ( !pVictim )
	{
		Search( NULL );
		return;
	}

	const Vector vecTo = pVictim->pev->origin - pev->origin;
	if ( vecTo.Length() < CRAB_JUMP_RANGE && gpGlobals->time >= m_flNextJump && Sees( pVictim ) )
	{
		const float flFly  = 0.35f;
		const Vector vecAt = pVictim->pev->origin + Vector( 0, 0, 20 ) + pVictim->pev->velocity * ( flFly * 0.5f );
		m_vecFly           = ( vecAt - pev->origin ) * ( 1.0f / flFly );
		m_vecFly.z += 400 * flFly;
		pev->angles.y = UTIL_VecToYaw( vecTo );
		m_bInAir      = true;
		Anim( ACT_RANGE_ATTACK1 );
		EMIT_SOUND( edict(), CHAN_VOICE, "headcrab/hc_attack1.wav", 1, ATTN_NORM );
		return;
	}
	Search( pVictim );
}

int Cult_ReleaseCrab( CBasePlayer *pOwner, float flWeaken )
{
	bool bBusy        = HasServant( pOwner );
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, "monster_rcr_cultcrab" ) ) != NULL )
	{
		if ( (CBaseEntity *)( (CCultCrab *)pEnt )->m_hMaster == pOwner && pEnt->pev->takedamage != DAMAGE_NO )
			bBusy = true;
	}
	if ( bBusy )
	{
		ClientPrint( pOwner->pev, HUD_PRINTCENTER, "One servant at a time\n" );
		return FALSE;
	}

	UTIL_MakeVectors( pOwner->pev->v_angle );
	Vector vecSrc = pOwner->pev->origin;
	TraceResult tr;
	UTIL_TraceHull( vecSrc, vecSrc + gpGlobals->v_forward * 48, ignore_monsters, head_hull, pOwner->edict(), &tr );
	vecSrc = tr.vecEndPos - Vector( 0, 0, 12 );

	CCultCrab *pCrab = (CCultCrab *)CBaseEntity::Create( "monster_rcr_cultcrab", vecSrc, Vector( 0, pOwner->pev->v_angle.y, 0 ) );
	if ( !pCrab )
		return FALSE;
	pCrab->m_hMaster = pOwner;
	pCrab->ShortenLife( CRAB_LIFE_TIME * flWeaken );
	UTIL_MakeVectors( pOwner->pev->v_angle );
	pCrab->Launch( Satchel_CrabThrow( pOwner ) );
	return TRUE;
}
