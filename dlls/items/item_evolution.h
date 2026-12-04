#ifndef ITEM_EVOLUTION_H
#define ITEM_EVOLUTION_H

void EvolutionItem_SpawnOnMap( void );

class CBasePlayer;
struct entvars_s;
void PowerUp_PlayerKilled( CBasePlayer *pVictim, struct entvars_s *pevAttacker );

bool PowerUp_Spend( CBasePlayer *pPlayer, int iCost );
bool PowerUp_AddEnergy( CBasePlayer *pPlayer, int iEnergy );
int PowerUp_TakeStash( CBasePlayer *pPlayer );
void PowerUp_AddStash( CBasePlayer *pPlayer, int iEnergy );

#endif
