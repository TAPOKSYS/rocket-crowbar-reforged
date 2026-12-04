#ifndef RL_GRENADE_H
#define RL_GRENADE_H

enum rl_grenade_e
{
	RL_GRENADE_FLASH = 0,
	RL_GRENADE_LAUNCH,
	RL_GRENADE_STICKY,
	RL_GRENADE_GRAVITY,
};

void RlGrenade_Precache( void );
void RlGrenade_Throw( entvars_t *pevOwner, Vector vecStart, Vector vecVelocity, float flTime, int iKind );
void RlGrenade_RemoveAll( edict_t *pThrower );

#endif
