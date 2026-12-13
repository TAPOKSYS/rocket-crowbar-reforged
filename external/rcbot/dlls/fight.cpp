
#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "bot_const.h"
#include "bot.h"
#include "waypoint.h"
#include "navbot.h"
#include "fight.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

namespace
{
	enum { MOVE_STAND, MOVE_LEFT, MOVE_RIGHT, MOVE_DUCK, MOVE_JUMP, MOVE_BACK, MOVE_CLOSE, MOVE_ZIGZAG, MOVES };
	constexpr int LEVELS = 4, RANGES = 3;
	const char* const MOVE_NAME[MOVES] = { "stand", "left", "right", "duck", "jump", "back", "close", "zigzag" };

	const FightLevel LEVEL[LEVELS] = {
		{ 0.10f, 1.4f, 0.25f, 0.0f, 0.766f, true,  1.0f, { 0,     0.50f, 0.50f, 0,     0,     0,     0,     0 }, 900.0f, 500.0f, 0.30f },
		{ 0.20f, 1.0f, 0.50f, 0.4f, 0.707f, false, 1.2f, { 0,     0.30f, 0.30f, 0,     0,     0.06f, 0.06f, 0 }, 1200.0f, 800.0f, 0.40f },
		{ 0.50f, 0.7f, 0.65f, 0.7f, 0.574f, false, 0.7f, { 0,     0.28f, 0.28f, 0.06f, 0.04f, 0.05f, 0.05f, 0.08f }, 1600.0f, 1200.0f, 0.55f },
		{ 0.75f, 0.4f, 0.80f, 1.0f, 0.423f, false, 0.5f, { 0,     0.26f, 0.26f, 0.10f, 0.10f, 0.05f, 0.05f, 0.13f }, 2048.0f, 2048.0f, 0.75f },
	};

	constexpr float FIGHT_RANGE = 1500.0f;
	constexpr float RPG_START_RANGE = 600.0f, RPG_AWAY_STEP = 25.0f, RPG_BACK_STEP = 10.0f;
	constexpr float RPG_MIN_RANGE = 300.0f, RPG_MAX_RANGE = 1000.0f;
	constexpr int RPG_SHOTS = 10;
	float s_rpgRange = RPG_START_RANGE;
	int s_rpgShots = 0, s_rpgSelf = 0;
	int s_rpgAmmo[33];
	constexpr float SCORE_DAMAGE = 50.0f;
	constexpr float LEARN_POWER = 1.5f;
	constexpr float FACTOR_MIN = 0.35f, FACTOR_MAX = 3.0f;
	constexpr int TRIED_ENOUGH = 5;

	cvar_t s_cvar = { "rcbot_difficulty", "2", FCVAR_SERVER };
	cvar_t s_attack = { "rcbot_attack", "1", FCVAR_SERVER };

	struct Learned
	{
		int n = 0;
		float score = 0;
		int nResult = 0;
		float result = 0;
	};
	Learned s_learned[LEVELS][RANGES][MOVES];
	constexpr float RESULT_WEIGHT = 1.0f;
	constexpr float FIGHT_GONE = 4.0f;
	constexpr int FIGHT_MOVES = 24;
	bool s_loaded = false, s_dirty = false;
	float s_nextSave = 0;

	constexpr int WEAPONS = 64, LEADS = 5;
	const float LEAD_MUL[LEADS] = { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f };
	struct Aim
	{
		int n = 0;
		float score = 0;
	};
	Aim s_lead[WEAPONS][LEADS];

	constexpr float WEAPON_DPS = 40.0f, WEAPON_POWER = 1.2f;
	constexpr float WEAPON_BIAS_MIN = 0.6f, WEAPON_BIAS_MAX = 1.6f;
	constexpr int WEAPON_TRIED = 20;
	Aim s_weapon[WEAPONS][RANGES];

	struct Move
	{
		bool active = false;
		int level = 0, range = 0, move = MOVE_STAND, bot = 0, weapon = -1, lead = -1, zig = 0;
		float start = 0, end = 0, seen = 0;
		edict_t* foe = nullptr;
		float foeStart = 0, foeLast = 0, selfStart = 0, selfLast = 0;
		bool fired = false;
	};
	Move s_move[33];

