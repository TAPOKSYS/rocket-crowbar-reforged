#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "items/item_evolution.h"
#include "ai/monsters.h"
#include "core/player.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "systems/effects.h"
#include "rcr/gauss/sv_attacks.h"

#define GAUSS_BOLT_DAMAGE 60.0f
#define GAUSS_BOLT_SEEK   150.0f

#define GAUSS_CHAIN_LINKS 5
#define GAUSS_CHAIN_SEEK  300.0f
#define GAUSS_CHAIN_JUMP  400.0f
static const float s_flChainDamage[GAUSS_CHAIN_LINKS] = { 100, 75, 55, 40, 30 };

#define GAUSS_BALL_SPEED       350.0f
#define GAUSS_BALL_LIFE        4.0f
#define GAUSS_BALL_ARM         0.7f
#define GAUSS_BALL_ZAP_PERIOD  0.2f
#define GAUSS_BALL_ZAP_TARGETS 3
#define GAUSS_BALL_ZAP_RADIUS  300.0f
#define GAUSS_BALL_ZAP_DAMAGE  20.0f
#define GAUSS_BALL_BOOM_RADIUS 150.0f
#define GAUSS_BALL_BOOM_DAMAGE 40.0f

#define GAUSS_STORM_LIFE   10.0f
#define GAUSS_STORM_PERIOD 0.5f
#define GAUSS_STORM_RADIUS 400.0f
#define GAUSS_STORM_DAMAGE 35.0f
#define GAUSS_STORM_HEIGHT 256.0f
#define GAUSS_STORM_PUFFS  7
#define GAUSS_STORM_FLOOR_MARGIN 64.0f

#define GAUSS_RAIN_RADIUS       250.0f
#define GAUSS_RAIN_DAMAGE      4.0f
#define GAUSS_RAIN_DRAW_PERIOD 0.125f
#define GAUSS_RAIN_DROP_SPEED  400.0f
#define GAUSS_RAIN_DROPS       12

static int s_iBoltSprite;
static int s_iRingSprite;

void GaussAttacksPrecache( void )
{
	s_iBoltSprite = PRECACHE_MODEL( "sprites/lgtning.spr" );
	s_iRingSprite = PRECACHE_MODEL( "sprites/smoke.spr" );
	PRECACHE_MODEL( "sprites/xflare1.spr" );
	PRECACHE_MODEL( "sprites/steam1.spr" );
}

static void GaussBeamTail( int iLife, int iWidth )
{
	WRITE_SHORT( s_iBoltSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 20 );
	WRITE_BYTE( iLife );
	WRITE_BYTE( iWidth );
	WRITE_BYTE( 40 );
	WRITE_BYTE( 150 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 30 );
}

static void GaussBolt( const Vector &vecFrom, const Vector &vecTo, int iLife = 3, int iWidth = 12 )
{
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, vecFrom );
	WRITE_BYTE( TE_BEAMPOINTS );
	WRITE_COORD( vecFrom.x );
	WRITE_COORD( vecFrom.y );
	WRITE_COORD( vecFrom.z );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	GaussBeamTail( iLife, iWidth );
	MESSAGE_END();
}

static void GaussMuzzleBolt( CBasePlayer *pOwner, const Vector &vecTo )
{
	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMENTPOINT );
	WRITE_SHORT( pOwner->entindex() | 0x1000 );
	WRITE_COORD( vecTo.x );
	WRITE_COORD( vecTo.y );
	WRITE_COORD( vecTo.z );
	GaussBeamTail( 3, 12 );
	MESSAGE_END();
}

static BOOL GaussValidTarget( CBasePlayer *pOwner, CBaseEntity *pEntity )
{
	if ( !pEntity || pEntity->edict() == pOwner->edict() || pEntity->IsBSPModel() )
		return FALSE;
	if ( pEntity->pev->takedamage == DAMAGE_NO || !pEntity->IsAlive() || ( pEntity->pev->effects & EF_NODRAW ) )
		return FALSE;
	if ( pEntity->IsPlayer() )
		return g_pGameRules->FPlayerCanTakeDamage( (CBasePlayer *)pEntity, pOwner );
	return ( pEntity->pev->flags & FL_MONSTER ) != 0;
}

