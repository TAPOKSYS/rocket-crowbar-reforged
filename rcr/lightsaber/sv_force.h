#pragma once

class CBasePlayer;

float Lightsaber_DamageScale( CBasePlayer *pPlayer );

bool Lightsaber_TakePierce( void );

void Lightsaber_Hurt( CBaseEntity *pVictim, CBasePlayer *pAttacker, float flDamage, int bitsDamage, BOOL bPierce, const char *pszKillName );

bool Lightsaber_InArc( CBasePlayer *pHolder, CBaseEntity *pVictim, float flReach );

void Lightsaber_Grip( CBasePlayer *pHolder );

bool Lightsaber_Gripping( CBasePlayer *pHolder );

void Lightsaber_PrecacheForce( void );

void Lightsaber_Breath( CBasePlayer *pPlayer );

const char *Lightsaber_KillName( entvars_t *pevKiller );
