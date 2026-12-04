#pragma once

void Hgun_FreezeDamage( CBaseEntity *pVictim, entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage,
                        float flThreshold, float flTime, TraceResult *ptr, const Vector &vecDir );

BOOL Hgun_CanFreeze( CBaseEntity *pVictim, entvars_t *pevAttacker );
void Hgun_Freeze( CBaseEntity *pVictim, float flTime );

void Hgun_ThrowGrenade( CBasePlayer *pPlayer, float flWeaken );

void Hgun_RayEffect( const Vector &vecStart, const Vector &vecEnd, float flStrength );

void Hgun_PrecacheIce( void );

const char *Hornetgun_KillName( const char *pszClass );