static BOOL GaussCanSee( const Vector &vecFrom, CBaseEntity *pEntity, edict_t *pIgnore )
{
	TraceResult tr;
	UTIL_TraceLine( vecFrom, pEntity->Center(), ignore_monsters, pIgnore, &tr );
	return tr.flFraction >= 1.0 || tr.pHit == pEntity->edict();
}

static CBaseEntity *GaussNearest( CBasePlayer *pOwner, const Vector &vecFrom, float flRadius, CBaseEntity **ppSkip, int nSkip, edict_t *pIgnore )
{
	CBaseEntity *pBest   = NULL;
	CBaseEntity *pEntity = NULL;
	float flBest         = flRadius + 1;

	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, vecFrom, flRadius ) ) != NULL )
	{
		BOOL bSkip = FALSE;
		for ( int i = 0; i < nSkip; i++ )
			if ( ppSkip[i] == pEntity )
				bSkip = TRUE;
		if ( bSkip || !GaussValidTarget( pOwner, pEntity ) )
			continue;

		float flDist = ( pEntity->Center() - vecFrom ).Length();
		if ( flDist >= flBest || !GaussCanSee( vecFrom, pEntity, pIgnore ) )
			continue;

		flBest = flDist;
		pBest  = pEntity;
	}
	return pBest;
}

static const char *s_pszAttack;

static void GaussShock( entvars_t *pevInflictor, CBasePlayer *pOwner, CBaseEntity *pEntity, float flDamage )
{
	pEntity->TakeDamage( pevInflictor, pOwner->pev, flDamage, DMG_SHOCK );
}

static void GaussAimedShock( CBasePlayer *pOwner, CBaseEntity *pEntity, float flDamage, TraceResult *ptr )
{
	if ( ptr->flFraction >= 1.0 || ptr->pHit != pEntity->edict() )
	{
		GaussShock( pOwner->pev, pOwner, pEntity, flDamage );
		return;
	}

	Vector vecDir = ( ptr->vecEndPos - pOwner->GetGunPosition() ).Normalize();
	ClearMultiDamage();
	pEntity->TraceAttack( pOwner->pev, flDamage, vecDir, ptr, DMG_SHOCK );
	ApplyMultiDamage( pOwner->pev, pOwner->pev );
}

const char *Gauss_KillName( const char *pszClass )
{
	if ( !strcmp( pszClass, "gauss_ball" ) )
		return "gauss_ball";
	if ( !strcmp( pszClass, "gauss_storm" ) )
		return "gauss_storm";
	if ( !strcmp( pszClass, "weapon_gauss" ) )
		return s_pszAttack;
	return NULL;
}

static CBaseEntity *GaussAimTarget( CBasePlayer *pOwner, float flSeek, TraceResult *ptr )
{
	UTIL_MakeVectors( pOwner->pev->v_angle + pOwner->pev->punchangle );
	Vector vecSrc = pOwner->GetGunPosition();
	UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 8192, dont_ignore_monsters, pOwner->edict(), ptr );

	if ( ptr->flFraction < 1.0 )
	{
		CBaseEntity *pHit = CBaseEntity::Instance( ptr->pHit );
		if ( GaussValidTarget( pOwner, pHit ) )
			return pHit;
	}
	return GaussNearest( pOwner, ptr->vecEndPos + ptr->vecPlaneNormal * 8, flSeek, NULL, 0, pOwner->edict() );
}

void GaussBoltAttack( CBasePlayer *pOwner, float flWeaken )
{
	TraceResult tr;
	CBaseEntity *pTarget = GaussAimTarget( pOwner, GAUSS_BOLT_SEEK, &tr );

	GaussMuzzleBolt( pOwner, pTarget ? pTarget->Center() : tr.vecEndPos );
	EMIT_SOUND( pOwner->edict(), CHAN_WEAPON, "weapons/electro4.wav", 1.0, ATTN_NORM );
	if ( pTarget )
	{
		s_pszAttack = "gauss_bolt";
		GaussAimedShock( pOwner, pTarget, GAUSS_BOLT_DAMAGE * ( 1.0f - flWeaken ), &tr );
		s_pszAttack = NULL;
	}
	else
		UTIL_Sparks( tr.vecEndPos );
}

