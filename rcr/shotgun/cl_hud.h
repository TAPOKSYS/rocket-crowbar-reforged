#pragma once

void HUD_StartCrateCharge( void );
void Shotgun_StudioPartLight( const char *pszPart, const struct cl_entity_s *pEntity );
float HUD_CrateCharge( void );
int HUD_ShotgunLamps( void );

#ifndef HL_TESTS
struct cl_entity_s;
struct ref_params_s;
void Shotgun_ViewModel( struct cl_entity_s *view, struct ref_params_s *pparams, int iPulse );
#endif

void Shotgun_LoadBadge( const char *pszDir );
int Shotgun_Badge( bool bPowerUp );
