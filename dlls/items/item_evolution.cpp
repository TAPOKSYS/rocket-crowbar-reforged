#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "items/item_evolution.h"
#include "weapons/weapon_defs.h"
#include "rcr/powerup/numbers.h"
#include "rcr/powerup/sv_cells.h"
#include "rcr/satchel/sv_cult.h"

#include <climits>
#include <unordered_map>
void Blaster_PlaceOnMap( void );
void Sniper_PlaceOnMap( void );
void Blaster_TopUp( void );

#define POWERUP_GIVE_DELAY 10.0f
#define POWERUP_WATCH_TIME 0.5f
#define POWERUP_LAST_DELAY 0.1f
#define POWERUP_EMPTY_DELAY 0.1f
#define POWERUP_CELLS_DELAY 2.0f

extern int gmsgPwrEn;
extern int gmsgPwrSound;

static int s_iStash[33];
static int s_iStashUser[33];

static int &Stash( CBaseEntity *pPlayer )
{
	static int s_iNone;
	const int i = pPlayer->entindex();
	if ( i < 1 || i > 32 )
		return s_iNone = 0;
	const int user = GETPLAYERUSERID( pPlayer->edict() );
	if ( s_iStashUser[i] != user )
	{
		s_iStashUser[i] = user;
		s_iStash[i]     = 0;
	}
	return s_iStash[i];
}

static constexpr int POWERUP_WIRE_MAX = 32767;

static void SendNumber( CBaseEntity *pPlayer, int iEnergy )
{
	if ( !( pPlayer->pev->flags & FL_CLIENT ) )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgPwrEn, NULL, pPlayer->pev );
	WRITE_SHORT( min( iEnergy, POWERUP_WIRE_MAX ) );
	MESSAGE_END();
}

static unsigned long long s_powerUpTurn = 0;

class CEvolutionItem : public CBaseEntity
{
  public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void EXPORT WatchThink( void );
	void SetCarrier( CBaseEntity *pPlayer )
	{
		++s_powerUpTurn;
		m_hCarrier  = pPlayer;
		m_flGiveAt  = 0;
		m_flEmptyAt = 0;
		m_iEnergy   = POWERUP_ENERGY_FULL;
		if ( pPlayer )
		{
			m_iEnergy += Stash( pPlayer );
			Stash( pPlayer ) = 0;
		}
		SendEnergy();
		if ( pPlayer && gmsgPwrSound && ( pPlayer->pev->flags & FL_CLIENT ) &&
		     !( pPlayer->pev->flags & ( FL_FAKECLIENT | FL_PROXY ) ) )
		{
			MESSAGE_BEGIN( MSG_ONE, gmsgPwrSound, NULL, pPlayer->pev );
			MESSAGE_END();
		}
	}
	void TakeOver( CBaseEntity *pVictim, CBaseEntity *pKiller )
	{
		const int iLeft = (CBaseEntity *)m_hCarrier == pVictim ? m_iEnergy : 0;
		SetCarrier( pKiller );
		if ( iLeft > POWERUP_ENERGY_FULL )
		{
			m_iEnergy += min( iLeft - POWERUP_ENERGY_FULL, INT_MAX - m_iEnergy );
			SendEnergy();
		}
	}
	bool Spend( CBasePlayer *pPlayer, int iCost );
	bool Add( CBasePlayer *pPlayer, int iEnergy, int &iEnergyAdded, int &iArmorAdded );
	bool AddBox( CBasePlayer *pPlayer, int iEnergy );
	void SomebodyDied( void )
	{
		m_flLastAt     = gpGlobals->time + POWERUP_LAST_DELAY;
		pev->nextthink = m_flLastAt;
	}

  private:
	void GiveToRandomPlayer( bool bMayRepeat );
	void RanOut( void );
	void SendEnergy( void );
	void GiveToLastAlive( void );

	EHANDLE m_hCarrier;
	EHANDLE m_hLast;
	float m_flGiveAt;
	float m_flLastAt;
	int m_iEnergy;
	float m_flEmptyAt;
	float m_flCellsAt;
};

LINK_ENTITY_TO_CLASS( item_evolution, CEvolutionItem );

static bool CanCarry( CBaseEntity *pPlayer )
{
	return pPlayer && pPlayer->IsPlayer() && pPlayer->IsAlive() && pPlayer->pev->solid != SOLID_NOT &&
	       !( pPlayer->pev->effects & EF_NODRAW ) && !FStringNull( pPlayer->pev->netname );
}

void CEvolutionItem::Precache( void )
{
	PRECACHE_SOUND( POWERUP_SOUND );
	PowerUpCells_Precache();
}

