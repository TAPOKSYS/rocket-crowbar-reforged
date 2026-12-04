#pragma once

void Pistol_LoadBadge( const char *pszDir );
int Pistol_Badge( bool bPowerUp );

int Pistol_ViewSkin( int iPulse );
struct cl_entity_s;
void Pistol_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity );
