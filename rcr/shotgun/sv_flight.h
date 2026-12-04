#pragma once

void SgFlight_Start( entvars_t *pev );
Vector SgFlight_Spot( const Vector &vecAt, edict_t *pShooter );
void SgFlight_Aim( entvars_t *pev );
void SgFlight_Stand( entvars_t *pev, const char *pszModel );
BOOL SgFlight_Through( entvars_t *pev, const Vector &vecMove );
void SgFlight_Frame( void );
