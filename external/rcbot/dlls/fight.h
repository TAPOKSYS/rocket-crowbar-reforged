// hlrefactor: difficulty levels of the bots, their moves in a fight and what they learn (fight.cpp)
#ifndef FIGHT_H
#define FIGHT_H

class CBot;

struct FightLevel
{
	float aimSkill;   // the bigger, the smaller the aim error
	float aimTime;    // seconds between new aim errors
	float turn;       // turning to the enemy, the bigger the faster (below 1)
	float lead;       // aiming ahead of a running enemy, projectile weapons only
	float viewCos;    // cosine of half the field of view
	bool velocityError; // the enemy's speed adds to the aim error
	float period;     // seconds one move lasts
	float moves[8];   // starting chance of: stand, left, right, duck, jump, back, close, zigzag; 0 = never
};

void FightRegisterCvar();
bool FightFreeFire();                      // rcbot_attack 1: every player is a target
bool FightMayShoot(entvars_t* pev, const edict_t* pEnemy);
const FightLevel& FightCurrent();
Vector FightLead(CBot* pBot, const edict_t* pEnemy);
float FightWeaponBias(int weaponId, float distance); // learned: how much better or worse than its priority a weapon does at this range (1 = nothing learned)
bool FightUnderSky(const edict_t* pEdict);
bool FightRpgBanned(CBot* pBot, const edict_t* pEnemy); // indoors or with the enemy close by
void FightRpgGuard(CBot* pBot);
void FightFrame(CBot* pBot);
void FightDied(CBot* pBot);
void FightServerFrame();
void FightFlush();

#endif