	struct Fight
	{
		bool active = false, fired = false;
		edict_t* foe = nullptr;
		float seen = 0;
		int n = 0;
		struct Used { unsigned char level, range, move; } used[FIGHT_MOVES];
	};
	Fight s_fight[33];

	int LevelIndex()
	{
		const int n = static_cast<int>(CVAR_GET_FLOAT("rcbot_difficulty"));
		return std::max(1, std::min(LEVELS, n)) - 1;
	}

	float Strength(const entvars_t& v)
	{
		return v.health > 0 && v.deadflag == DEAD_NO ? v.health + std::max(0.0f, v.armorvalue) : 0.0f;
	}

	float Worth(const Learned& l)
	{
		return l.score + (l.nResult >= TRIED_ENOUGH ? RESULT_WEIGHT * l.result : 0.0f);
	}

	void Chances(const int level, const int range, float (&out)[MOVES])
	{
		float mean = 0;
		int known = 0;
		for (int m = 0; m < MOVES; m++)
			if (LEVEL[level].moves[m] > 0 && s_learned[level][range][m].n >= TRIED_ENOUGH)
			{
				mean += Worth(s_learned[level][range][m]);
				known++;
			}
		if (known > 0)
			mean /= known;
		float sum = 0;
		for (int m = 0; m < MOVES; m++)
		{
			const Learned& l = s_learned[level][range][m];
			float factor = 1.0f;
			if (l.n >= TRIED_ENOUGH)
				factor = std::max(FACTOR_MIN, std::min(FACTOR_MAX, std::exp(LEARN_POWER * (Worth(l) - mean))));
			out[m] = LEVEL[level].moves[m] * factor;
			sum += out[m];
		}
		for (float& chance : out)
			chance /= sum;
	}

	void FileName(char* name)
	{
		char file[] = "fight_learn.txt";
		UTIL_BuildFileName(name, file);
	}

	void Load()
	{
		s_loaded = true;
		char name[512];
		FileName(name);
		std::FILE* f = std::fopen(name, "r");
		if (f == nullptr)
			return;
		char line[200];
		while (std::fgets(line, sizeof(line), f))
		{
			int level, range, move, n;
			float score;
			int shots, self;
			if (std::sscanf(line, "rpg %f %d %d", &score, &shots, &self) == 3)
			{
				if (score >= RPG_MIN_RANGE && score <= RPG_MAX_RANGE && shots >= 0 && shots < RPG_SHOTS && self >= 0)
				{
					s_rpgRange = score;
					s_rpgShots = shots;
					s_rpgSelf = self;
				}
				continue;
			}
			int weapon, idx, nResult = 0;
			float result = 0;
			if (std::sscanf(line, "lead %d %d %d %f", &weapon, &idx, &n, &score) == 4)
			{
				if (weapon >= 0 && weapon < WEAPONS && idx >= 0 && idx < LEADS && n >= 0 && score >= 0.0f && score <= 4.0f)
				{
					s_lead[weapon][idx].n = n;
					s_lead[weapon][idx].score = score;
				}
				continue;
			}
			if (std::sscanf(line, "weapon %d %d %d %f", &weapon, &idx, &n, &score) == 4)
			{
				if (weapon >= 0 && weapon < WEAPONS && idx >= 0 && idx < RANGES && n >= 0 && score >= 0.0f && score <= 4.0f)
				{
					s_weapon[weapon][idx].n = n;
					s_weapon[weapon][idx].score = score;
				}
				continue;
			}
			if (std::sscanf(line, "%d %d %d %d %f", &level, &range, &move, &n, &score) == 5 &&
				level >= 1 && level <= LEVELS && range >= 0 && range < RANGES && move >= 0 && move < MOVES &&
				n >= 0 && score >= -1.0f && score <= 1.0f)
			{
				Learned& l = s_learned[level - 1][range][move];
				l.n = n;
				l.score = score;
				const char* pBar = std::strchr(line, '|');
				if (pBar != nullptr && std::sscanf(pBar, "| %d %f", &nResult, &result) == 2 && nResult >= 0 &&
					result >= -1.0f && result <= 1.0f)
				{
					l.nResult = nResult;
					l.result = result;
				}
			}
		}
		std::fclose(f);
	}

