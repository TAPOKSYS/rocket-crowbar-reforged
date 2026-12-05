// hlrefactor: difficulty levels of the bots, their moves in a fight and what they learn.
//
// The level is the cvar rcbot_difficulty (1..4, 2 by default); it is chosen in the
// "Game Difficulty" window (rcr/difficulty). In a fight the bot makes short moves
// (stand, step left or right, duck, jump). After a move with shooting it compares the
// damage dealt with the damage taken: what pays off it picks more often. Each level
// learns on its own and only among its own moves, so an easy bot never gets to jump.
// What is learned stays in rcbot/fight_learn.txt.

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
	// the first five keep their numbers: older fight_learn.txt files stay valid
	enum { MOVE_STAND, MOVE_LEFT, MOVE_RIGHT, MOVE_DUCK, MOVE_JUMP, MOVE_BACK, MOVE_CLOSE, MOVE_ZIGZAG, MOVES };
	constexpr int LEVELS = 4, RANGES = 3;
	const char* const MOVE_NAME[MOVES] = { "stand", "left", "right", "duck", "jump", "back", "close", "zigzag" };

	const FightLevel LEVEL[LEVELS] = {
		// skill time turn  lead viewCos velErr period  stand left   right  duck   jump   back   close  zigzag
		{ 0.10f, 1.4f, 0.25f, 0.0f, 0.766f, true,  1.0f, { 1.00f, 0,     0,     0,     0,     0,     0,     0 } },     // easy, 80 deg
		{ 0.20f, 1.0f, 0.50f, 0.4f, 0.707f, false, 1.2f, { 0.28f, 0.30f, 0.30f, 0,     0,     0.06f, 0.06f, 0 } },     // medium, 90
		{ 0.50f, 0.7f, 0.65f, 0.7f, 0.574f, false, 0.7f, { 0.16f, 0.28f, 0.28f, 0.06f, 0.04f, 0.05f, 0.05f, 0.08f } }, // hard, 110
		{ 0.75f, 0.4f, 0.80f, 1.0f, 0.423f, false, 0.5f, { 0.05f, 0.26f, 0.26f, 0.10f, 0.10f, 0.05f, 0.05f, 0.13f } }, // hardcore, 130
	};

	constexpr float FIGHT_RANGE = 1500.0f;
	// no RPG with the enemy closer than this. It is learned: after every RPG_SHOTS shots of
	// all bots, if any of them has died from his own RPG meanwhile, they keep further away,
	// otherwise they come a little closer again. Back is the smaller step, so that the range
	// settles where own deaths are rare (at about 3 tens of 10 with a death)
	constexpr float RPG_START_RANGE = 600.0f, RPG_AWAY_STEP = 25.0f, RPG_BACK_STEP = 10.0f;
	constexpr float RPG_MIN_RANGE = 300.0f, RPG_MAX_RANGE = 1000.0f;
	constexpr int RPG_SHOTS = 10;
	float s_rpgRange = RPG_START_RANGE;
	int s_rpgShots = 0, s_rpgSelf = 0; // in the current ten
	int s_rpgAmmo[33];                 // of every bot with the RPG in hand, 0 otherwise
	constexpr float SCORE_DAMAGE = 50.0f;    // damage that makes a full point of score
	constexpr float LEARN_POWER = 1.5f;      // how sharply a better score raises the chance
	constexpr float FACTOR_MIN = 0.35f, FACTOR_MAX = 3.0f; // the level stays the level
	constexpr int TRIED_ENOUGH = 5;

	cvar_t s_cvar = { "rcbot_difficulty", "2", FCVAR_SERVER };
	cvar_t s_attack = { "rcbot_attack", "1", FCVAR_SERVER }; // 0 = they only hit back

	// what a move earned in its own short window (score: damage dealt minus taken) and what
	// it led to in the whole fight (result: +1 the foe fell after it, -1 the bot fell)
	struct Learned
	{
		int n = 0;
		float score = 0;
		int nResult = 0;
		float result = 0;
	};
	Learned s_learned[LEVELS][RANGES][MOVES];
	constexpr float RESULT_WEIGHT = 1.0f; // the end of the fight counts as much as the damage
	constexpr float FIGHT_GONE = 4.0f;    // seconds without the foe in sight: the fight is over, nothing counts
	constexpr int FIGHT_MOVES = 24;       // moves of one fight that are remembered
	bool s_loaded = false, s_dirty = false;
	float s_nextSave = 0;

	// aiming ahead (projectile weapons): the bot tries several leads and keeps what hits
	constexpr int WEAPONS = 64, LEADS = 5;
	const float LEAD_MUL[LEADS] = { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f };
	struct Aim
	{
		int n = 0;
		float score = 0; // damage in a move window, 50 = 1
	};
	Aim s_lead[WEAPONS][LEADS];

	// what a weapon does at a range: damage per second of shooting, 40 = 1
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

	// one fight of a bot with one foe: the moves that counted, to be given the end of it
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

	// the worth of a move: its own window and the end of the fights it was in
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
			chance /= sum; // every level has at least one move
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
			// "level range move tries score" and, since the fights count, "... | nResult result" after the bar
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
		// without a shot of his and without a hit on him the move has shown nothing
		if (!w.fired && taken <= 0)
			return;
		const float reward = std::max(-1.0f, std::min(1.0f, ((w.fired ? dealt : 0.0f) - taken) / SCORE_DAMAGE));
		Learned& l = s_learned[w.level][w.range][w.move];
		l.n++;
		// about the last thousand count, one by one it is mostly chance; the newest still
		// count for at least 0.1%, so that he can change his mind
		l.score += std::max(0.001f, 1.0f / l.n) * (reward - l.score);
		s_dirty = true;

		// the move goes into the list of its fight, which is given its end later
		Fight& e = s_fight[w.bot];
		if (e.active && e.n < FIGHT_MOVES)
		{
			e.used[e.n].level = static_cast<unsigned char>(w.level);
			e.used[e.n].range = static_cast<unsigned char>(w.range);
			e.used[e.n].move = static_cast<unsigned char>(w.move);
			e.n++;
		}

		// the same window teaches the weapon in hand and, for what flies, the lead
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

	// the fight is over: a kill or his own death goes back to every move of it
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
		// the foe gone or dead is seen on the edict, otherwise what was seen last counts
		const float foeNow = w.foe->free ? w.foeLast : Strength(w.foe->v);
		Score(w, std::min(foeNow, w.foeLast), w.selfLast);
	}

	// no wall, pit, beam or hurt this way for so far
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
		// no backing away from a far foe, no coming closer to a near one; and not into a wall or a pit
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
		(*g_engfuncs.pfnTraceHull)(pBot->pev->origin, up, 1 /*ignore monsters*/, 1 /*human hull*/, pBot->m_pEdict, &tr);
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
			weapon == VALVE_WEAPON_HORNETGUN; // the same that FightLead leads
	}

	// which lead to try with this weapon: what hit more is taken more often, all are tried a little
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
				chance[i] *= 1.5f; // the lead of the level is the favourite until the others show better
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

