#ifndef RL_EGON_H
#define RL_EGON_H

void RlEgon_Precache( void );
void RlEgon_FireClot( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken );
void RlEgon_FireShrinker( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken );
BOOL RlEgon_Bomb( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken );
void RlEgon_FireNuke( CBaseEntity *pShooter, const Vector &vecSrc, const Vector &vecDir, float flWeaken );
void RlEgon_RemoveAll( edict_t *pPlayer );

#endif