	void Score(Move& w, const float foeNow, const float selfNow)
	{
		w.active = false;
		const float dealt = std::max(0.0f, w.foeStart - foeNow);
		const float taken = std::max(0.0f, w.selfStart - selfNow);
		if (!w.fired && taken <= 0)
			return;
		const float reward = std::max(-1.0f, std::min(1.0f, ((w.fired ? dealt : 0.0f) - taken) / SCORE_DAMAGE));
		Learned& l = s_learned[w.level][w.range][w.move];
		l.n++;
		l.score += std::max(0.001f, 1.0f / l.n) * (reward - l.score);
		s_dirty = true;

		Fight& e = s_fight[w.bot];
		if (e.active && e.n < FIGHT_MOVES)
		{
			e.used[e.n].level = static_cast<unsigned char>(w.level);
			e.used[e.n].range = static_cast<unsigned char>(w.range);
			e.used[e.n].move = static_cast<unsigned char>(w.move);
			e.n++;
		}

		if (w.fired && w.weapon >= 0 && w.weapon < WEAPONS)
		{
			const float seconds = std::max(0.5f, std::min(w.end, gpGlobals->time) - w.start);
			Aim& a = s_weapon[w.weapon][w.range];
			a.n++;
			a.score += std::max(0.001f, 1.0f / a.n) * (std::min(4.0f, dealt / seconds / WEAPON_DPS) - a.score);
			if (w.lead >= 0 && LEVEL[w.level].lead > 0)
			{
				Aim& d = s_lead[w.weapon][w.lead];
				d.n++;
				d.score += std::max(0.001f, 1.0f / d.n) * (std::min(4.0f, dealt / SCORE_DAMAGE) - d.score);
			}
		}
	}

	void EndFight(Fight& e, const float outcome)
	{
		for (int i = 0; i < e.n; i++)
		{
			Learned& l = s_learned[e.used[i].level][e.used[i].range][e.used[i].move];
			l.nResult++;
			l.result += std::max(0.002f, 1.0f / l.nResult) * (outcome - l.result);
		}
		if (e.n > 0)
			s_dirty = true;
		e = Fight();
	}

	void Finish(Move& w)
	{
		if (!w.active)
			return;
		const float foeNow = w.foe->free ? w.foeLast : Strength(w.foe->v);
		Score(w, std::min(foeNow, w.foeLast), w.selfLast);
	}

	bool Safe(CBot* pBot, const Vector& dir, const float far)
	{
		return NavSafeWay(pBot, dir, far);
	}

	int Pick(CBot* pBot, const int level, const int range)
	{
		float chance[MOVES];
		Chances(level, range, chance);
		UTIL_MakeVectors(Vector(0, pBot->pev->angles.y, 0));
		const Vector right = gpGlobals->v_right;
		if (!Safe(pBot, right * -1.0f, 64.0f))
			chance[MOVE_LEFT] = 0;
		if (!Safe(pBot, right, 64.0f))
			chance[MOVE_RIGHT] = 0;
		const Vector forward = gpGlobals->v_forward;
		if (range == 2 || !Safe(pBot, forward * -1.0f, 96.0f))
			chance[MOVE_BACK] = 0;
		if (range == 0 || !Safe(pBot, forward, 96.0f))
			chance[MOVE_CLOSE] = 0;
		if (!Safe(pBot, right, 64.0f) || !Safe(pBot, right * -1.0f, 64.0f))
			chance[MOVE_ZIGZAG] = 0;
		Vector run = pBot->pev->velocity;
		run.z = 0;
		const Vector up = pBot->pev->origin + Vector(0, 0, 44);
		TraceResult tr;
		(*g_engfuncs.pfnTraceHull)(pBot->pev->origin, up, 1 , 1 , pBot->m_pEdict, &tr);
		if (tr.fStartSolid || tr.flFraction < 1.0f || (run.Length() > 30.0f && !Safe(pBot, run.Normalize(), 160.0f)))
			chance[MOVE_JUMP] = 0;
		float sum = 0;
		for (const float c : chance)
			sum += c;
		if (sum <= 0)
			return MOVE_STAND;
		float roll = RANDOM_FLOAT(0.0f, sum);
		for (int m = 0; m < MOVES; m++)
		{
			roll -= chance[m];
			if (chance[m] > 0 && roll <= 0)
				return m;
		}
		return MOVE_STAND;
	}

