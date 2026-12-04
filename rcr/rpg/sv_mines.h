#ifndef RPG_MINES_H
#define RPG_MINES_H

class CBasePlayer;

enum rpg_mine_e
{
	RPG_MINE_SCI = 0,
	RPG_MINE_TURRET,
	RPG_MINE_SPHERE,
	RPG_MINE_CANDLE,
};

void RpgMine_Precache( void );
void RpgMine_Throw( CBasePlayer *pPlayer, int iType, float flWeaken );
void RpgMine_RemoveAll( edict_t *pThrower );

#define LAUNCH_PASS_TIME  1.0f
#define LAUNCH_PASS_THICK 192.0f
void LaunchSmall_Start( entvars_t *pev );
Vector LaunchDive_Spot( const Vector &vecAt, edict_t *pShooter );
void LaunchDive_Aim( entvars_t *pev );
void LaunchDive_End( entvars_t *pev, const char *pszModel );
void LaunchPass_Frame( void );

#endif
