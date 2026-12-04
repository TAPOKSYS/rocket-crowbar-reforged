#pragma once

#ifdef RCBOT_EMBED
void Rcbot_Attach( enginefuncs_t *pEngineFuncs, globalvars_t *pGlobals );
int Rcbot_GetEntityAPI( DLL_FUNCTIONS *pOut, const DLL_FUNCTIONS *pGame, int interfaceVersion );
#endif

int Rcbot_RoamPoint( const float *pos, int current, int previous, float *out, int *flags );