	bool Projectile(const int weapon)
	{
		return weapon == VALVE_WEAPON_CROSSBOW || weapon == VALVE_WEAPON_SHOTGUN || weapon == VALVE_WEAPON_RPG ||
			weapon == VALVE_WEAPON_HORNETGUN;
	}

	int ChooseLead(const int weapon)
	{
		if (weapon < 0 || weapon >= WEAPONS)
			return 2;
		float mean = 0;
		int known = 0;
		for (const Aim& a : s_lead[weapon])
			if (a.n >= TRIED_ENOUGH)
			{
				mean += a.score;
				known++;
			}
		if (known > 0)
			mean /= known;
		float chance[LEADS], sum = 0;
		for (int i = 0; i < LEADS; i++)
		{
			const Aim& a = s_lead[weapon][i];
			chance[i] = a.n >= TRIED_ENOUGH ? std::max(FACTOR_MIN, std::min(FACTOR_MAX, std::exp(LEARN_POWER * (a.score - mean)))) : 1.0f;
			if (i == 2)
				chance[i] *= 1.5f;
			sum += chance[i];
		}
		float roll = RANDOM_FLOAT(0.0f, sum);
		for (int i = 0; i < LEADS; i++)
		{
			roll -= chance[i];
			if (roll <= 0)
				return i;
		}
		return 2;
	}
}

float FightWeaponBias(const int weaponId, const float distance)
{
	if (!s_loaded)
		Load();
	if (weaponId < 0 || weaponId >= WEAPONS)
		return 1.0f;
	const int range = distance < 350.0f ? 0 : distance < 800.0f ? 1 : 2;
	if (s_weapon[weaponId][range].n < WEAPON_TRIED)
		return 1.0f;
	float mean = 0;
	int known = 0;
	for (int i = 0; i < WEAPONS; i++)
		if (s_weapon[i][range].n >= WEAPON_TRIED)
		{
			mean += s_weapon[i][range].score;
			known++;
		}
	mean /= known;
	return std::max(WEAPON_BIAS_MIN, std::min(WEAPON_BIAS_MAX, std::exp(WEAPON_POWER * (s_weapon[weaponId][range].score - mean))));
}

void FightRegisterCvar()
{
	CVAR_REGISTER(&s_cvar);
	CVAR_REGISTER(&s_attack);
}

bool FightFreeFire()
{
	return CVAR_GET_FLOAT("rcbot_attack") != 0;
}

bool RcrAllied(edict_t* pOne, edict_t* pOther);

bool FightMayShoot(entvars_t* pev, const edict_t* pEnemy)
{
	if (pEnemy == nullptr || pEnemy->free || pev->waterlevel >= 2 || pEnemy->v.waterlevel >= 2 ||
		RcrAllied(ENT(pev), const_cast<edict_t*>(pEnemy)))
		return false;
	return pEnemy == NavFoe(pev) || (FightFreeFire() && (pEnemy->v.flags & FL_CLIENT));
}

bool FightUnderSky(const edict_t* pEdict)
{
	const Vector from = pEdict->v.origin + pEdict->v.view_ofs;
	TraceResult tr;
	UTIL_TraceLine(from, from + Vector(0, 0, 8192), ignore_monsters, const_cast<edict_t*>(pEdict), &tr);
	return POINT_CONTENTS(tr.vecEndPos + Vector(0, 0, 1)) == CONTENTS_SKY;
}

