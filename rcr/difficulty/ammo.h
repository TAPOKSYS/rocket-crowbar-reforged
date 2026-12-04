#pragma once

class CBasePlayer;

#ifdef CLIENT_DLL
inline int Difficulty_AmmoCost( CBasePlayer *, int iAmmo ) { return iAmmo; }
inline float Difficulty_CostScale( void ) { return 1.0f; }
#else
int Difficulty_AmmoCost( CBasePlayer *pPlayer, int iAmmo );
float Difficulty_CostScale( void );
#endif

inline void Difficulty_SpendAmmo( CBasePlayer *pPlayer, int &iHave, int iAmmo )
{
	const int iCost = Difficulty_AmmoCost( pPlayer, iAmmo );
	iHave -= iCost < iHave ? iCost : iHave;
}

inline void Difficulty_SpendClip( CBasePlayer *pPlayer, int &iClip, int &iReserve, int iAmmo )
{
	const int iCost     = Difficulty_AmmoCost( pPlayer, iAmmo );
	const int iFromClip = iCost < iClip ? iCost : iClip;
	iClip -= iFromClip;
	iReserve -= iCost - iFromClip < iReserve ? iCost - iFromClip : iReserve;
}
