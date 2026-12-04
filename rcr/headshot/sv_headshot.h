#ifndef RCR_HEADSHOT_H
#define RCR_HEADSHOT_H


void Headshot_Precache( void );
void Headshot_Clear( void );
void Headshot_Hit( CBaseEntity *pVictim );
CBaseEntity *Headshot_BeginDamage( CBaseEntity *pVictim );
void Headshot_EndDamage( CBaseEntity *pPrevious );
void Headshot_Death( CBaseEntity *pVictim, entvars_t *pevKiller );

#endif