bool FightRpgBanned(CBot* pBot, const edict_t* pEnemy)
{
	return false;
	if (!FightUnderSky(pBot->m_pEdict))
		return true;
	return pEnemy != nullptr && ((pEnemy->v.origin - pBot->pev->origin).Length() < s_rpgRange || !FightUnderSky(pEnemy));
}

static void CountRpgShots(CBot* pBot)
{
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	const CBotWeapon* pWeapon = pBot->m_pCurrentWeapon;
	if (pWeapon == nullptr || pWeapon->GetID() != VALVE_WEAPON_RPG || pBot->pev->deadflag != DEAD_NO || pWeapon->PrimaryAmmo() < 0)
	{
		s_rpgAmmo[index] = 0;
		return;
	}
	const int ammo = pWeapon->Clip() + pWeapon->PrimaryAmmo();
	if (ammo < s_rpgAmmo[index])
	{
		if (!s_loaded)
			Load();
		s_dirty = true;
		if (++s_rpgShots >= RPG_SHOTS)
		{
			const float range = s_rpgSelf > 0 ? std::min(RPG_MAX_RANGE, s_rpgRange + RPG_AWAY_STEP) :
				std::max(RPG_MIN_RANGE, s_rpgRange - RPG_BACK_STEP);
			if (range != s_rpgRange)
			{
				s_rpgRange = range;
				char text[80];
				snprintf(text, sizeof(text), "rpg range %.0f (own deaths in ten shots: %d)", s_rpgRange, s_rpgSelf);
				NavLog(text);
			}
			s_rpgShots = s_rpgSelf = 0;
		}
	}
	s_rpgAmmo[index] = ammo;
}

static void CountRpgDeath(CBot* pBot)
{
	const edict_t* pBy = pBot->pev->dmg_inflictor;
	if (pBy == nullptr || pBy->free || pBy->v.euser4 != pBot->m_pEdict || std::strncmp(STRING(pBy->v.classname), "rpg_", 4) != 0)
		return;
	if (!s_loaded)
		Load();
	s_rpgSelf++;
	s_dirty = true;
	char text[80];
	snprintf(text, sizeof(text), "rpg own death: %s", STRING(pBy->v.classname));
	NavLog(text);
}

void FightRpgGuard(CBot* pBot)
{
	CountRpgShots(pBot);
	if (pBot->m_pCurrentWeapon == nullptr || pBot->m_pCurrentWeapon->GetID() != VALVE_WEAPON_RPG)
		return;
	edict_t* pEnemy = pBot->m_pEnemy;
	if (!FightRpgBanned(pBot, pEnemy))
		return;
	pBot->pev->button &= ~(IN_ATTACK | IN_ATTACK2);
	if (pEnemy != nullptr)
	{
		const int id = pBot->m_Weapons.GetBestWeaponId(pBot, pEnemy);
		if (id > 0 && id != VALVE_WEAPON_RPG)
			pBot->SwitchWeapon(static_cast<byte>(id));
	}
}

const FightLevel& FightCurrent()
{
	return LEVEL[LevelIndex()];
}

float FightSeeDistance(const edict_t* pTarget)
{
	constexpr float ILLUM_BRIGHT = 80.0f;
	static bool s_illumWorks = false;
	const FightLevel& level = FightCurrent();
	const int illum = g_engfuncs.pfnGetEntityIllum != nullptr ? g_engfuncs.pfnGetEntityIllum(const_cast<edict_t*>(pTarget)) : 0;
	if (illum > 0)
		s_illumWorks = true;
	if (!s_illumWorks)
		return level.viewDist;
	const float lit = illum >= ILLUM_BRIGHT ? 1.0f : static_cast<float>(illum < 0 ? 0 : illum) / ILLUM_BRIGHT;
	return level.viewDist * (level.darkMin + (1.0f - level.darkMin) * lit);
}

