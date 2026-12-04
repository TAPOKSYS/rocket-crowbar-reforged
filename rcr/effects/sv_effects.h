#pragma once

class CBaseEntity;

#define FX_FLASH ( 1 << 24 )
#define FX_PULL  ( 1 << 25 )
#define FX_GRIP  ( 1 << 26 )
#define FX_CRAB  ( 1 << 27 )

void Fx_Tile( CBaseEntity *pPlayer, int bits );
void Fx_Update( CBaseEntity *pPlayer );
