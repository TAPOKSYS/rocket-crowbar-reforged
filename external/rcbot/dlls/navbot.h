#ifndef NAVBOT_H
#define NAVBOT_H

class CBot;

void NavReset();
void NavOnPointAdded(int index);
void NavHumanFrame(edict_t* pPlayer, bool autowaypoint);
bool NavIsBotPoint(int index);
bool NavIsHumanLink(int from, int to);
int NavHumanIndex(int index);
int NavHumanCount();
void NavLoadBot();
void NavSaveBot();
int NavStale10(const Vector& at);
bool NavExploring(CBot* pBot);
int NavRoamGoal(CBot* pBot, int iGoal);
edict_t* NavPreferCarrier(CBot* pBot, edict_t* pEnemy);
void NavFrame(CBot* pBot);
void NavTrips(CBot* pBot);
void NavKeepMoving(CBot* pBot);
bool NavHasPowerUp(const edict_t* pEdict);
void NavGuard(CBot* pBot);
void NavDied(CBot* pBot);
bool NavAvoid(CBot* pBot, int from, int to);
bool NavIsLift(const edict_t* pDoor);
int NavCurrentPoint(CBot* pBot, int iPoint);
void NavLinkFailed(CBot* pBot, int from, int to);
void NavFlush();
void NavLog(const char* text);
bool NavSwimming(CBot* pBot);
bool NavFree(CBot* pBot);
bool NavMayChase(CBot* pBot);
bool NavSafeWay(CBot* pBot, const Vector& dir, float distance);
edict_t* NavFoe(entvars_t* pev);

#endif