Vector FightLead(CBot* pBot, const edict_t* pEnemy)
{
	float speed = 0;
	if (pBot->m_pCurrentWeapon != nullptr)
		switch (pBot->m_pCurrentWeapon->GetID())
		{
		case VALVE_WEAPON_CROSSBOW: speed = 2000.0f; break;
		case VALVE_WEAPON_SHOTGUN:
		case VALVE_WEAPON_RPG:
		case VALVE_WEAPON_HORNETGUN: speed = 1000.0f; break;
		default: break;
		}
	if (speed <= 0)
		return Vector(0, 0, 0);
	const float flight = std::min(1.5f, (pEnemy->v.origin - pBot->pev->origin).Length() / speed);
	Vector run = pEnemy->v.velocity;
	run.z = 0;
	const int index = ENTINDEX(pBot->m_pEdict);
	const float learned = index >= 1 && index <= 32 && s_move[index].active && s_move[index].lead >= 0 ?
		LEAD_MUL[s_move[index].lead] : 1.0f;
	return run * (flight * FightCurrent().lead * learned);
}

void FightFrame(CBot* pBot)
{
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	if (!s_loaded)
		Load();
	Move& w = s_move[index];
	entvars_t* pev = pBot->pev;
	const float now = gpGlobals->time;
	if (w.active && (now < w.start || now - w.seen > 0.5f))
		w.active = false;
	if (w.active)
		w.selfLast = Strength(*pev);

	Fight& e = s_fight[index];
	if (e.active)
	{
		if (e.foe == nullptr || e.foe->free || Strength(e.foe->v) <= 0)
		{
			if (e.fired)
				EndFight(e, 1.0f);
			else
				e = Fight();
		}
		else if (now < e.seen || now - e.seen > FIGHT_GONE)
			e = Fight();
	}

	edict_t* foe = pBot->m_pEnemy;
	bool bFight = FightMayShoot(pev, foe) && !foe->free && Strength(foe->v) > 0 && pev->deadflag == DEAD_NO && pev->health > 0 &&
		pev->movetype == MOVETYPE_WALK && pev->waterlevel < 2 && NavFree(pBot) && !NavExploring(pBot) &&
		!(pBot->m_pCurrentWeapon != nullptr && (pBot->m_pCurrentWeapon->GetID() == VALVE_WEAPON_CROWBAR ||
			pBot->m_pCurrentWeapon->GetID() == VALVE_WEAPON_LIGHTSABER));
	float distance = 0;
	if (bFight)
	{
		distance = (foe->v.origin - pev->origin).Length();
		TraceResult tr;
		UTIL_TraceLine(pev->origin + pev->view_ofs, foe->v.origin + foe->v.view_ofs, ignore_monsters, pBot->m_pEdict, &tr);
		bFight = distance < FIGHT_RANGE && (tr.flFraction >= 1.0f || tr.pHit == foe);
	}
	if (!bFight)
	{
		Finish(w);
		return;
	}

	if (w.active && (now >= w.end || w.foe != foe || w.level != LevelIndex()))
		Finish(w);
	bool bFirst = false;
	if (!w.active)
	{
		if (!(pev->flags & FL_ONGROUND))
			return;
		bFirst = true;
		w = Move();
		w.active = true;
		w.level = LevelIndex();
		w.range = distance < 350.0f ? 0 : distance < 800.0f ? 1 : 2;
		w.bot = index;
		w.move = Pick(pBot, w.level, w.range);
		const int weapon = pBot->m_pCurrentWeapon != nullptr ? pBot->m_pCurrentWeapon->GetID() : -1;
		w.weapon = weapon;
		w.lead = Projectile(weapon) ? ChooseLead(weapon) : -1;
		w.zig = RANDOM_LONG(0, 1);
		float length = LEVEL[w.level].period * RANDOM_FLOAT(0.7f, 1.3f);
		if (w.move == MOVE_DUCK || w.move == MOVE_JUMP || w.move == MOVE_ZIGZAG)
			length = std::max(length, 0.8f);
		w.start = now;
		w.end = now + length;
		w.foe = foe;
		w.foeStart = w.foeLast = Strength(foe->v);
		w.selfStart = Strength(*pev);
	}
	w.seen = now;
	if (!e.active || e.foe != foe)
	{
		e = Fight();
		e.active = true;
		e.foe = foe;
	}
	e.seen = now;
	const int inHand = pBot->m_pCurrentWeapon != nullptr ? pBot->m_pCurrentWeapon->GetID() : -1;
	if (inHand != w.weapon)
	{
		w.weapon = -1;
		w.lead = -1;
	}
	w.foeLast = std::min(w.foeLast, Strength(foe->v));
	w.selfLast = Strength(*pev);
	if (pev->button & (IN_ATTACK | IN_ATTACK2))
		w.fired = e.fired = true;

	if (!(pBot->m_iCurrentWaypointFlags & W_FL_CROUCH))
		pev->button &= ~IN_DUCK;
	if (w.move == MOVE_DUCK)
		pev->button |= IN_DUCK;
	if (w.move == MOVE_JUMP && bFirst)
		pev->button |= IN_JUMP;

	float side = w.move == MOVE_LEFT ? -1.0f : w.move == MOVE_RIGHT ? 1.0f : 0.0f;
	if (w.move == MOVE_ZIGZAG)
		side = ((static_cast<int>((now - w.start) / 0.35f) + w.zig) & 1) ? 1.0f : -1.0f;
	if ((w.move == MOVE_BACK || w.move == MOVE_CLOSE) && (pev->flags & FL_ONGROUND))
	{
		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
		const float dir = w.move == MOVE_BACK ? -1.0f : 1.0f;
		if (Safe(pBot, gpGlobals->v_forward * dir, 64.0f))
			pBot->m_fMoveSpeed = dir * pBot->m_fMaxSpeed;
	}
	if (side != 0 && (pev->flags & FL_ONGROUND))
	{
		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
		Vector way = gpGlobals->v_forward * pBot->m_fMoveSpeed + gpGlobals->v_right * (side * pBot->m_fMaxSpeed);
		way.z = 0;
		if (!Safe(pBot, way.Normalize(), 48.0f))
			side = 0;
	}
	pBot->m_fStrafeSpeed = side * pBot->m_fMaxSpeed;
}

