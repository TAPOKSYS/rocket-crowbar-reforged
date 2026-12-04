#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "gameplay/gamerules.h"
#include "items/item_evolution.h"
#include "rcr/powerup/numbers.h"
#include "rcr/powerup/sv_cells.h"

#define POWERUP_GIVE_DELAY 10.0f
#define POWERUP_WATCH_TIME 0.5f
#define POWERUP_LAST_DELAY 0.1f
#define POWERUP_SOUND      "rcr/powerup.wav"
#define POWERUP_EMPTY_DELAY 0.1f
#define POWERUP_CELLS_DELAY 2.0f

extern int gmsgPwrEn;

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

static void SendNumber( CBaseEntity *pPlayer, int iEnergy )
{
	if ( !( pPlayer->pev->flags & FL_CLIENT ) )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgPwrEn, NULL, pPlayer->pev );
	WRITE_SHORT( iEnergy );
	MESSAGE_END();
}

class CEvolutionItem : public CBaseEntity
{
  public:
	void Spawn( void ) override;
	void Precache( void ) override;
	void EXPORT WatchThink( void );
	void SetCarrier( CBaseEntity *pPlayer )
	{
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
	}
	void TakeOver( CBaseEntity *pVictim, CBaseEntity *pKiller )
	{
		const int iLeft = (CBaseEntity *)m_hCarrier == pVictim ? m_iEnergy : 0;
		SetCarrier( pKiller );
		if ( iLeft > POWERUP_ENERGY_FULL )
		{
			m_iEnergy += iLeft - POWERUP_ENERGY_FULL;
			SendEnergy();
		}
	}
	bool Spend( CBasePlayer *pPlayer, int iCost );
	bool Add( CBasePlayer *pPlayer, int iEnergy );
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

	if ( m_flCellsAt != 0 && gpGlobals->time >= m_flCellsAt )
	{
		m_flCellsAt = 0;
		PowerUpCells_Spawn();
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
	WRITE_SHORT( m_iEnergy );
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

bool CEvolutionItem::Add( CBasePlayer *pPlayer, int iEnergy )
{
	if ( (CBaseEntity *)m_hCarrier != pPlayer || !pPlayer->m_bPowerUp )
		return false;
	if ( m_iEnergy >= POWERUP_ENERGY_MAX )
		return false;
	m_iEnergy   = min( POWERUP_ENERGY_MAX, m_iEnergy + iEnergy );
	m_flEmptyAt = 0;
	SendEnergy();
	return true;
}

bool CEvolutionItem::AddBox( CBasePlayer *pPlayer, int iEnergy )
{
	if ( (CBaseEntity *)m_hCarrier != pPlayer || !pPlayer->m_bPowerUp )
		return false;
	m_iEnergy   = max( m_iEnergy, min( POWERUP_ENERGY_MAX, m_iEnergy + iEnergy ) );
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
	EMIT_SOUND( pLastAlive->edict(), CHAN_STATIC, POWERUP_SOUND, 1, ATTN_NONE );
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
	EMIT_SOUND( pPlayer->edict(), CHAN_STATIC, POWERUP_SOUND, 1, ATTN_NONE );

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
	EMIT_SOUND( pKiller->edict(), CHAN_STATIC, POWERUP_SOUND, 1, ATTN_NONE );
	ClientPrint( pKiller->pev, HUD_PRINTCENTER, "You took the PowerUp! Until you die\n" );
}

bool PowerUp_Spend( CBasePlayer *pPlayer, int iCost )
{
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	return pItem && pItem->Spend( pPlayer, iCost );
}

bool PowerUp_AddEnergy( CBasePlayer *pPlayer, int iEnergy )
{
	CEvolutionItem *pItem = (CEvolutionItem *)UTIL_FindEntityByClassname( NULL, "item_evolution" );
	if ( pItem && pItem->Add( pPlayer, iEnergy ) )
		return true;
	if ( pPlayer->m_bPowerUp )
		return false;
	int &iStash = Stash( pPlayer );
	if ( iStash >= POWERUP_ENERGY_MAX )
		return false;
	iStash = min( POWERUP_ENERGY_MAX, iStash + iEnergy );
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
