#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "weapons/weapon_base.h"
#include "items/item_base.h"
#include "gameplay/gamerules.h"
#include "rcr/satchel/numbers.h"
#include "rcr/satchel/sv_bug.h"
#include "rcr/satchel/sv_common.h"

#define BUG_MODEL      "models/rcr_thiefbug.mdl"
#define BUG_THINK      0.05f
#define BUG_SKIP       8
#define BUG_KINDS      32

enum
{
	LOOT_NONE,
	LOOT_WEAPON,
	LOOT_AMMO,
	LOOT_ITEM,
	LOOT_BOX
};

static int LootKind( CBaseEntity *pEnt )
{
	const char *psz = STRING( pEnt->pev->classname );
	if ( !strcmp( psz, "weaponbox" ) )
		return LOOT_BOX;
	if ( !strncmp( psz, "weapon_", 7 ) )
		return LOOT_WEAPON;
	if ( !strncmp( psz, "ammo_", 5 ) )
		return LOOT_AMMO;
	if ( !strcmp( psz, "item_healthkit" ) || !strcmp( psz, "item_battery" ) )
		return LOOT_ITEM;
	return LOOT_NONE;
}

static bool CanSteal( CBaseEntity *pEnt )
{
	const entvars_t *pev = pEnt->pev;
	const int iKind      = LootKind( pEnt );
	if ( iKind == LOOT_NONE || ( pev->effects & EF_NODRAW ) || ( pev->flags & FL_KILLME ) )
		return false;
	if ( pev->solid != SOLID_TRIGGER || pev->aiment )
		return false;
	return iKind == LOOT_BOX || pEnt->m_pfnTouch != NULL;
}

class CThiefBug : public CBaseAnimating
{
  public:
	void Spawn( void );
	void Precache( void );
	void EXPORT RunThink( void );

  private:
	void Take( CBaseEntity *pEnt, CBasePlayer *pOwner );
	void Give( CBaseEntity *pEnt, CBasePlayer *pOwner );
	CBaseEntity *FindLoot( CBasePlayer *pOwner );
	bool Wanted( CBaseEntity *pEnt, CBasePlayer *pOwner );
	bool Move( const Vector &vecGoal );

	EHANDLE m_hTarget;
	EHANDLE m_ahSkip[BUG_SKIP];
	string_t m_aiKind[BUG_KINDS];
	int m_iKinds;
	int m_iSkip;
	float m_flEnd;
	float m_flFall;
	float m_flTargetSince;
	float m_flNextSearch;
	float m_flWanderUntil;
	float m_flJumpSpeed;
	float m_flNextJump;
	Vector m_vecWander;
};

LINK_ENTITY_TO_CLASS( monster_rcr_thiefbug, CThiefBug );

void CThiefBug::Precache( void )
{
	PRECACHE_MODEL( BUG_MODEL );
	PRECACHE_SOUND( "roach/rch_walk.wav" );
	PRECACHE_SOUND( "items/gunpickup2.wav" );
}

void CThiefBug::Spawn( void )
{
	Precache();
	pev->movetype   = MOVETYPE_NOCLIP;
	pev->solid      = SOLID_NOT;
	pev->takedamage = DAMAGE_NO;
	SET_MODEL( ENT( pev ), BUG_MODEL );
	UTIL_SetSize( pev, Vector( -8, -8, 0 ), Vector( 8, 8, 8 ) );
	UTIL_SetOrigin( pev, pev->origin );

	pev->sequence  = 0;
	pev->framerate = 1.5f;
	pev->animtime  = gpGlobals->time;

	m_flEnd = gpGlobals->time + BUG_LIFE_TIME;
	SetThink( &CThiefBug::RunThink );
	pev->nextthink = gpGlobals->time + BUG_THINK;
}

bool CThiefBug::Wanted( CBaseEntity *pEnt, CBasePlayer *pOwner )
{
	if ( m_iKinds >= BUG_KINDS )
		return false;
	for ( int i = 0; i < m_iKinds; i++ )
	{
		if ( FStrEq( STRING( m_aiKind[i] ), STRING( pEnt->pev->classname ) ) )
			return false;
	}
	if ( FClassnameIs( pEnt->pev, "item_healthkit" ) )
		return pOwner->pev->health < pOwner->pev->max_health;
	if ( FClassnameIs( pEnt->pev, "item_battery" ) )
		return pOwner->pev->armorvalue < MAX_NORMAL_BATTERY;
	return true;
}