void FightSwordChase(CBot* pBot)
{
	entvars_t* pev = pBot->pev;
	edict_t* foe = pBot->m_pEnemy;
	if (pBot->m_pCurrentWeapon == nullptr || pBot->m_pCurrentWeapon->GetID() != VALVE_WEAPON_LIGHTSABER || foe == nullptr || foe->free)
		return;
	if (!RcrWeaponAllowed(VALVE_WEAPON_LIGHTSABER) || CVAR_GET_FLOAT("rcbot_shoot") == 0 ||
		!FightMayShoot(pev, foe) || Strength(foe->v) <= 0 || pev->deadflag != DEAD_NO || pev->health <= 0)
		return;

	Vector flat = foe->v.origin - pev->origin;
	if (flat.Length2D() > 900.0f || !pBot->FVisible(foe))
		return;
	if (flat.Length() <= 90.0f)
		pev->button |= IN_ATTACK;

	if (pev->movetype != MOVETYPE_WALK || pev->waterlevel >= 2 || !NavMayChase(pBot))
		return;

	const float height = flat.z;
	flat.z = 0;
	const float distance = flat.Length();
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	const float now = gpGlobals->time;
	static Vector s_where[33];
	static float s_when[33];
	if (distance <= 52.0f && std::fabs(height) <= 24.0f)
	{
		pBot->m_fMoveSpeed = pBot->m_fStrafeSpeed = 0;
		s_when[index] = now;
		return;
	}
	const Vector dir = flat.Normalize();
	if (!(pev->flags & FL_ONGROUND))
		return;
	bool bJump = height > 24.0f && distance < 120.0f;
	if (now - s_when[index] > 0.5f || now < s_when[index])
	{
		if (s_when[index] != 0 && now >= s_when[index] && (pev->origin - s_where[index]).Length() < 12.0f)
			bJump = true;
		s_where[index] = pev->origin;
		s_when[index] = now;
	}
	if (!NavSafeWay(pBot, dir, 48.0f) && !bJump)
		return;
	UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
	pBot->m_fMoveSpeed = DotProduct(dir, gpGlobals->v_forward) * pBot->m_fMaxSpeed;
	pBot->m_fStrafeSpeed = DotProduct(dir, gpGlobals->v_right) * pBot->m_fMaxSpeed;
	if (bJump)
		pev->button |= IN_JUMP;
}