void GaussChainAttack( CBasePlayer *pOwner, float flWeaken )
{
	TraceResult tr;
	CBaseEntity *pTarget = GaussAimTarget( pOwner, GAUSS_CHAIN_SEEK, &tr );

	GaussMuzzleBolt( pOwner, pTarget ? pTarget->Center() : tr.vecEndPos );
	EMIT_SOUND( pOwner->edict(), CHAN_WEAPON, "weapons/electro4.wav", 1.0, ATTN_NORM );
	if ( !pTarget )
	{
		UTIL_Sparks( tr.vecEndPos );
		return;
	}

	CBaseEntity *apHit[GAUSS_CHAIN_LINKS];
	int nHit = 0;
	while ( pTarget )
	{
		Vector vecAt = pTarget->Center();
		apHit[nHit]  = pTarget;
		s_pszAttack = "gauss_chain";
		if ( nHit )
			GaussShock( pOwner->pev, pOwner, pTarget, s_flChainDamage[nHit] * ( 1.0f - flWeaken ) );
		else
			GaussAimedShock( pOwner, pTarget, s_flChainDamage[0] * ( 1.0f - flWeaken ), &tr );
		s_pszAttack = NULL;
		if ( ++nHit == GAUSS_CHAIN_LINKS )
			break;

		pTarget = GaussNearest( pOwner, vecAt, GAUSS_CHAIN_JUMP, apHit, nHit, pOwner->edict() );
		if ( pTarget )
			GaussBolt( vecAt, pTarget->Center() );
	}
}

class CGaussBall : public CBaseEntity
{
  public:
	void Spawn( void );
	void EXPORT ZapThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void Blast( void );
	CBasePlayer *Shooter( void ) { return (CBasePlayer *)(CBaseEntity *)m_hShooter; }
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }

	EHANDLE m_hShooter;
	float m_flArm;
	float m_flDie;
	float m_flWeaken;
};

LINK_ENTITY_TO_CLASS( gauss_ball, CGaussBall );

void CGaussBall::Spawn( void )
{
	pev->classname = MAKE_STRING( "gauss_ball" );
	pev->movetype  = MOVETYPE_FLY;
	pev->solid     = SOLID_BBOX;

	SET_MODEL( ENT( pev ), "sprites/xflare1.spr" );
	pev->rendermode  = kRenderTransAdd;
	pev->rendercolor = Vector( 150, 190, 255 );
	pev->renderamt   = 255;
	pev->scale       = 2.0;
	pev->effects     = EF_BRIGHTLIGHT;
	UTIL_SetSize( pev, Vector( -6, -6, -6 ), Vector( 6, 6, 6 ) );
	UTIL_SetOrigin( pev, pev->origin );

	m_flArm = gpGlobals->time + GAUSS_BALL_ARM;
	m_flDie = gpGlobals->time + GAUSS_BALL_LIFE;
	SetTouch( &CGaussBall::HitTouch );
	SetThink( &CGaussBall::ZapThink );
	pev->nextthink = gpGlobals->time + GAUSS_BALL_ZAP_PERIOD;

	MESSAGE_BEGIN( MSG_BROADCAST, SVC_TEMPENTITY );
	WRITE_BYTE( TE_BEAMFOLLOW );
	WRITE_SHORT( entindex() );
	WRITE_SHORT( s_iBoltSprite );
	WRITE_BYTE( 6 );
	WRITE_BYTE( 6 );
	WRITE_BYTE( 150 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 200 );
	MESSAGE_END();
}