void CEvolutionItem::Spawn( void )
{
	Precache();
	pev->movetype = MOVETYPE_NONE;
	pev->solid    = SOLID_NOT;
	pev->effects |= EF_NODRAW;
	m_flGiveAt  = 0;
	m_flCellsAt = gpGlobals->time + POWERUP_CELLS_DELAY;
	SetThink( &CEvolutionItem::WatchThink );
	pev->nextthink = gpGlobals->time + POWERUP_WATCH_TIME;
}

void CEvolutionItem::WatchThink( void )
{
	pev->nextthink = gpGlobals->time + POWERUP_WATCH_TIME;

	if ( m_flCellsAt == 0 )
		Blaster_TopUp();

	if ( m_flCellsAt != 0 && gpGlobals->time >= m_flCellsAt )
	{
		m_flCellsAt = 0;
		PowerUpCells_Spawn();
		Blaster_PlaceOnMap();
		Sniper_PlaceOnMap();
	}

	if ( m_flEmptyAt != 0 )
	{
		if ( gpGlobals->time < m_flEmptyAt )
			pev->nextthink = m_flEmptyAt;
		else
			RanOut();
	}

	if ( m_flLastAt != 0 )
	{
		if ( gpGlobals->time < m_flLastAt )
			pev->nextthink = m_flLastAt;
		else
		{
			m_flLastAt = 0;
			GiveToLastAlive();
		}
	}

	CBaseEntity *pCarrier = m_hCarrier;
	if ( pCarrier && ( (CBasePlayer *)pCarrier )->m_bPowerUp )
		return;

	if ( pCarrier )
		m_hLast = pCarrier;
	m_hCarrier = NULL;

	bool anyone = false;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		if ( CanCarry( UTIL_PlayerByIndex( i ) ) )
			anyone = true;
	}

	if ( !anyone )
		m_flGiveAt = 0;
	else if ( m_flGiveAt == 0 )
		m_flGiveAt = gpGlobals->time + POWERUP_GIVE_DELAY;
	else if ( gpGlobals->time >= m_flGiveAt )
		GiveToRandomPlayer( true );
}

void CEvolutionItem::SendEnergy( void )
{
	CBaseEntity *pCarrier = m_hCarrier;
	if ( !pCarrier )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgPwrEn, NULL, pCarrier->pev );
	WRITE_SHORT( min( m_iEnergy, POWERUP_WIRE_MAX ) );
	MESSAGE_END();
}

bool CEvolutionItem::Spend( CBasePlayer *pPlayer, int iCost )
{
	if ( (CBaseEntity *)m_hCarrier != pPlayer || !pPlayer->m_bPowerUp )
		return false;
	int iLevel = (int)CVAR_GET_FLOAT( "rcbot_difficulty" );
	if ( iLevel < 1 || iLevel > 4 )
		iLevel = 2;
	m_iEnergy = max( 0, m_iEnergy - (int)( iCost * POWERUP_LEVEL_COST[iLevel - 1] + 0.5f ) );
	SendEnergy();
	if ( !m_iEnergy && m_flEmptyAt == 0 )
	{
		m_flEmptyAt    = gpGlobals->time + POWERUP_EMPTY_DELAY;
		pev->nextthink = m_flEmptyAt;
	}
	return true;
}

static int AddArmor( CBasePlayer *pPlayer, int iEnergy )
{
	if ( iEnergy <= 0 )
		return 0;
	const float flRoom = max( 0.0f, MAX_NORMAL_BATTERY - pPlayer->pev->armorvalue );
	const int iAdded   = (int)min<float>( iEnergy, flRoom );
	pPlayer->pev->armorvalue += iAdded;
	return iAdded;
}

bool CEvolutionItem::Add( CBasePlayer *pPlayer, int iEnergy, int &iEnergyAdded, int &iArmorAdded )
{
	if ( (CBaseEntity *)m_hCarrier != pPlayer || !pPlayer->m_bPowerUp )
		return false;
	iEnergyAdded = min( iEnergy, max( 0, POWERUP_ENERGY_MAX - m_iEnergy ) );
	m_iEnergy   += iEnergyAdded;
	iArmorAdded  = AddArmor( pPlayer, iEnergy - iEnergyAdded );
	if ( !iEnergyAdded && !iArmorAdded )
		return false;
	if ( iEnergyAdded )
		m_flEmptyAt = 0;
	SendEnergy();
	return true;
}

bool CEvolutionItem::AddBox( CBasePlayer *pPlayer, int iEnergy )
{
	if ( (CBaseEntity *)m_hCarrier != pPlayer || !pPlayer->m_bPowerUp )
		return false;
	m_iEnergy += min( max( 0, iEnergy ), max( 0, POWERUP_ENERGY_MAX - m_iEnergy ) );
	m_flEmptyAt = 0;
	SendEnergy();
	return true;
}

