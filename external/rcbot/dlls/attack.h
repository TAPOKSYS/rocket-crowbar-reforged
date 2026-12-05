#ifndef ATTACK_H
#define ATTACK_H

class CBot;

bool AttackListed(int weapon, const edict_t* pEdict);
bool AttackFits(int weapon, const edict_t* pEdict, float distance);
void AttackFrame(CBot* pBot);

#endif
