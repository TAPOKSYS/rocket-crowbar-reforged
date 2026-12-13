#ifndef FIGHT_H
#define FIGHT_H

class CBot;

struct FightLevel
{
	float aimSkill;
	float aimTime;
	float turn;
	float lead;
	float viewCos;
	bool velocityError;
	float period;
	float moves[8];
	float viewDist;
	float foeDist;
	float darkMin;
};

void FightRegisterCvar();
bool FightFreeFire();
bool FightMayShoot(entvars_t* pev, const edict_t* pEnemy);
const FightLevel& FightCurrent();
float FightSeeDistance(const edict_t* pTarget);
Vector FightLead(CBot* pBot, const edict_t* pEnemy);
float FightWeaponBias(int weaponId, float distance);
bool FightUnderSky(const edict_t* pEdict);
bool FightRpgBanned(CBot* pBot, const edict_t* pEnemy);
void FightRpgGuard(CBot* pBot);
void FightFrame(CBot* pBot);
void FightSwordChase(CBot* pBot);
void FightDied(CBot* pBot);
void FightServerFrame();
void FightFlush();

#endif
