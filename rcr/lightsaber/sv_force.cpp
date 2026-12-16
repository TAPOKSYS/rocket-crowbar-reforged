#include "rcr/testmode/sv_testmode.h"
#include "core/extdll.h"
#include "core/util.h"
#include "shake.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "core/player.h"
#include "items/item_evolution.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "rcr/lightsaber/weapon_lightsaber.h"
#include "rcr/lightsaber/sv_force.h"
#include "rcr/effects/sv_effects.h"

#define SABER_GUARD_POWER  0.3f
#define SABER_GUARD_SHIELD 0.5f

#define ARC_COS    0.5f
#define ARC_HEIGHT 24.0f

#define GRIP_HOLD       70.0f
#define GRIP_RANGE      280.0f
#define GRIP_CONE       0.9f
#define GRIP_BREAK      420.0f
#define GRIP_BLIND_TIME 0.5f
#define GRIP_LIFT       40.0f
#define GRIP_LIGHTNING  250.0f
#define GRIP_GLOW       Vector( 70, 130, 255 )
#define GRIP_GLOW_AMT   40

static bool s_bPierce;
static const char *s_pszKillName;
static CBasePlayer *s_pKillOwner;
static int s_iBeam;
static int s_iRing;

float Lightsaber_DamageScale( CBasePlayer *pPlayer )
{
	CBasePlayerItem *pItem = pPlayer->m_pActiveItem;
	if ( !pItem || pItem->m_iId != WEAPON_LIGHTSABER )
		return 1.0f;
	if ( pPlayer->m_bPowerUp )
		return SABER_GUARD_POWER;
	if ( ( (CLightsaber *)pItem )->m_flChargeStart > 0 && ( pPlayer->pev->button & IN_ATTACK2 ) && !( pPlayer->pev->flags & FL_FROZEN ) )
		return SABER_GUARD_SHIELD;
	return 1.0f;
}

bool Lightsaber_TakePierce( void )
{
	const bool b = s_bPierce;
	s_bPierce    = false;
	return b;
}

void Lightsaber_Hurt( CBaseEntity *pVictim, CBasePlayer *pAttacker, float flDamage, int bitsDamage, BOOL bPierce, const char *pszKillName )
{
	s_bPierce     = bPierce != FALSE;
	s_pszKillName = pszKillName;
	s_pKillOwner  = pAttacker;
	pVictim->TakeDamage( pAttacker->pev, pAttacker->pev, flDamage, bitsDamage );
	s_bPierce     = false;
	s_pszKillName = NULL;
	s_pKillOwner  = NULL;
}

const char *Lightsaber_KillName( entvars_t *pevKiller )
{
	return ( s_pKillOwner && s_pKillOwner->pev == pevKiller ) ? s_pszKillName : NULL;
}

static BOOL IsEnemy( CBaseEntity *pVictim, CBasePlayer *pHolder )
{
	if ( !pVictim || pVictim == pHolder || !( pVictim->pev->flags & ( FL_CLIENT | FL_MONSTER ) ) ||
	     TestMode_BlocksEffects( pVictim ) )
		return FALSE;
	if ( !pVictim->IsAlive() || pVictim->pev->health <= 0 || pVictim->pev->takedamage == DAMAGE_NO || ( pVictim->pev->effects & EF_NODRAW ) )
		return FALSE;
	if ( g_pGameRules->PlayerRelationship( pHolder, pVictim ) == GR_TEAMMATE )
		return FALSE;
	return !pVictim->IsPlayer() || g_pGameRules->FPlayerCanTakeDamage( (CBasePlayer *)pVictim, pHolder );
}