void CEvolutionItem::RanOut( void )
{
	m_flEmptyAt           = 0;
	CBasePlayer *pCarrier = (CBasePlayer *)(CBaseEntity *)m_hCarrier;
	if ( !pCarrier || !pCarrier->m_bPowerUp )
		return;
	pCarrier->SetPowerUp( FALSE );
	m_hLast    = pCarrier;
	m_hCarrier = NULL;
	UTIL_LogPrintf( "PowerUp: %s is out of energy\n", STRING( pCarrier->pev->netname ) );
	ClientPrint( pCarrier->pev, HUD_PRINTCENTER, "Out of energy! The PowerUp is gone\n" );
	GiveToRandomPlayer( false );
}

void CEvolutionItem::GiveToLastAlive( void )
{
	CBasePlayer *pLastAlive = NULL;
	int playing = 0, alive = 0;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pTry = (CBasePlayer *)UTIL_PlayerByIndex( i );
		if ( !pTry || FStringNull( pTry->pev->netname ) || pTry->IsObserver() )
			continue;
		playing++;
		if ( CanCarry( pTry ) )
		{
			alive++;
			pLastAlive = pTry;
		}
	}
	if ( playing < 2 || alive != 1 || pLastAlive->m_bPowerUp )
		return;

	CBaseEntity *pCarrier = m_hCarrier;
	if ( pCarrier )
	{
		( (CBasePlayer *)pCarrier )->SetPowerUp( FALSE );
		m_hLast = pCarrier;
	}

	pLastAlive->SetPowerUp( TRUE );
	SetCarrier( pLastAlive );
	UTIL_LogPrintf( "PowerUp: %s is the last one alive of %d\n", STRING( pLastAlive->pev->netname ), playing );

	UTIL_ClientPrintAll( HUD_PRINTCENTER, UTIL_VarArgs( "%s is the last one alive and has the PowerUp!\n", STRING( pLastAlive->pev->netname ) ) );
	ClientPrint( pLastAlive->pev, HUD_PRINTCENTER, "Last one alive! The PowerUp is yours\n" );
}

void CEvolutionItem::GiveToRandomPlayer( bool bMayRepeat )
{
	CBaseEntity *players[32];
	int count          = 0;
	CBaseEntity *pLast = m_hLast;

	for ( int i = 1; i <= gpGlobals->maxClients && count < 32; i++ )
	{
		CBaseEntity *pTry = UTIL_PlayerByIndex( i );
		if ( CanCarry( pTry ) && pTry != pLast )
			players[count++] = pTry;
	}
	if ( !count && bMayRepeat && CanCarry( pLast ) )
		players[count++] = pLast;
	if ( !count )
		return;

	CBasePlayer *pPlayer = (CBasePlayer *)players[RANDOM_LONG( 0, count - 1 )];
	pPlayer->SetPowerUp( TRUE );
	SetCarrier( pPlayer );

	UTIL_ClientPrintAll( HUD_PRINTCENTER, UTIL_VarArgs( "%s has the PowerUp. Hunt them down!\n", STRING( pPlayer->pev->netname ) ) );
	ClientPrint( pPlayer->pev, HUD_PRINTCENTER, "You have the PowerUp! Everybody hunts you\n" );
}

void PowerUp_PlayerKilled( CBasePlayer *pVictim, entvars_t *pevAttacker )
{
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	if ( pItem )
		pItem->SomebodyDied();

	SendNumber( pVictim, 0 );
	if ( !pVictim->m_bPowerUp )
		return;
	pVictim->SetPowerUp( FALSE );

	CBaseEntity *pAttacker = pevAttacker ? CBaseEntity::Instance( pevAttacker ) : NULL;
	if ( !pAttacker || pAttacker == pVictim || !pAttacker->IsPlayer() || !pAttacker->IsAlive() )
		return;
	if ( g_pGameRules->PlayerRelationship( pVictim, pAttacker ) == GR_TEAMMATE )
		return;

	if ( !pItem )
		return;

	CBasePlayer *pKiller = (CBasePlayer *)pAttacker;
	pKiller->SetPowerUp( TRUE );
	pItem->TakeOver( pVictim, pKiller );
	ClientPrint( pKiller->pev, HUD_PRINTCENTER, "You took the PowerUp! Until you die\n" );
}

bool PowerUp_Spend( CBasePlayer *pPlayer, int iCost )
{
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	return pItem && pItem->Spend( pPlayer, iCost );
}

struct PowerUpAttackCharge
{
	EHANDLE owner;
	unsigned long long turn;
	int cost;
};

namespace
{
	struct TrackedAttack
	{
		EHANDLE entity;
		std::shared_ptr<PowerUpAttackCharge> charge;
	};

	std::shared_ptr<PowerUpAttackCharge> s_attack;
	std::unordered_map<entvars_s *, TrackedAttack> s_trackedAttacks;

	bool ChargePending( const PowerUpAttackCharge &charge )
	{
		return charge.cost > 0 && charge.turn == s_powerUpTurn;
	}