void FightDied(CBot* pBot)
{
	CountRpgDeath(pBot);
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	if (!s_move[index].active)
	{
		if (s_fight[index].active)
			EndFight(s_fight[index], -1.0f);
		return;
	}
	s_move[index].selfLast = 0;
	Finish(s_move[index]);
	if (s_fight[index].active)
		EndFight(s_fight[index], -1.0f);
}

void FightServerFrame()
{
	const float now = gpGlobals->time;

	if (s_nextSave > now + 60.0f)
		s_nextSave = 0;
	if (s_dirty && s_nextSave < now)
	{
		s_nextSave = now + 60.0f;
		FightFlush();
	}
}

namespace
{
	void WriteLearned(std::FILE* f)
	{
		std::fprintf(f, "# level(1-4) range(0 near, 1 middle, 2 far) move tries score(-1..1) | fights result(-1..1) | move, chance now\n");
		for (int level = 0; level < LEVELS; level++)
			for (int range = 0; range < RANGES; range++)
			{
				float chance[MOVES];
				Chances(level, range, chance);
				for (int m = 0; m < MOVES; m++)
					if (LEVEL[level].moves[m] > 0)
						std::fprintf(f, "%d %d %d %d %.4f | %d %.4f | %s %.0f%%\n", level + 1, range, m, s_learned[level][range][m].n,
							s_learned[level][range][m].score, s_learned[level][range][m].nResult, s_learned[level][range][m].result,
							MOVE_NAME[m], chance[m] * 100.0f);
			}
		std::fprintf(f, "# lead: weapon, lead (0.5 0.75 1 1.25 1.5 of the level), tries, damage in a move (50 = 1)\n");
		for (int w = 0; w < WEAPONS; w++)
			for (int i = 0; i < LEADS; i++)
				if (s_lead[w][i].n > 0)
					std::fprintf(f, "lead %d %d %d %.4f\n", w, i, s_lead[w][i].n, s_lead[w][i].score);
		std::fprintf(f, "# weapon: weapon, range(0 near, 1 middle, 2 far), tries, damage per second of shooting (40 = 1)\n");
		for (int w = 0; w < WEAPONS; w++)
			for (int r = 0; r < RANGES; r++)
				if (s_weapon[w][r].n > 0)
					std::fprintf(f, "weapon %d %d %d %.4f\n", w, r, s_weapon[w][r].n, s_weapon[w][r].score);
		std::fprintf(f, "# rpg: closest range to the enemy, shots and own deaths in the current ten\n");
		std::fprintf(f, "rpg %.0f %d %d\n", s_rpgRange, s_rpgShots, s_rpgSelf);
	}

	void Snapshot()
	{
		static std::time_t s_last = 0;
		const std::time_t now = std::time(nullptr);
		if (now - s_last < 3600)
			return;
		char file[] = "fight_history.log";
		char name[512];
		UTIL_BuildFileName(name, file);
		std::FILE* f = std::fopen(name, "a");
		if (f == nullptr)
			return;
		char when[32] = "?";
		std::strftime(when, sizeof(when), "%Y-%m-%d %H:%M UTC", std::gmtime(&now));
		std::fprintf(f, "== %s, rcbot_difficulty %d\n", when, LevelIndex() + 1);
		WriteLearned(f);
		const bool bWritten = std::ferror(f) == 0;
		if (std::fclose(f) == 0 && bWritten)
			s_last = now;
	}
}

void FightFlush()
{
	if (!s_loaded || !s_dirty)
		return;
	char name[512], temp[520];
	FileName(name);
	snprintf(temp, sizeof(temp), "%s.tmp", name);
	std::FILE* f = std::fopen(temp, "w");
	if (f == nullptr)
		return;
	WriteLearned(f);
	const bool bWritten = std::ferror(f) == 0;
	if (std::fclose(f) == 0 && bWritten && std::rename(temp, name) == 0)
	{
		s_dirty = false;
		Snapshot();
	}
}