void CGaussBall::ZapThink( void )
{
	CBasePlayer *pOwner = Shooter();
	if ( !pOwner || gpGlobals->time >= m_flDie )
	{
		Blast();
		return;
	}

	pev->nextthink = gpGlobals->time + GAUSS_BALL_ZAP_PERIOD;
	if ( gpGlobals->time < m_flArm )
	{
		pev->nextthink = gpGlobals->time + 0.1;
		return;
	}

	CBaseEntity *apHit[GAUSS_BALL_ZAP_TARGETS];
	int nHit = 0;
	while ( nHit < GAUSS_BALL_ZAP_TARGETS )
	{
		CBaseEntity *pTarget = GaussNearest( pOwner, pev->origin, GAUSS_BALL_ZAP_RADIUS, apHit, nHit, edict() );
		if ( !pTarget )
			break;
		apHit[nHit++] = pTarget;
		GaussBolt( pev->origin, pTarget->Center(), 2, 10 );
		GaussShock( pev, pOwner, pTarget, GAUSS_BALL_ZAP_DAMAGE * ( 1.0f - m_flWeaken ) );
	}
	if ( nHit )
		EMIT_SOUND_DYN( edict(), CHAN_WEAPON, "weapons/electro4.wav", 0.6, ATTN_NORM, 0, PITCH_NORM + 20 );
}

void CGaussBall::HitTouch( CBaseEntity *pOther )
{
	if ( pOther->edict() == pev->owner )
		return;
	if ( UTIL_PointContents( pev->origin ) == CONTENTS_SKY )
	{
		UTIL_Remove( this );
		return;
	}
	Blast();
}

void CGaussBall::Blast( void )
{
	SetTouch( NULL );
	SetThink( NULL );

	CBasePlayer *pOwner = Shooter();
	if ( pOwner )
	{
		CBaseEntity *pEntity = NULL;
		while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, GAUSS_BALL_BOOM_RADIUS ) ) != NULL )
			if ( GaussValidTarget( pOwner, pEntity ) )
				GaussShock( pev, pOwner, pEntity, GAUSS_BALL_BOOM_DAMAGE * ( 1.0f - m_flWeaken ) );
	}

	UTIL_Sparks( pev->origin );
	UTIL_EmitAmbientSound( ENT( 0 ), pev->origin, "weapons/electro6.wav", 1.0, ATTN_NORM, 0, PITCH_NORM );
	UTIL_Remove( this );
}

void GaussThrowBall( CBasePlayer *pOwner, float flWeaken )
{
	UTIL_MakeVectors( pOwner->pev->v_angle + pOwner->pev->punchangle );
	Vector vecDir = gpGlobals->v_forward;

	CGaussBall *pBall = (CGaussBall *)CBaseEntity::Create( "gauss_ball", pOwner->GetGunPosition(), g_vecZero, pOwner->edict() );
	if ( !pBall )
		return;
	pBall->m_hShooter     = pOwner;
	pBall->m_flWeaken     = flWeaken;
	pBall->pev->velocity = vecDir * GAUSS_BALL_SPEED;
	EMIT_SOUND( pOwner->edict(), CHAN_WEAPON, "weapons/electro6.wav", 1.0, ATTN_NORM );
}

class CGaussStorm : public CBaseEntity
{
  public:
	void Spawn( void );
	void EXPORT StormThink( void );
	void End( void );
	CBasePlayer *Shooter( void );
	CBaseEntity *RandomTarget( CBasePlayer *pOwner );
	Vector CloudPoint( void );
	int ObjectCaps( void ) { return FCAP_DONT_SAVE; }

	EHANDLE m_hShooter;
	EHANDLE m_ahPuff[GAUSS_STORM_PUFFS];
	int m_iUserId;
	float m_flGround;
	Vector m_vecRainSlope;
	int m_nStrikes;
	float m_flWeaken;

  private:
	struct Drop
	{
		Vector position{ 0, 0, 0 };
		float bottom = 0;
	};

	void DropRain( void );
	void RainDamage( CBasePlayer *pOwner );
	bool TraceRain( const Vector &vecTop, const Vector &vecAt, TraceResult &tr );
	float m_flNextStrike;
	float m_flNextRain;
	Drop m_rain[GAUSS_RAIN_DROPS]{};
};

LINK_ENTITY_TO_CLASS( gauss_storm, CGaussStorm );