	std::shared_ptr<PowerUpAttackCharge> AttackFor( entvars_s *pevSource )
	{
		auto found = s_trackedAttacks.find( pevSource );
		if ( found == s_trackedAttacks.end() || !ChargePending( *found->second.charge ) )
			return nullptr;
		CBaseEntity *pEntity = found->second.entity;
		return pEntity && pEntity->pev == pevSource ? found->second.charge : nullptr;
	}
}

PowerUpAttack::PowerUpAttack( CBasePlayer *pPlayer, int iCost ) : m_previous( s_attack )
{
	s_attack.reset();
	if ( iCost > 0 && pPlayer->m_bPowerUp )
	{
		s_attack = std::make_shared<PowerUpAttackCharge>();
		s_attack->owner = pPlayer;
		s_attack->turn = s_powerUpTurn;
		s_attack->cost = iCost;
	}
}

PowerUpAttack::PowerUpAttack( CBaseEntity *pSource ) : m_previous( s_attack )
{
	s_attack = AttackFor( pSource->pev );
}

PowerUpAttack::~PowerUpAttack()
{
	s_attack = m_previous;
}

void PowerUp_TrackAttack( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return;
	if ( !s_attack || !ChargePending( *s_attack ) )
	{
		s_trackedAttacks.erase( pEntity->pev );
		return;
	}
	auto &source = s_trackedAttacks[pEntity->pev];
	source.entity = pEntity;
	source.charge = s_attack;
}

void PowerUp_AttackHit( CBaseEntity *pVictim, entvars_s *pevInflictor, entvars_s *pevAttacker )
{
	auto charge = AttackFor( pevInflictor );
	if ( !charge && pevInflictor == pevAttacker )
		charge = s_attack;
	if ( !charge || !ChargePending( *charge ) )
		return;

	CBaseEntity *pOwner = charge->owner;
	if ( !pVictim->IsAlive() || !pOwner || pOwner->pev != pevAttacker || pOwner == pVictim ||
		!pOwner->IsAlive() || Cult_Allied( pOwner->edict(), pVictim->edict() ) )
		return;
	if ( pVictim->IsPlayer() && g_pGameRules->PlayerRelationship( pVictim, pOwner ) == GR_TEAMMATE )
		return;

	const int iCost = charge->cost;
	charge->cost = 0;
	PowerUp_Spend( static_cast<CBasePlayer *>( pOwner ), iCost );
}

void PowerUp_PruneAttacks()
{
	static float flLastPrune = -1;
	if ( gpGlobals->time >= flLastPrune && gpGlobals->time - flLastPrune < 1 )
		return;
	flLastPrune = gpGlobals->time;

	for ( auto it = s_trackedAttacks.begin(); it != s_trackedAttacks.end(); )
	{
		if ( (CBaseEntity *)it->second.entity == NULL || !ChargePending( *it->second.charge ) )
			it = s_trackedAttacks.erase( it );
		else
			++it;
	}
}

void PowerUp_ClearAttacks()
{
	s_attack.reset();
	s_trackedAttacks.clear();
}

bool PowerUp_AddEnergy( CBasePlayer *pPlayer, int iEnergy, int &iEnergyAdded, int &iArmorAdded )
{
	iEnergyAdded = 0;
	iArmorAdded  = 0;
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	if ( pItem && pItem->Add( pPlayer, iEnergy, iEnergyAdded, iArmorAdded ) )
		return true;
	if ( pPlayer->m_bPowerUp )
		return false;
	int &iStash = Stash( pPlayer );
	iEnergyAdded = min( iEnergy, max( 0, POWERUP_ENERGY_MAX - iStash ) );
	iStash      += iEnergyAdded;
	iArmorAdded  = AddArmor( pPlayer, iEnergy - iEnergyAdded );
	if ( !iEnergyAdded && !iArmorAdded )
		return false;
	if ( iEnergyAdded )
		SendNumber( pPlayer, iStash );
	return true;
}

int PowerUp_TakeStash( CBasePlayer *pPlayer )
{
	int &iStash  = Stash( pPlayer );
	const int n  = iStash;
	iStash       = 0;
	SendNumber( pPlayer, 0 );
	return n;
}

void PowerUp_AddStash( CBasePlayer *pPlayer, int iEnergy )
{
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	if ( pItem && pItem->AddBox( pPlayer, iEnergy ) )
		return;
	int &iStash = Stash( pPlayer );
	iStash      = max( iStash, min( POWERUP_ENERGY_MAX, iStash + iEnergy ) );
	SendNumber( pPlayer, iStash );
}

void EvolutionItem_SpawnOnMap( void )
{
	if ( g_pGameRules && g_pGameRules->IsDeathmatch() )
		CBaseEntity::Create( "item_evolution", g_vecZero, g_vecZero );
}