bool Lightsaber_InArc( CBasePlayer *pHolder, CBaseEntity *pVictim, float flReach )
{
	if ( !IsEnemy( pVictim, pHolder ) )
		return false;
	const Vector vecSrc = pHolder->GetGunPosition();
	const Vector vecMin = pVictim->pev->absmin, vecMax = pVictim->pev->absmax;
	const Vector vecNear( max( vecMin.x, min( vecSrc.x, vecMax.x ) ), max( vecMin.y, min( vecSrc.y, vecMax.y ) ),
	                      max( vecMin.z, min( vecSrc.z, vecMax.z ) ) );
	if ( ( vecNear - vecSrc ).Length() > flReach )
		return false;

	const Vector vecTo = pVictim->Center() - vecSrc;
	UTIL_MakeVectors( Vector( 0, pHolder->pev->v_angle.y, 0 ) );
	const Vector vecAhead = gpGlobals->v_forward;
	const float flFlat    = sqrt( vecTo.x * vecTo.x + vecTo.y * vecTo.y );
	if ( flFlat > 1.0f && ( vecTo.x * vecAhead.x + vecTo.y * vecAhead.y ) / flFlat < ARC_COS )
		return false;

	UTIL_MakeVectors( pHolder->pev->v_angle );
	const float flAimZ = vecSrc.z + gpGlobals->v_forward.z * vecTo.Length();
	if ( flAimZ < vecMin.z - ARC_HEIGHT || flAimZ > vecMax.z + ARC_HEIGHT )
		return false;

	TraceResult tr;
	UTIL_TraceLine( vecSrc, pVictim->Center(), ignore_monsters, pHolder->edict(), &tr );
	return tr.flFraction >= 1.0f || tr.pHit == pVictim->edict();
}

static Vector HoldPoint( CBasePlayer *pHolder, CBaseEntity *pVictim, const Vector &vecElse )
{
	UTIL_MakeVectors( Vector( 0, pHolder->pev->v_angle.y, 0 ) );
	TraceResult tr;
	UTIL_TraceHull( pHolder->pev->origin, pHolder->pev->origin + gpGlobals->v_forward * GRIP_HOLD + Vector( 0, 0, GRIP_LIFT ),
	                ignore_monsters, ( pVictim->pev->flags & FL_DUCKING ) ? head_hull : human_hull, pHolder->edict(), &tr );
	return ( tr.fStartSolid || tr.fAllSolid ) ? vecElse : tr.vecEndPos;
}

class CSaberGrip : public CBaseEntity
{
  public:
	void Start( CBasePlayer *pHolder, CBaseEntity *pVictim );
	void EXPORT HoldThink( void );
	void Release( void );
	void Strike( CBasePlayer *pHolder, CBaseEntity *pVictim );
	void Glow( CBaseEntity *pVictim );
	void Effects( CBasePlayer *pHolder, CBaseEntity *pVictim );

	int m_iOldFx, m_iOldAmt;
	Vector m_vecOldColor;
	float m_flNextArc, m_flNextRing, m_flNextFade;
	EHANDLE m_hHolder, m_hVictim;
	int m_iHolderId, m_iVictimId;
	Vector m_vecHold;
	float m_flSeen, m_flFrameRate, m_flNextSpark, m_flNextHum;
};

LINK_ENTITY_TO_CLASS( rcr_saber_grip, CSaberGrip );

static int UserId( CBaseEntity *p )
{
	return p->IsPlayer() ? GETPLAYERUSERID( p->edict() ) : 0;
}

void CSaberGrip::Start( CBasePlayer *pHolder, CBaseEntity *pVictim )
{
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;
	pev->effects  = EF_NODRAW;
	pev->owner    = pHolder->edict();
	m_hHolder     = pHolder;
	m_hVictim     = pVictim;
	m_iHolderId   = UserId( pHolder );
	m_iVictimId   = UserId( pVictim );
	m_flFrameRate = pVictim->pev->framerate;
	m_flSeen      = gpGlobals->time;
	m_flNextSpark = m_flNextHum = 0;
	m_flNextArc = m_flNextRing = m_flNextFade = 0;
	m_iOldFx      = pVictim->pev->renderfx;
	m_iOldAmt     = (int)pVictim->pev->renderamt;
	m_vecOldColor = pVictim->pev->rendercolor;

	m_vecHold = pVictim->pev->origin;

	pVictim->pev->flags &= ~FL_ONGROUND;
	SetThink( &CSaberGrip::HoldThink );
	pev->nextthink = gpGlobals->time;
}