CBaseEntity *CThiefBug::FindLoot( CBasePlayer *pOwner )
{
	CBaseEntity *pBest = NULL;
	float flBest       = BUG_SEARCH;
	CBaseEntity *pEnt  = NULL;
	const Vector vecEye = pev->origin + Vector( 0, 0, 20 );

	while ( ( pEnt = UTIL_FindEntityInSphere( pEnt, pev->origin, BUG_SEARCH ) ) != NULL )
	{
		if ( !CanSteal( pEnt ) || !Wanted( pEnt, pOwner ) )
			continue;
		const float fl = ( pEnt->pev->origin - pev->origin ).Length();
		if ( fl >= flBest )
			continue;
		bool bSkip = false;
		for ( EHANDLE &hSkip : m_ahSkip )
		{
			if ( (CBaseEntity *)hSkip == pEnt )
				bSkip = true;
		}
		if ( bSkip )
			continue;
		TraceResult tr;
		UTIL_TraceLine( vecEye, pEnt->pev->origin + Vector( 0, 0, 12 ), ignore_monsters, edict(), &tr );
		if ( tr.flFraction < 1.0f && tr.pHit != pEnt->edict() )
			continue;
		pBest  = pEnt;
		flBest = fl;
	}
	return pBest;
}

void CThiefBug::Take( CBaseEntity *pEnt, CBasePlayer *pOwner )
{
	const int iKind = LootKind( pEnt );
	m_aiKind[m_iKinds++] = pEnt->pev->classname;
	if ( iKind == LOOT_WEAPON )
	{
		( (CBasePlayerItem *)pEnt )->CheckRespawn();
	}
	else if ( ( iKind == LOOT_AMMO || iKind == LOOT_ITEM ) && !( pEnt->pev->spawnflags & SF_NORESPAWN ) )
	{
		CBaseEntity *pCopy = CBaseEntity::Create( (char *)STRING( pEnt->pev->classname ), pEnt->pev->origin, pEnt->pev->angles );
		if ( pCopy )
		{
			pCopy->pev->spawnflags = pEnt->pev->spawnflags;
			pCopy->pev->target     = pEnt->pev->target;
			pCopy->pev->targetname = pEnt->pev->targetname;
			pCopy->Respawn();
		}
	}
	if ( iKind != LOOT_BOX )
		pEnt->pev->spawnflags |= SF_NORESPAWN;

	pEnt->pev->velocity = pEnt->pev->avelocity = g_vecZero;
	Give( pEnt, pOwner );
	EMIT_SOUND_DYN( edict(), CHAN_ITEM, "items/gunpickup2.wav", 0.6f, ATTN_NORM, 0, 140 );
}

static void PutBack( CBaseEntity *pEnt, const Vector &vecAt )
{
	pEnt->pev->solid    = SOLID_TRIGGER;
	pEnt->pev->movetype = MOVETYPE_TOSS;
	pEnt->pev->flags &= ~FL_ONGROUND;
	pEnt->pev->nextthink = 0;
	pEnt->SetThink( NULL );
	UTIL_SetOrigin( pEnt->pev, vecAt );

	switch ( LootKind( pEnt ) )
	{
	case LOOT_WEAPON:
		pEnt->SetTouch( &CBasePlayerItem::DefaultTouch );
		break;
	case LOOT_AMMO:
		pEnt->SetTouch( &CBasePlayerAmmo::DefaultTouch );
		break;
	case LOOT_ITEM:
		pEnt->SetTouch( &CItem::ItemTouch );
		break;
	default:
		pEnt->SetTouch( NULL );
		break;
	}
}

void CThiefBug::Give( CBaseEntity *pEnt, CBasePlayer *pOwner )
{
	const int iKind = LootKind( pEnt );
	PutBack( pEnt, pOwner->pev->origin );
	pEnt->pev->flags |= FL_ONGROUND;
	pEnt->Touch( pOwner );

	const bool bTaken = ( pEnt->pev->flags & FL_KILLME ) || pEnt->pev->solid != SOLID_TRIGGER ||
	                    ( iKind != LOOT_BOX && pEnt->m_pfnTouch == NULL );
	if ( !bTaken )
	{
		if ( iKind == LOOT_BOX )
			( (CWeaponBox *)pEnt )->Kill();
		else
			UTIL_Remove( pEnt );
	}
}