// how much better or worse than the priority in the weapon table a weapon has done at this range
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
	mean /= known; // known >= 1: this weapon itself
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

bool RcrAllied(edict_t* pOne, edict_t* pOther); // host.cpp

// the one who has hurt him, and with free fire any player; nothing else
bool FightMayShoot(entvars_t* pev, const edict_t* pEnemy)
{
	if (pEnemy != nullptr && RcrAllied(ENT(pev), const_cast<edict_t*>(pEnemy)))
		return false;
	return pEnemy != nullptr && (pEnemy == NavFoe(pev) || (FightFreeFire() && (pEnemy->v.flags & FL_CLIENT)));
}

// the sky right above him: anything else over his head is indoors
bool FightUnderSky(const edict_t* pEdict)
{
	const Vector from = pEdict->v.origin + pEdict->v.view_ofs;
	TraceResult tr;
	UTIL_TraceLine(from, from + Vector(0, 0, 8192), ignore_monsters, const_cast<edict_t*>(pEdict), &tr);
	return POINT_CONTENTS(tr.vecEndPos + Vector(0, 0, 1)) == CONTENTS_SKY;
}

bool FightRpgBanned(CBot* pBot, const edict_t* pEnemy)
{
	if (!FightUnderSky(pBot->m_pEdict))
		return true;
	return pEnemy != nullptr && ((pEnemy->v.origin - pBot->pev->origin).Length() < s_rpgRange || !FightUnderSky(pEnemy));
}

