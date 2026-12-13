#ifndef ITEM_EVOLUTION_H
#define ITEM_EVOLUTION_H

#ifndef CLIENT_DLL
#include <memory>
#endif

void EvolutionItem_SpawnOnMap( void );

class CBasePlayer;
struct entvars_s;
void PowerUp_PlayerKilled( CBasePlayer *pVictim, struct entvars_s *pevAttacker );

#ifndef CLIENT_DLL
class CBaseEntity;
struct PowerUpAttackCharge;

class PowerUpAttack
{
public:
	PowerUpAttack( CBasePlayer *pPlayer, int iCost );
	explicit PowerUpAttack( CBaseEntity *pSource );
	~PowerUpAttack();

	PowerUpAttack( const PowerUpAttack & ) = delete;
	PowerUpAttack &operator=( const PowerUpAttack & ) = delete;

private:
	std::shared_ptr<PowerUpAttackCharge> m_previous;
};

void PowerUp_TrackAttack( CBaseEntity *pEntity );
void PowerUp_AttackHit( CBaseEntity *pVictim, entvars_s *pevInflictor, entvars_s *pevAttacker );
void PowerUp_PruneAttacks();
void PowerUp_ClearAttacks();

bool PowerUp_Spend( CBasePlayer *pPlayer, int iCost );
#endif
bool PowerUp_AddEnergy( CBasePlayer *pPlayer, int iEnergy, int &iEnergyAdded, int &iArmorAdded );
int PowerUp_TakeStash( CBasePlayer *pPlayer );
void PowerUp_AddStash( CBasePlayer *pPlayer, int iEnergy );

#endif
