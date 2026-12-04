// hlrefactor: the bots' attacks come from the text file rcbot/attacks.txt (attack.cpp)
#ifndef ATTACK_H
#define ATTACK_H

class CBot;

bool AttackListed(int weapon, const edict_t* pEdict);               // the file has lines for it now
bool AttackFits(int weapon, const edict_t* pEdict, float distance); // one of them can be used
void AttackFrame(CBot* pBot);                                       // the buttons, before his move

#endif