void CSaberGrip::HoldThink( void )
{
	CBasePlayer *pHolder = (CBasePlayer *)(CBaseEntity *)m_hHolder;
	CBaseEntity *pVictim = m_hVictim;

	if ( !pHolder || UserId( pHolder ) != m_iHolderId || !pHolder->IsAlive() || !pHolder->m_bPowerUp || pHolder->pev->takedamage == DAMAGE_NO ||
	     !pHolder->m_pActiveItem || pHolder->m_pActiveItem->m_iId != WEAPON_LIGHTSABER ||
	     !pVictim || UserId( pVictim ) != m_iVictimId || !IsEnemy( pVictim, pHolder ) ||
	     ( pHolder->pev->flags & FL_FROZEN ) )
	{
		Release();
		return;
	}

	const BOOL bSeen = pHolder->FVisible( pVictim );
	if ( bSeen )
		m_flSeen = gpGlobals->time;
	if ( ( pVictim->pev->origin - pHolder->pev->origin ).Length() > GRIP_BREAK || gpGlobals->time - m_flSeen > GRIP_BLIND_TIME )
	{
		Release();
		return;
	}

	if ( !( pHolder->pev->button & IN_ATTACK2 ) )
	{
		Release();
		if ( bSeen )
		{
			PowerUpAttack attack( pHolder, 50 );
			Strike( pHolder, pVictim );
		}
		return;
	}

	m_vecHold              = HoldPoint( pHolder, pVictim, m_vecHold );
	pVictim->pev->velocity = ( m_vecHold - pVictim->pev->origin ) * 8 + pHolder->pev->velocity;
	if ( pVictim->IsPlayer() )
	{
		CBasePlayer *pPlayer = (CBasePlayer *)pVictim;
		pPlayer->pev->flags |= FL_FROZEN;
		Fx_Tile( pPlayer, FX_GRIP );
		pPlayer->pev->flags &= ~FL_ONGROUND;
		pPlayer->m_iHideHUD |= HIDEHUD_WEAPONS;
		pPlayer->m_flFallVelocity = 0;
#if defined( CLIENT_WEAPONS )
		pPlayer->m_flNextAttack = max( (float)pPlayer->m_flNextAttack, 0.2f );
#else
		pPlayer->m_flNextAttack = max( (float)pPlayer->m_flNextAttack, gpGlobals->time + 0.2f );
#endif
	}
	else
	{
		pVictim->pev->framerate = 0;
		pVictim->pev->nextthink = max( (float)pVictim->pev->nextthink, gpGlobals->time + 0.2f );
		UTIL_SetOrigin( pVictim->pev, m_vecHold );
		pVictim->pev->velocity = g_vecZero;
	}

	if ( gpGlobals->time >= m_flNextHum )
	{
		m_flNextHum = gpGlobals->time + 1.4f;
		EMIT_SOUND( ENT( pVictim->pev ), CHAN_ITEM, "rcr/saber/grip.wav", 0.8, ATTN_NORM );
	}
	Effects( pHolder, pVictim );
	pev->nextthink = gpGlobals->time;
}

void CSaberGrip::Glow( CBaseEntity *pVictim )
{
	entvars_t *v = pVictim->pev;
	if ( v->renderfx != kRenderFxGlowShell || v->rendercolor != GRIP_GLOW )
	{
		m_iOldFx      = v->renderfx;
		m_iOldAmt     = (int)v->renderamt;
		m_vecOldColor = v->rendercolor;
		v->renderfx    = kRenderFxGlowShell;
		v->rendercolor = GRIP_GLOW;
	}
	v->renderamt = GRIP_GLOW_AMT + 14 * sin( gpGlobals->time * 9 );
}

static void BeamLook( int iLife, int iWidth, int iNoise, int r, int g, int b, int iBright, int iScroll )
{
	WRITE_BYTE( 0 );
	WRITE_BYTE( 20 );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( iNoise );
	WRITE_BYTE( r );
	WRITE_BYTE( g );
	WRITE_BYTE( b );
	WRITE_BYTE( iBright );
	WRITE_BYTE( iScroll );
}

