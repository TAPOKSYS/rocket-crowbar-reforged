#pragma once

class CBasePlayer;
class CBaseEntity;
struct edict_s;
struct entvars_s;

int Cult_ReleaseCrab( CBasePlayer *pOwner, float flWeaken );
bool Cult_Allied( edict_s *pOne, edict_s *pOther );
bool Cult_CanTakeDamage( CBaseEntity *pVictim, CBaseEntity *pAttacker );
bool Cult_IsServant( CBaseEntity *pPlayer );
const char *Cult_CreditKill( CBasePlayer *pVictim, entvars_s **ppKiller, entvars_s **ppInflictor );
void Cult_Frame( void );
bool Cult_ServantEdict( edict_s *pEdict );