// a shot is seen on the ammo getting less while the RPG stays in hand
static void CountRpgShots(CBot* pBot)
{
	const int index = ENTINDEX(pBot->m_pEdict);
	if (index < 1 || index > 32)
		return;
	const CBotWeapon* pWeapon = pBot->m_pCurrentWeapon;
	if (pWeapon == nullptr || pWeapon->GetID() != VALVE_WEAPON_RPG || pBot->pev->deadflag != DEAD_NO || pWeapon->PrimaryAmmo() < 0)
	{
		s_rpgAmmo[index] = 0; // nothing to compare with: ammo never gets below it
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

// his own mine, shot or rocket has dealt the last damage (their euser4 is the thrower)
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

// before his move goes to the engine: both RPG buttons off, and another weapon for the fight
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

// aiming ahead: only what flies for a while, a bullet or a beam hits at once
Vector FightLead(CBot* pBot, const edict_t* pEnemy)
{
	float speed = 0;
	if (pBot->m_pCurrentWeapon != nullptr)
		switch (pBot->m_pCurrentWeapon->GetID())
		{
		case VALVE_WEAPON_CROSSBOW: speed = 2000.0f; break;
		case VALVE_WEAPON_SHOTGUN: // it throws scientists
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

// after NavFrame: only his keys and his sideways step, and only while navigation leaves him free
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
		w.active = false; // a new map or a long gap
	if (w.active)
		w.selfLast = Strength(*pev); // with the hit of this very frame

	// the fight of this bot: ends with the foe falling (+1) or with his own death (FightDied, -1)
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
			e = Fight(); // out of sight for long, or a new map: no end to give
	}

	edict_t* foe = pBot->m_pEnemy;
	bool bFight = FightMayShoot(pev, foe) && !foe->free && Strength(foe->v) > 0 && pev->deadflag == DEAD_NO && pev->health > 0 &&
		pev->movetype == MOVETYPE_WALK && pev->waterlevel < 2 && NavFree(pBot) &&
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
		e = Fight(); // another foe: the old fight has no end to give
		e.active = true;
		e.foe = foe;
	}
	e.seen = now;
	const int inHand = pBot->m_pCurrentWeapon != nullptr ? pBot->m_pCurrentWeapon->GetID() : -1;
	if (inHand != w.weapon)
	{
		w.weapon = -1; // changed in the middle of the move: nothing is learned about the weapon
		w.lead = -1;
	}
	w.foeLast = std::min(w.foeLast, Strength(foe->v));
	w.selfLast = Strength(*pev);
	if (pev->button & (IN_ATTACK | IN_ATTACK2))
		w.fired = e.fired = true;

	// ducking: his own only, except where the way itself is a crawl
	if (!(pBot->m_iCurrentWaypointFlags & W_FL_CROUCH))
		pev->button &= ~IN_DUCK;
	if (w.move == MOVE_DUCK)
		pev->button |= IN_DUCK;
	if (w.move == MOVE_JUMP && bFirst)
		pev->button |= IN_JUMP;

	float side = w.move == MOVE_LEFT ? -1.0f : w.move == MOVE_RIGHT ? 1.0f : 0.0f;
	if (w.move == MOVE_ZIGZAG) // the side changes every third of a second
		side = ((static_cast<int>((now - w.start) / 0.35f) + w.zig) & 1) ? 1.0f : -1.0f;
	if ((w.move == MOVE_BACK || w.move == MOVE_CLOSE) && (pev->flags & FL_ONGROUND))
	{
		// checked every frame: a step back or on toward the foe only where the way is safe
		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
		const float dir = w.move == MOVE_BACK ? -1.0f : 1.0f;
		if (Safe(pBot, gpGlobals->v_forward * dir, 64.0f))
			pBot->m_fMoveSpeed = dir * pBot->m_fMaxSpeed;
	}
	if (side != 0 && (pev->flags & FL_ONGROUND))
	{
		// checked every frame, together with the way forward or back
		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
		Vector way = gpGlobals->v_forward * pBot->m_fMoveSpeed + gpGlobals->v_right * (side * pBot->m_fMaxSpeed);
		way.z = 0;
		if (!Safe(pBot, way.Normalize(), 48.0f))
			side = 0;
	}
	pBot->m_fStrafeSpeed = side * pBot->m_fMaxSpeed;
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

// once a frame, with bots or without
void FightServerFrame()
{
	const float now = gpGlobals->time;

	if (s_nextSave > now + 60.0f)
		s_nextSave = 0; // new map, the clock restarted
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

	// once an hour the same table is added to fight_history.log, to see whether what is
	// learned holds or only jumps about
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

// lines "level range move tries score chance%"; what is after the score is only to read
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