Vector CGaussStorm::CloudPoint( void )
{
	Vector vecSpot = pev->origin + Vector( RANDOM_FLOAT( -150, 150 ), RANDOM_FLOAT( -150, 150 ), RANDOM_FLOAT( -12, 12 ) );
	TraceResult tr;
	UTIL_TraceLine( pev->origin, vecSpot, ignore_monsters, edict(), &tr );
	return tr.vecEndPos;
}

void CGaussStorm::Spawn( void )
{
	pev->classname = MAKE_STRING( "gauss_storm" );
	pev->movetype  = MOVETYPE_NONE;
	pev->solid     = SOLID_NOT;
	UTIL_SetOrigin( pev, pev->origin );

	for ( int i = 0; i < GAUSS_STORM_PUFFS; i++ )
	{
		CSprite *pPuff = CSprite::SpriteCreate( "sprites/steam1.spr", i ? CloudPoint() : pev->origin, TRUE );
		if ( !pPuff )
			continue;
		pPuff->SetTransparency( kRenderTransAlpha, 60, 65, 85, 220, kRenderFxNone );
		pPuff->SetScale( RANDOM_FLOAT( 3.0, 4.5 ) );
		pPuff->pev->framerate = RANDOM_FLOAT( 6, 10 );
		pPuff->TurnOn();
		m_ahPuff[i] = pPuff;
	}

	Vector vecFloor( pev->origin.x, pev->origin.y, m_flGround + 4 );
	MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, pev->origin );
	WRITE_BYTE( TE_BEAMCYLINDER );
	WRITE_COORD( vecFloor.x );
	WRITE_COORD( vecFloor.y );
	WRITE_COORD( vecFloor.z );
	WRITE_COORD( vecFloor.x );
	WRITE_COORD( vecFloor.y );
	WRITE_COORD( vecFloor.z + GAUSS_STORM_RADIUS * 2.0 );
	WRITE_SHORT( s_iRingSprite );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 5 );
	WRITE_BYTE( 24 );
	WRITE_BYTE( 0 );
	WRITE_BYTE( 150 );
	WRITE_BYTE( 190 );
	WRITE_BYTE( 255 );
	WRITE_BYTE( 200 );
	WRITE_BYTE( 0 );
	MESSAGE_END();
	UTIL_EmitAmbientSound( ENT( 0 ), pev->origin, "weapons/electro5.wav", 1.0, ATTN_NORM, 0, 70 );

	m_nStrikes     = (int)( GAUSS_STORM_LIFE / GAUSS_STORM_PERIOD );
	m_flNextStrike = gpGlobals->time + GAUSS_STORM_PERIOD;
	m_flNextRain   = gpGlobals->time;
	SetThink( &CGaussStorm::StormThink );
	pev->nextthink = gpGlobals->time + 0.01f;
}

CBasePlayer *CGaussStorm::Shooter( void )
{
	CBasePlayer *pOwner = (CBasePlayer *)(CBaseEntity *)m_hShooter;
	if ( !pOwner || GETPLAYERUSERID( pOwner->edict() ) != m_iUserId )
		return NULL;
	return pOwner;
}

CBaseEntity *CGaussStorm::RandomTarget( CBasePlayer *pOwner )
{
	CBaseEntity *pPicked = NULL;
	CBaseEntity *pEntity = NULL;
	int nSeen            = 0;
	float flReach        = GAUSS_STORM_RADIUS + GAUSS_STORM_HEIGHT;

	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, flReach ) ) != NULL )
	{
		if ( !GaussValidTarget( pOwner, pEntity ) )
			continue;
		if ( pEntity->IsPlayer() && g_pGameRules->PlayerRelationship( pOwner, pEntity ) == GR_TEAMMATE )
			continue;

		Vector vecAt = pEntity->Center();
		if ( ( vecAt - pev->origin ).Length2D() > GAUSS_STORM_RADIUS || vecAt.z > pev->origin.z || vecAt.z < m_flGround - GAUSS_STORM_FLOOR_MARGIN )
			continue;
		if ( !GaussCanSee( pev->origin, pEntity, edict() ) )
			continue;

		if ( RANDOM_LONG( 0, nSeen++ ) == 0 )
			pPicked = pEntity;
	}
	return pPicked;
}