void CSaberGrip::Effects( CBasePlayer *pHolder, CBaseEntity *pVictim )
{
	Glow( pVictim );
	const float flNow = gpGlobals->time;
	const Vector v    = pVictim->Center();

	if ( flNow >= m_flNextArc )
	{
		m_flNextArc = flNow + 0.1f;
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, v );
		WRITE_BYTE( TE_BEAMENTS );
		WRITE_SHORT( pHolder->entindex() | 0x1000 );
		WRITE_SHORT( pVictim->entindex() );
		WRITE_SHORT( s_iBeam );
		BeamLook( 2, 14, 18, 90, 150, 255, 160, 40 );
		MESSAGE_END();
		for ( int i = 0; i < 2; i++ )
		{
			const Vector vecFrom = v + Vector( RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -36, 36 ) );
			const Vector vecTo   = v + Vector( RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -24, 24 ), RANDOM_FLOAT( -36, 36 ) );
			MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, v );
			WRITE_BYTE( TE_BEAMPOINTS );
			WRITE_COORD( vecFrom.x );
			WRITE_COORD( vecFrom.y );
			WRITE_COORD( vecFrom.z );
			WRITE_COORD( vecTo.x );
			WRITE_COORD( vecTo.y );
			WRITE_COORD( vecTo.z );
			WRITE_SHORT( s_iBeam );
			BeamLook( 1, 9, 45, 160, 200, 255, 220, 30 );
			MESSAGE_END();
		}
	}
	if ( flNow >= m_flNextRing )
	{
		m_flNextRing = flNow + 0.35f;
		const float z = pVictim->pev->absmin.z + 2;
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, v );
		WRITE_BYTE( TE_BEAMCYLINDER );
		WRITE_COORD( v.x );
		WRITE_COORD( v.y );
		WRITE_COORD( z );
		WRITE_COORD( v.x );
		WRITE_COORD( v.y );
		WRITE_COORD( z + 90 );
		WRITE_SHORT( s_iRing );
		BeamLook( 5, 10, 0, 90, 150, 255, 180, 0 );
		MESSAGE_END();
	}
	if ( flNow >= m_flNextSpark )
	{
		m_flNextSpark = flNow + 0.15f;
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, v );
		WRITE_BYTE( TE_DLIGHT );
		WRITE_COORD( v.x );
		WRITE_COORD( v.y );
		WRITE_COORD( v.z );
		WRITE_BYTE( 18 );
		WRITE_BYTE( 90 );
		WRITE_BYTE( 140 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 3 );
		WRITE_BYTE( 10 );
		MESSAGE_END();
	}
	if ( pVictim->IsPlayer() && flNow >= m_flNextFade )
	{
		m_flNextFade = flNow + 0.4f;
		UTIL_ScreenFade( pVictim, Vector( 60, 100, 255 ), 0.5f, 0.1f, 70, FFADE_IN );
	}
}

void CSaberGrip::Release( void )
{
	CBaseEntity *pVictim = m_hVictim;
	if ( pVictim && UserId( pVictim ) == m_iVictimId )
	{
		if ( pVictim->IsPlayer() )
		{
			CBasePlayer *pPlayer = (CBasePlayer *)pVictim;
			pPlayer->pev->flags &= ~FL_FROZEN;
			pPlayer->m_iHideHUD &= ~HIDEHUD_WEAPONS;
		}
		else
			pVictim->pev->framerate = m_flFrameRate;
		if ( pVictim->pev->renderfx == kRenderFxGlowShell && pVictim->pev->rendercolor == GRIP_GLOW )
		{
			pVictim->pev->renderfx    = m_iOldFx;
			pVictim->pev->renderamt   = m_iOldAmt;
			pVictim->pev->rendercolor = m_vecOldColor;
		}
	}
	SetThink( NULL );
	UTIL_Remove( this );
}