bool CThiefBug::Move( const Vector &vecGoal )
{
	if ( m_flJumpSpeed <= 0 )
	{
		const bool bFree = Satchel_Crawl( this, vecGoal, BUG_SPEED, BUG_THINK, &m_flFall );
		if ( !bFree && m_flFall == 0 && gpGlobals->time >= m_flNextJump )
		{
			m_flJumpSpeed = BUG_JUMP_SPEED;
			m_flNextJump = gpGlobals->time + BUG_JUMP_INTERVAL;
			return true;
		}
		return bFree;
	}

	const Vector lift( 0, 0, 18 );
	Vector pos = pev->origin;
	Vector dir( vecGoal.x - pos.x, vecGoal.y - pos.y, 0 );
	const float flFar = dir.Length();
	TraceResult tr;
	const float flUp = m_flJumpSpeed * BUG_THINK;
	UTIL_TraceHull( pos + lift, pos + lift + Vector( 0, 0, flUp ), ignore_monsters, head_hull, edict(), &tr );
	if ( !tr.fStartSolid && !tr.fAllSolid )
		pos = tr.vecEndPos - lift;
	if ( tr.fStartSolid || tr.fAllSolid || tr.flFraction < 1.0f )
		m_flJumpSpeed = 0;
	else
		m_flJumpSpeed -= 800.0f * BUG_THINK;

	if ( flFar > 1.0f )
	{
		dir = dir * ( 1.0f / flFar );
		const Vector step = dir * min< float >( BUG_SPEED * BUG_THINK, flFar );
		UTIL_TraceHull( pos + lift, pos + lift + step, ignore_monsters, head_hull, edict(), &tr );
		if ( !tr.fStartSolid && !tr.fAllSolid )
			pos = tr.vecEndPos - lift;
		pev->angles.y = UTIL_VecToYaw( dir );
	}
	UTIL_SetOrigin( pev, pos );
	m_flFall = 0;
	return true;
}

void CThiefBug::RunThink( void )
{
	pev->nextthink = gpGlobals->time + BUG_THINK;
	StudioFrameAdvance();

	CBasePlayer *pOwner = Satchel_LivingPlayer( pev->owner );
	if ( !pOwner || gpGlobals->time >= m_flEnd )
	{
		UTIL_Remove( this );
		return;
	}

	CBaseEntity *pTarget = m_hTarget;
	if ( pTarget && ( !CanSteal( pTarget ) || !Wanted( pTarget, pOwner ) ) )
		pTarget = NULL;
	if ( !pTarget && gpGlobals->time >= m_flNextSearch )
	{
		m_flNextSearch  = gpGlobals->time + 0.5f;
		pTarget         = FindLoot( pOwner );
		m_hTarget       = pTarget;
		m_flTargetSince = gpGlobals->time;
	}

	if ( pTarget )
	{
		const Vector vecTo = pTarget->pev->origin - pev->origin;
		if ( vecTo.Length2D() < 30 && fabs( vecTo.z ) < 56 )
		{
			Take( pTarget, pOwner );
			m_hTarget      = NULL;
			m_flNextSearch = 0;
		}
		else
		{
			Move( pTarget->pev->origin );
			if ( gpGlobals->time - m_flTargetSince > BUG_GIVE_UP_TIME )
			{
				m_ahSkip[m_iSkip] = pTarget;
				m_iSkip           = ( m_iSkip + 1 ) % BUG_SKIP;
				m_hTarget         = NULL;
			}
		}
	}
	else
	{
		const bool bNew = gpGlobals->time >= m_flWanderUntil;
		if ( bNew )
		{
			const float fl  = RANDOM_FLOAT( 0, 2 * M_PI );
			m_vecWander     = pev->origin + Vector( cos( fl ) * 600, sin( fl ) * 600, 0 );
			m_flWanderUntil = gpGlobals->time + 2.5f;
		}
		if ( !Move( m_vecWander ) )
			m_flWanderUntil = 0;
	}

	if ( !IsInWorld() )
		UTIL_SetOrigin( pev, pOwner->pev->origin );
}

int ThiefBug_Release( CBasePlayer *pOwner )
{
	CBaseEntity *pEnt = NULL;
	while ( ( pEnt = UTIL_FindEntityByClassname( pEnt, "monster_rcr_thiefbug" ) ) != NULL )
	{
		if ( pEnt->pev->owner == pOwner->edict() )
		{
			ClientPrint( pOwner->pev, HUD_PRINTCENTER, "Your bug is still running\n" );
			return FALSE;
		}
	}
	const float flHalf = ( pOwner->pev->flags & FL_DUCKING ) ? 18.0f : 36.0f;
	CBaseEntity *pBug  = CBaseEntity::Create( "monster_rcr_thiefbug", pOwner->pev->origin - Vector( 0, 0, flHalf - 2 ),
	                                          Vector( 0, pOwner->pev->v_angle.y, 0 ), pOwner->edict() );
	if ( !pBug )
		return FALSE;
	EMIT_SOUND( pOwner->edict(), CHAN_ITEM, "roach/rch_walk.wav", 1, ATTN_NORM );
	return TRUE;
}