bool CGaussStorm::TraceRain( const Vector &vecTop, const Vector &vecAt, TraceResult &tr )
{
	UTIL_TraceLine( pev->origin, vecTop, ignore_monsters, edict(), &tr );
	if ( tr.fStartSolid || tr.fAllSolid || tr.flFraction < 1.0f )
		return false;

	UTIL_TraceLine( vecTop, vecAt, ignore_monsters, edict(), &tr );
	return !tr.fStartSolid && !tr.fAllSolid;
}

void CGaussStorm::DropRain( void )
{
	const float step = GAUSS_RAIN_DROP_SPEED * GAUSS_RAIN_DRAW_PERIOD;
	const Vector vecFall = m_vecRainSlope - Vector( 0, 0, 1 );
	for ( Drop &drop : m_rain )
	{
		if ( drop.position.z <= drop.bottom )
		{
			const float angle = RANDOM_FLOAT( 0, 2 * M_PI );
			const float radius = GAUSS_RAIN_RADIUS * sqrtf( RANDOM_FLOAT( 0, 1 ) );
			const Vector vecTop = pev->origin + Vector( cosf( angle ) * radius, sinf( angle ) * radius, 0 );
			const float height = pev->origin.z - m_flGround + GAUSS_STORM_FLOOR_MARGIN;
			const Vector vecBottom = vecTop + vecFall * height;
			TraceResult tr;
			if ( !TraceRain( vecTop, vecBottom, tr ) || tr.vecEndPos.z >= pev->origin.z )
				continue;
			drop.bottom = tr.vecEndPos.z;
			drop.position = vecTop + vecFall * RANDOM_FLOAT( 0, min( step, vecTop.z - drop.bottom ) );
		}

		const float zEnd = max( drop.bottom, drop.position.z - step );
		const Vector vecEnd = drop.position + vecFall * ( drop.position.z - zEnd );
		MESSAGE_BEGIN( MSG_PVS, SVC_TEMPENTITY, drop.position );
		WRITE_BYTE( TE_BEAMPOINTS );
		WRITE_COORD( drop.position.x );
		WRITE_COORD( drop.position.y );
		WRITE_COORD( drop.position.z );
		WRITE_COORD( vecEnd.x );
		WRITE_COORD( vecEnd.y );
		WRITE_COORD( zEnd );
		WRITE_SHORT( s_iBoltSprite );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 2 );
		WRITE_BYTE( 9 );
		WRITE_BYTE( 0 );
		WRITE_BYTE( 85 );
		WRITE_BYTE( 240 );
		WRITE_BYTE( 35 );
		WRITE_BYTE( 185 );
		WRITE_BYTE( 0 );
		MESSAGE_END();
		drop.position = vecEnd;
		drop.position.z = zEnd;
	}
}

void CGaussStorm::RainDamage( CBasePlayer *pOwner )
{
	CBaseEntity *pEntity = NULL;
	const float height = pev->origin.z - m_flGround + GAUSS_STORM_FLOOR_MARGIN;
	const float reach = GAUSS_RAIN_RADIUS + height * ( 1.0f + m_vecRainSlope.Length2D() );
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, pev->origin, reach ) ) != NULL )
	{
		if ( !GaussValidTarget( pOwner, pEntity ) )
			continue;
		if ( pEntity->IsPlayer() && g_pGameRules->PlayerRelationship( pOwner, pEntity ) == GR_TEAMMATE )
			continue;

		const Vector vecAt = pEntity->Center();
		if ( vecAt.z >= pev->origin.z || vecAt.z < m_flGround - GAUSS_STORM_FLOOR_MARGIN )
			continue;

		const Vector vecTop = vecAt + ( Vector( 0, 0, 1 ) - m_vecRainSlope ) * ( pev->origin.z - vecAt.z );
		if ( ( vecTop - pev->origin ).Length2D() > GAUSS_RAIN_RADIUS )
			continue;

		TraceResult tr;
		if ( TraceRain( vecTop, vecAt, tr ) && tr.flFraction >= 1.0f )
			pEntity->TakeDamage( pev, pOwner->pev, GAUSS_RAIN_DAMAGE * GAUSS_STORM_PERIOD * ( 1.0f - m_flWeaken ), DMG_ACID );
	}
}