void CSaberGrip::Strike( CBasePlayer *pHolder, CBaseEntity *pVictim )
{
	const Vector vecFrom = pHolder->GetGunPosition() - Vector( 0, 0, 8 );
	const Vector vecTo   = pVictim->Center();
	for ( int i = 0; i < 3; i++ )
	{
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecTo );
		WRITE_BYTE( TE_BEAMPOINTS );
		WRITE_COORD( vecFrom.x );
		WRITE_COORD( vecFrom.y );
		WRITE_COORD( vecFrom.z );
		WRITE_COORD( vecTo.x );
		WRITE_COORD( vecTo.y );
		WRITE_COORD( vecTo.z + ( i - 1 ) * 20 );
		WRITE_SHORT( s_iBeam );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 20 );
		WRITE_BYTE( 4 );
		WRITE_BYTE( 24 - i * 6 );
		WRITE_BYTE( 40 + i * 20 );
		WRITE_BYTE( 150 );
		WRITE_BYTE( 190 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 255 );
		WRITE_BYTE( 30 );
		MESSAGE_END();
	}
	EMIT_SOUND( ENT( pVictim->pev ), CHAN_BODY, "weapons/electro4.wav", 1, ATTN_NORM );
	Lightsaber_Hurt( pVictim, pHolder, GRIP_LIGHTNING, DMG_SHOCK | DMG_ALWAYSGIB, TRUE, "lightsaber_lightning" );
}

bool Lightsaber_Gripping( CBasePlayer *pHolder )
{
	CBaseEntity *pOther = NULL;
	while ( ( pOther = UTIL_FindEntityByClassname( pOther, "rcr_saber_grip" ) ) != NULL )
	{
		if ( (CBaseEntity *)( (CSaberGrip *)pOther )->m_hHolder == pHolder && !( pOther->pev->flags & FL_KILLME ) )
			return true;
	}
	return false;
}

void Lightsaber_Grip( CBasePlayer *pHolder )
{
	if ( Lightsaber_Gripping( pHolder ) )
		return;

	UTIL_MakeVectors( pHolder->pev->v_angle );
	const Vector vecAim = gpGlobals->v_forward;
	const Vector vecSrc = pHolder->GetGunPosition();
	CBaseEntity *pBest = NULL, *pEntity = NULL;
	float flBestDot    = GRIP_CONE;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pHolder->pev->origin, GRIP_RANGE ) ) != NULL )
	{
		if ( !IsEnemy( pEntity, pHolder ) || ( pEntity->pev->origin - pHolder->pev->origin ).Length() > GRIP_RANGE )
			continue;
		const float flDot = DotProduct( ( pEntity->Center() - vecSrc ).Normalize(), vecAim );
		if ( flDot > flBestDot && pHolder->FVisible( pEntity ) )
		{
			flBestDot = flDot;
			pBest     = pEntity;
		}
	}
	if ( !pBest )
		return;
	CSaberGrip *pGrip = (CSaberGrip *)CBaseEntity::Create( "rcr_saber_grip", pBest->pev->origin, g_vecZero, pHolder->edict() );
	if ( pGrip )
		pGrip->Start( pHolder, pBest );
}

void Lightsaber_PrecacheForce( void )
{
	s_iBeam = PRECACHE_MODEL( "sprites/lgtning.spr" );
	s_iRing = PRECACHE_MODEL( "sprites/shockwave.spr" );
	PRECACHE_SOUND( "weapons/electro4.wav" );
	PRECACHE_SOUND( "rcr/saber/grip.wav" );
}

#define SABER_BREATH     "rcr/saber/breath.wav"
#define SABER_BREATH_LEN 4.95f

void Lightsaber_Breath( CBasePlayer *pPlayer )
{
	static float s_flNext[33];
	const int i = pPlayer->entindex();
	if ( i < 1 || i > 32 )
		return;
	float &flNext = s_flNext[i];
	const bool bHolds = pPlayer->IsAlive() && pPlayer->m_pActiveItem && pPlayer->m_pActiveItem->m_iId == WEAPON_LIGHTSABER;
	const float flNow = gpGlobals->time;
	if ( !bHolds )
	{
		if ( flNext != 0 )
			STOP_SOUND( pPlayer->edict(), CHAN_STREAM, SABER_BREATH );
		flNext = 0;
		return;
	}
	if ( flNow < flNext && flNext <= flNow + SABER_BREATH_LEN )
		return;
	EMIT_SOUND( pPlayer->edict(), CHAN_STREAM, SABER_BREATH, 0.5, ATTN_IDLE );
	flNext = flNow + SABER_BREATH_LEN;
}
