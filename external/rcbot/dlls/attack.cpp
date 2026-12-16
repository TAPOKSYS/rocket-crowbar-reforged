
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "bot_const.h"
#include "bot.h"
#include "bot_weapons.h"
#include "waypoint.h"
#include "navbot.h"
#include "fight.h"
#include "attack.h"
#include "../../../rcr/difficulty/difficulty.h"

#include <sys/stat.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
	constexpr float CHECK_PERIOD = 2.0f;
	constexpr float CHOICE_TIME = 1.0f;

	struct Attack
	{
		char weapon[DIFF_WEAPON_KEY_CAPACITY];
		int button;
		bool power;
		float min, max;
		bool indoor;
		float hold;
	};

	std::vector<Attack> s_attacks;
	float s_nextCheck = 0;
	long long s_fileStamp = -1;

	struct State
	{
		int choice = -1;
		float choiceEnd = 0, holdEnd = -1;
	};
	State s_state[33];

	bool Parse(const char* line, Attack& a)
	{
		char button[8], power[8], indoor[8], extra[2];
		if (std::sscanf(line, "%127s %7s %7s %f %f %7s %f %1s", a.weapon, button, power, &a.min, &a.max, indoor, &a.hold, extra) != 7)
			return false;
		if (std::strcmp(a.weapon, "grenade") == 0)
			std::strcpy(a.weapon, "handgrenade");
		else if (const char* key = Difficulty_WeaponKey(a.weapon))
			std::memmove(a.weapon, key, std::strlen(key) + 1);
		a.button = std::strcmp(button, "lmb") == 0 ? IN_ATTACK : std::strcmp(button, "rmb") == 0 ? IN_ATTACK2 : 0;
		a.power = std::strcmp(power, "power") == 0;
		a.indoor = std::strcmp(indoor, "yes") == 0;
		return a.button != 0 && (a.power || std::strcmp(power, "normal") == 0) &&
			(a.indoor || std::strcmp(indoor, "no") == 0) &&
			std::isfinite(a.min) && std::isfinite(a.max) && std::isfinite(a.hold) &&
			a.min >= 0 && a.max >= a.min && a.hold >= 0 && a.hold <= 10;
	}

	void Refresh()
	{
		const float now = gpGlobals->time;
		if (now < s_nextCheck && s_nextCheck - now <= CHECK_PERIOD)
			return;
		s_nextCheck = now + CHECK_PERIOD;

		char name[512];
		char file[] = "attacks.txt";
		UTIL_BuildFileName(name, file);
		struct stat info;
#ifdef _WIN32
		const long long stamp = stat(name, &info) == 0 ? static_cast<long long>(info.st_mtime) * 1000000000LL : 0;
#else
		const long long stamp = stat(name, &info) == 0 ?
			static_cast<long long>(info.st_mtim.tv_sec) * 1000000000LL + info.st_mtim.tv_nsec : 0;
#endif
		if (stamp == s_fileStamp)
			return;
		s_fileStamp = stamp;

		s_attacks.clear();
		for (State& s : s_state)
			s = State();
		std::FILE* f = std::fopen(name, "r");
		char line[256], text[96];
		int number = 0;
		while (f != nullptr && std::fgets(line, sizeof(line), f))
		{
			number++;
			if (char* comment = std::strchr(line, '#'))
				*comment = 0;
			if (line[std::strspn(line, " \t\r\n")] == 0)
				continue;
			Attack a;
			if (Parse(line, a))
				s_attacks.push_back(a);
			else
			{
				snprintf(text, sizeof(text), "attacks.txt: line %d is wrong, skipped", number);
				NavLog(text);
			}
		}
		if (f != nullptr)
			std::fclose(f);
		snprintf(text, sizeof(text), "attacks.txt: %d attacks in use", static_cast<int>(s_attacks.size()));
		NavLog(text);
	}

	bool Fits(const Attack& a, const edict_t* pEdict, const float distance)
	{
		return distance >= a.min && distance <= a.max && (a.indoor || FightUnderSky(pEdict));
	}

	bool Listed(const Attack& a, const char* weapon, const bool power)
	{
		return weapon && a.power == power && std::strcmp(a.weapon, weapon) == 0;
	}
}

bool AttackListed(const int weapon, const edict_t* pEdict)
{
	Refresh();
	const char* key = RcrWeaponKey(weapon);
	const bool power = NavHasPowerUp(pEdict);
	for (const Attack& a : s_attacks)
		if (Listed(a, key, power))
			return true;
	return false;
}

bool AttackFits(const int weapon, const edict_t* pEdict, const float distance)
{
	Refresh();
	const char* key = RcrWeaponKey(weapon);
	const bool power = NavHasPowerUp(pEdict);
	for (const Attack& a : s_attacks)
		if (Listed(a, key, power) && Fits(a, pEdict, distance))
			return true;
	return false;
}

void AttackFrame(CBot* pBot)
{
	Refresh();
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	State& s = s_state[index];
	const edict_t* pEnemy = pBot->m_pEnemy;
	const int weapon = pBot->m_pCurrentWeapon != nullptr ? pBot->m_pCurrentWeapon->GetID() : 0;
	if (pEnemy == nullptr || pBot->pev->deadflag != DEAD_NO || !AttackListed(weapon, pBot->m_pEdict))
	{
		s = State();
		return;
	}
	const float now = gpGlobals->time;
	if (s.holdEnd - now > 10.0f || s.choiceEnd - now > CHOICE_TIME)
		s = State();
	const char* key = RcrWeaponKey(weapon);
	const bool power = NavHasPowerUp(pBot->m_pEdict);
	const bool held = s.choice >= 0 && now < s.holdEnd && Listed(s_attacks[s.choice], key, power);
	const bool wants = (pBot->pev->button & (IN_ATTACK | IN_ATTACK2)) != 0;
	pBot->pev->button &= ~(IN_ATTACK | IN_ATTACK2);
	if (held)
	{
		pBot->pev->button |= s_attacks[s.choice].button;
		return;
	}
	if (s.holdEnd >= 0)
	{
		s = State();
		return;
	}
	if (!wants)
		return;
	const float distance = (pEnemy->v.origin - pBot->pev->origin).Length();
	if (s.choice < 0 || now >= s.choiceEnd || !Listed(s_attacks[s.choice], key, power) ||
		!Fits(s_attacks[s.choice], pBot->m_pEdict, distance))
	{
		std::vector<int> fit;
		for (int i = 0; i < static_cast<int>(s_attacks.size()); i++)
			if (Listed(s_attacks[i], key, power) && Fits(s_attacks[i], pBot->m_pEdict, distance))
				fit.push_back(i);
		if (fit.empty())
		{
			s = State();
			return;
		}
		s.choice = fit[RANDOM_LONG(0, static_cast<int>(fit.size()) - 1)];
		s.choiceEnd = now + CHOICE_TIME;
	}
	const Attack& attack = s_attacks[s.choice];
	const bool sniperTap = weapon == VALVE_WEAPON_SNIPER && power && attack.button == IN_ATTACK;
	if (attack.hold > 0 || sniperTap)
		s.holdEnd = now + attack.hold;
	pBot->pev->button |= attack.button;
}