void CGaussStorm::StormThink( void )
{
	CBasePlayer *pOwner = Shooter();
	if ( !pOwner )
	{
		End();
		return;
	}

	const float now = gpGlobals->time;
	if ( now >= m_flNextStrike )
	{
		const Vector vecFrom = CloudPoint();
		CBaseEntity *pTarget = RandomTarget( pOwner );
		if ( pTarget )
		{
			const Vector vecAt = pTarget->Center();
			GaussBolt( vecFrom, vecAt, 3, 25 );
			UTIL_EmitAmbientSound( ENT( 0 ), vecAt, "weapons/electro4.wav", 1.0, ATTN_NORM, 0, 85 );
			GaussShock( pev, pOwner, pTarget, GAUSS_STORM_DAMAGE * ( 1.0f - m_flWeaken ) );
		}
		else
			GaussBolt( vecFrom, CloudPoint(), 2, 8 );

		RainDamage( pOwner );
		if ( --m_nStrikes <= 0 )
		{
			End();
			return;
		}
		m_flNextStrike = now + GAUSS_STORM_PERIOD;
	}
	if ( now >= m_flNextRain )
	{
		DropRain();
		m_flNextRain = now + GAUSS_RAIN_DRAW_PERIOD;
	}
	pev->nextthink = min( m_flNextStrike, m_flNextRain );
}

void CGaussStorm::End( void )
{
	SetThink( NULL );
	for ( int i = 0; i < GAUSS_STORM_PUFFS; i++ )
	{
		CBaseEntity *pPuff = m_ahPuff[i];
		if ( pPuff )
			UTIL_Remove( pPuff );
	}
	UTIL_Remove( this );
}

void GaussCallStorm( CBasePlayer *pOwner, float flWeaken )
{
	const Vector vecAimAngles = pOwner->pev->v_angle + pOwner->pev->punchangle;
	const float yaw = vecAimAngles.y * ( M_PI / 180.0f );
	const float rainSlope = tanf( M_PI / 6.0f );
	UTIL_MakeVectors( vecAimAngles );
	Vector vecSrc = pOwner->GetGunPosition();
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecSrc + gpGlobals->v_forward * 8192, dont_ignore_monsters, pOwner->edict(), &tr );
	Vector vecAim = tr.vecEndPos + tr.vecPlaneNormal * 16;

	UTIL_TraceLine( vecAim, vecAim - Vector( 0, 0, 8192 ), ignore_monsters, pOwner->edict(), &tr );
	Vector vecFloor = tr.vecEndPos;
	UTIL_TraceLine( vecFloor + Vector( 0, 0, 8 ), vecFloor + Vector( 0, 0, GAUSS_STORM_HEIGHT ), ignore_monsters, pOwner->edict(), &tr );
	Vector vecCloud = tr.vecEndPos - Vector( 0, 0, 8 );

	CGaussStorm *pStorm = GetClassPtr( (CGaussStorm *)NULL );
	PowerUp_TrackAttack( pStorm );
	UTIL_SetOrigin( pStorm->pev, vecCloud );
	pStorm->pev->owner  = pOwner->edict();
	pStorm->m_hShooter  = pOwner;
	pStorm->m_iUserId   = GETPLAYERUSERID( pOwner->edict() );
	pStorm->m_flGround  = vecFloor.z;
	pStorm->m_vecRainSlope = Vector( cosf( yaw ), sinf( yaw ), 0 ) * rainSlope;
	pStorm->m_flWeaken  = flWeaken;
	pStorm->Spawn();

	GaussMuzzleBolt( pOwner, vecCloud );
	EMIT_SOUND( pOwner->edict(), CHAN_WEAPON, "weapons/electro6.wav", 1.0, ATTN_NORM );
}
