// hlrefactor: the bots' own waypoints and a little extra attention to the PowerUp carrier.
//
// Points come from humans walking (without jumps and ducking) and from the bots exploring.
// <map>.rcw holds the points and the links of the humans, <map>.rcb what is the bots' own:
// their points and links, their jumps and ladders, the links they could not get through
// and the links a human has confirmed (the bots can't block them). In memory it is one
// graph. A new point goes only where there is none around, from a bot into the .rcb.
// Besides that the mod itself puts points on the weapons, ammo and health of the map and
// on its lifts (a platform door called by a button), which the bots ride. A ladder nobody
// has shown they try from below; once up, there is a way both directions. Where walking
// stops they try a jump with a duck: landing elsewhere without losing health makes a way
// one direction. Out of deep water they climb the nearest ladder. On a map with an air
// strike (crossfire) the strike button and then the bunker come before everything.

#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "bot_const.h"
#include "bot.h"
#include "waypoint.h"
#include "navbot.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>

extern CBotGlobals gBotGlobals;
// dlls/weapons/projectile_tripmine.cpp
extern "C" int Rl_TripBeams(float (*pOut)[7], int iMax);
extern "C" int Rl_TripAmmo(edict_t* pEdict);
extern "C" void Rl_TripCount(const edict_t* pOwner, int* piOwn, int* piAll);
bool RcrDoorEnds(edict_t* pDoor, float* pClosed, float* pOpen); // dlls/systems/doors.cpp
bool RcrButtonReady(edict_t* pButton); // dlls/systems/buttons.cpp
extern WAYPOINTS waypoints;
extern int num_waypoints;
extern PATH* paths[MAX_WAYPOINTS];
extern CWaypointLocations WaypointLocations;
extern CWaypointVisibilityTable WaypointVisibility;

namespace
{
	bool s_botPoint[MAX_WAYPOINTS];
	std::set<std::pair<int, int>> s_botLinks;   // links between two human points walked by a bot
	std::set<std::pair<int, int>> s_blocked;    // links the bots could not get through
	std::set<std::pair<int, int>> s_confirmed;  // walked straight by a human: never blocked
	std::set<std::pair<int, int>> s_ladderWays; // links a human has made on a ladder, one way each
	std::vector<edict_t*> s_ladders;            // func_ladder of the map
	std::set<std::pair<int, int>> s_jumpWays;   // links the bots go by a jump with a duck, one way
	std::map<std::string, std::set<std::string>> s_jumpFails; // place and direction -> the bots that failed
	int s_jumps = 0, s_jumpsLearned = 0, s_jumpTries = 0;
	bool s_laddersFound = false;
	std::map<int, std::set<std::string>> s_learnFails; // ladder -> the bots that could not get up it
	int s_learned = 0;
	std::map<std::pair<int, int>, std::set<std::string>> s_fails; // the bots stuck on a link
	std::map<std::pair<int, int>, bool> s_fenced; // level links already checked with the player's box
	bool s_loaded = false;                      // the .rcb of this map has been read
	bool s_dirty = false;
	float s_nextSave = 0, s_nextLog = 0;
	int s_newPoints = 0, s_newLinks = 0, s_walks = 0, s_walksDone = 0, s_stuck = 0;
	int s_itemGoals = 0, s_itemRuns = 0;

	constexpr size_t BOTS_TO_BLOCK = 4; // different bots

	enum { NAV_IDLE, NAV_DIRECT, NAV_COMBAT, NAV_LIFT, NAV_CLIMB, NAV_SWIM, NAV_LEARN, NAV_JUMP, NAV_RUNON };
	enum { JUMP_APPROACH, JUMP_RUN, JUMP_AIR, JUMP_LANDED, JUMP_PROVE };
	enum { STRIKE_NONE, STRIKE_READY, STRIKE_ON };

	// a platform door moving up, called by a button
	struct Lift
	{
		edict_t* door;
		edict_t* button;
		Vector bottom, top; // where a player stands on it
		int pBottom, pTop;
	};
	std::vector<Lift> s_lifts;
	constexpr float LIFT_REST = 60.0f; // after a ride, so that a bot does not ride round and round
	bool s_liftsFound = false;
	float s_nextAuto = 0;
	constexpr int MAX_TRAIL = 32;

	struct NavState
	{
		float dropFrom = 0, dropUntil = 0; // jumping down from a box or a ledge
		bool bDropJumped = false;
		Vector dropDir;
		float stillSince = 0, stillSeen = 0; // idle and not moving: off he goes to look around
		float heldFrame = -1;       // the frame navigation moved him outside any mode
		int tripPhase = 0;          // planting a tripmine: 1 draw and aim, 2 press, 3 back off
		float tripUntil = 0, nextTrip = 0, beamSince = 0, backUntil = 0, beamLog = 0;
		Vector tripAt;              // the spot on the wall
		float tripYaw = 0;          // the way he was running
		float nextBounce = 0, bounceLog = 0, bounceUntil = 0, bounceOn = 0;
		Vector bounceDir;           // forward, from the trampoline
		int hopPhase = 0;           // over a beam: 1 back for a run-up, 2 run, 3 in the air
		float hopTime = 0, noHopUntil = 0;
		Vector hopDir;
		int tripButton = 0, tripBefore = 0;
		Vector backDir;
		float climbedTime = 0;      // when he last got up a ladder
		Vector climbedAt;           // and where he got off it
		Vector runDir;              // the way he runs on after it
		bool bStepIn = false;       // first a few steps from the ladder's lip
		Vector landing, provePos;   // a new jump is proved by the run after it
		float provedPath = 0;
		bool bInBunker = false;     // arrived: now he runs about inside
		Vector roam;
		float roamUntil = 0;
		int newLadder = -1;         // a new ladder waits for the run at its top
		Vector newFoot;
		bool bFalling = false;      // for the log: off the ground since fallFrom
		bool bFloorSeen = false, bFallEnemy = false, bFallJump = false;
		Vector fallFrom;
		float fallHealth = 0;
		int fallMode = 0, fallJumpA = -1, fallPrev = -1, fallTo = -1;
		int mode = NAV_IDLE;
		Vector target;
		float deadline = 0, progressTime = 0, bestDist = 0, airSince = 0, lastFrame = 0;
		float nextSearch = 0, nextWalk = 0, calmAfter = 0, lastHealth = 0, lastGroundZ = 0;

		// the run being recorded: it starts at point `node`, trail is where he went since
		int node = -1;
		Vector nodeOrigin, lastPos, trail[MAX_TRAIL];
		int trailCount = 0;
		float offGround = 0;
		float airHealth = 0;                    // health when he left the ground
		Vector ground;                          // where a human last stood, if he left it walking
		bool bGround = false;
		int ride = -1;                          // the lift he has just stood on
		bool bRideTop = false;                  // he has stood on it at the top

		int lift = -1;                          // NAV_LIFT: the lift he is riding
		float nextPress = 0, nextCombat = 0;
		float pressTime = 0, liftRest = 0;      // when he pressed; till when he keeps off the lifts
		float underLog = 0;

		std::map<int, float> taken;             // item (entity index) -> when he went for it
		// a human on a ladder: where he got on
		bool bClimbing = false, bClimbFrom = false;
		Vector climbFrom;
		// a bot: the ladder and the link he is climbing, or the ladder he swims to
		int ladder = -1, climbA = -1, climbB = -1, badLadder = -1;
		bool bWasOn = false, bLined = false;    // lined up in front of the ladder
		int exitTry = 0;                        // at the top: the human's way, ahead, right, left
		float exitTime = 0;
		float ladderRest = 0, badTill = 0, bestZ = 0, zTime = 0;
		std::map<int, float> tried;             // ladder nobody has shown -> when he tried it
		// a bot jumping: the link he goes by (-1: he is trying out a new jump)
		int jumpA = -1, jumpB = -1, jumpPhase = JUMP_APPROACH;
		// the strike: what he is running for now, and the point of the bunker he goes to
		int rush = STRIKE_NONE, shelter = -1;
		float nextRush = 0;
		bool bAirborne = false;
		Vector jumpFrom, jumpDir;
		float jumpHealth = 0, jumpTime = 0, nextJump = 0;
		std::string jumpKey;
		std::map<std::string, float> jumped;    // new jump -> when he tried it
		int button = -1;                        // the button he is walking to (entity index)
		std::map<int, float> pressed;           // button -> when he went for it

		int want = -1;                          // the item he is after now
		float wantSince = 0, nearSince = 0;
		Vector anchor;                          // to notice a bot treading on one spot
		float anchorTime = 0;
	};

	NavState s_state[33];

	// items the bots keep failing to get, shared by all of them
	struct ItemState
	{
		int fails = 0;
		float bannedUntil = 0;
	};
	std::map<int, ItemState> s_items;

	constexpr int ITEM_FAILS = 3, ITEM_CHASERS = 2;
	constexpr float ITEM_BAN = 300.0f, WANT_TIME = 20.0f, NEAR_TIME = 6.0f, STAND_TIME = 5.0f;
	int s_banned = 0, s_stood = 0;
	int s_combatRuns = 0, s_rides = 0, s_presses = 0, s_climbs = 0;
	constexpr float BUTTON_REST = 60.0f;     // the same button, the same bot
	constexpr float BUTTON_WEIGHT = 1.2f;    // a button counts for 20% more than an item
	constexpr float ITEM_RANGE = 300.0f;
	constexpr float LEARN_RANGE = 300.0f, LEARN_REST = 180.0f; // the same ladder, the same bot
	constexpr float JUMP_REST = 180.0f;      // the same new jump, the same bot
	constexpr float JUMP_HIGH = 62.0f;       // what a jump with a duck gets him on to
	constexpr float JUMP_DEEP = 400.0f;      // no new jumps into anything deeper

	// the air strike of crossfire: its button is a touch trigger behind a little door
	int s_strike = STRIKE_NONE;
	float s_strikeLook = 0, s_strikeStart = 0;
	bool s_strikeCounted = false;
	int s_strikeSeen = 0;
	// what the strike of this map is made of: read from the map itself, a file may say otherwise
	struct StrikeInfo
	{
		std::string manager, danger;   // the multi_manager that runs it and the trigger_hurt it turns on
		float fall = 0, radius = 900;  // seconds from the siren to the strike; the shelter is this near
		Vector shelter;                // ... to this spot (the button, if bHasShelter is false)
		bool bHasShelter = false;
	};
	StrikeInfo s_info;
	edict_t* s_strikeButton = nullptr;
	int s_buttonPoint = -1;
	std::vector<int> s_shelters;             // points where the strike can't get him

	NavState& StateOf(const CBot* pBot)
	{
		const int i = ENTINDEX(pBot->m_pEdict);
		return s_state[i > 0 && i < 33 ? i : 0];
	}

	bool Usable(const int i)
	{
		if (i < 0 || i >= num_waypoints)
			return false;
		const int f = waypoints[i].flags;
		return !(f & (W_FL_DELETED | W_FL_AIMING | W_FL_UNREACHABLE | W_FL_LADDER | W_FL_CROUCH |
			W_FL_FLY | W_FL_TELEPORT | W_FL_LIFT | W_FL_WAIT_FOR_LIFT | W_FL_JUMP | W_FL_OPENS_LATER));
	}

	bool HasWay(const int a)
	{
		for (const PATH* p = paths[a]; p != nullptr; p = p->next)
			for (const short i : p->index)
				if (i >= 0)
					return true;
		return false;
	}

	bool Linked(const int a, const int b)
	{
		for (const PATH* p = paths[a]; p != nullptr; p = p->next)
			for (const short i : p->index)
				if (i == b)
					return true;
		return false;
	}

	void Link(const int a, const int b)
	{
		if (a != b && !Linked(a, b))
		{
			WaypointAddPath(static_cast<short>(a), static_cast<short>(b));
			gBotGlobals.m_bWaypointsHavePaths = true;
		}
	}

	int PointNear(const Vector& v, const float range)
	{
		int best = -1;
		float bestDist = range;
		for (int i = 0; i < num_waypoints; i++)
		{
			if (waypoints[i].flags & (W_FL_DELETED | W_FL_AIMING))
				continue;
			const float d = (waypoints[i].origin - v).Length();
			if (d <= bestDist)
			{
				best = i;
				bestDist = d;
			}
		}
		return best;
	}

	void SetVisibility(const int index)
	{
		TraceResult tr;
		for (int i = 0; i < num_waypoints; i++)
		{
			UTIL_TraceLine(waypoints[index].origin, waypoints[i].origin, ignore_monsters, ignore_glass, nullptr, &tr);
			const bool bVisible = i == index || tr.flFraction >= 1.0f;
			WaypointVisibility.SetVisibilityFromTo(index, i, bVisible);
			WaypointVisibility.SetVisibilityFromTo(i, index, bVisible);
		}
	}

	// no slot is left: from now on the map only gets links between the points it has
	bool PointsFull()
	{
		if (num_waypoints < MAX_WAYPOINTS)
			return false;
		for (int i = 0; i < num_waypoints; i++)
			if (waypoints[i].flags & W_FL_DELETED)
				return false;
		return true;
	}

	// a point from the .rcb: no automatic links, a bot only gets what it has walked
	int AddBotPoint(const Vector& origin, const int flags)
	{
		int index = 0;
		while (index < num_waypoints && !(waypoints[index].flags & W_FL_DELETED))
			index++;
		if (index >= MAX_WAYPOINTS)
			return -1;

		NavOnPointAdded(index);
		waypoints[index].flags = flags;
		waypoints[index].origin = origin;
		s_botPoint[index] = true;
		if (index == num_waypoints)
			num_waypoints++;

		SetVisibility(index);
		WaypointLocations.AddWptLocation(index, origin);
		return index;
	}

	// a point of a human: the usual flags for items nearby, but no automatic links
	int AddHumanPoint(const Vector& origin, edict_t* pEdict)
	{
		if (PointsFull())
			return -1; // quietly: the game would tell the player "max waypoints already added"
		const bool bAutoPath = gBotGlobals.m_bAutoPathWaypoint;
		gBotGlobals.m_bAutoPathWaypoint = false;
		const int index = WaypointAddOrigin(origin, 0, pEdict, false, false, false);
		gBotGlobals.m_bAutoPathWaypoint = bAutoPath;
		if (index != -1)
		{
			SetVisibility(index);
			s_newPoints++;
			s_dirty = true;
		}
		return index;
	}

	// a fence, a rail or a wall between two spots on one level: a thin ray gets through,
	// the player's box does not. Stairs and slopes are not judged, doors open
	bool FenceBetween(const Vector& a, const Vector& b)
	{
		if (std::fabs(a.z - b.z) > 18.0f)
			return false;
		TraceResult tr;
		const Vector up(0, 0, 18);
		(*g_engfuncs.pfnTraceHull)(a + up, b + up, 1 /*ignore monsters*/, human_hull, nullptr, &tr);
		if (tr.fStartSolid || tr.flFraction >= 1.0f)
			return false;
		return tr.pHit == nullptr || std::strncmp(STRING(tr.pHit->v.classname), "func_door", 9) != 0;
	}

	void BotFileName(char* out)
	{
		char file[256];
		snprintf(file, sizeof(file), "waypoints/%s/%s.rcb", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
		UTIL_BuildFileName(out, file);
	}

	// can a player walk straight from a to b: no wall for his box, no drop, no high step
	bool CanWalkStraight(const Vector& a, const Vector& b, edict_t* pIgnore)
	{
		TraceResult tr;
		const Vector up(0, 0, 18);
		(*g_engfuncs.pfnTraceHull)(a + up, b + up, 1 /*ignore monsters*/, human_hull, pIgnore, &tr);
		if (tr.fStartSolid || tr.flFraction < 1.0f)
			return false;

		const Vector d = b - a;
		const int steps = static_cast<int>(d.Length2D() / 24.0f) + 1;
		float lastFloor = 0;
		for (int i = 0; i <= steps; i++)
		{
			const Vector p = a + d * (static_cast<float>(i) / steps);
			UTIL_TraceLine(p + up, p - Vector(0, 0, 100), ignore_monsters, pIgnore, &tr);
			if (tr.flFraction >= 1.0f)
				return false;
			const float floor = tr.vecEndPos.z;
			if (i > 0 && std::fabs(floor - lastFloor) > 24.0f)
				return false;
			const int contents = POINT_CONTENTS(tr.vecEndPos + Vector(0, 0, 1));
			if (contents == CONTENTS_LAVA || contents == CONTENTS_SLIME)
				return false;
			lastFloor = floor;
		}
		return true;
	}

	// the lift whose upper point this is
	int LiftTop(const int point)
	{
		for (size_t k = 0; k < s_lifts.size(); k++)
			if (s_lifts[k].pTop == point)
				return static_cast<int>(k);
		return -1;
	}

	// the upper point of a lift is reached by the lift only, the shaft below it is open
	bool ShaftWay(const int a, const int b)
	{
		const int k = LiftTop(b);
		return k != -1 && s_lifts[k].pBottom != a;
	}

	bool DoorAt(const edict_t* door, const bool bTop)
	{
		float closed[3], open[3];
		if (!RcrDoorEnds(const_cast<edict_t*>(door), closed, open))
			return false;
		const float* end = bTop ? open : closed;
		return (door->v.origin - Vector(end[0], end[1], end[2])).Length() < 2.0f;
	}

	void StartRun(NavState& s, const int node)
	{
		s.node = node;
		s.nodeOrigin = waypoints[node].origin;
		s.trailCount = 0;
	}

	// a human has walked this link: it is open and the bots can't block it
	void Confirm(const int a, const int b)
	{
		if (ShaftWay(a, b))
			return;
		const std::pair<int, int> link(a, b);
		Link(a, b);
		s_fails.erase(link);
		s_fenced[link] = false;
		const bool bWasBlocked = s_blocked.erase(link) != 0;
		const bool bWasBotLink = s_botLinks.erase(link) != 0; // from now on in the .rcw
		if (s_confirmed.insert(link).second || bWasBlocked || bWasBotLink)
			s_dirty = true;
	}

	// a player has run from the point s.node to the point `next`
	void Walked(NavState& s, const int next, const bool bHuman, const bool bStraight)
	{
		if (ShaftWay(s.node, next))
		{
			StartRun(s, next);
			return;
		}
		if (next != s.node)
		{
			const std::pair<int, int> link(s.node, next);
			s_fails.erase(link);
			s_fenced[link] = false; // he has run it
			if (s_blocked.erase(link))
				s_dirty = true;
			if (!Linked(s.node, next))
			{
				Link(s.node, next);
				if (!bHuman && !s_botPoint[s.node] && !s_botPoint[next])
					s_botLinks.insert(link);
				s_newLinks++;
				s_dirty = true;
			}
			// level ground can be run both ways, so a new place is not a dead end
			const std::pair<int, int> back(next, s.node);
			if (std::fabs(waypoints[next].origin.z - waypoints[s.node].origin.z) <= 18.0f &&
				!Linked(next, s.node) && !s_blocked.count(back) && !ShaftWay(next, s.node))
			{
				Link(next, s.node);
				if (!bHuman && !s_botPoint[s.node] && !s_botPoint[next])
					s_botLinks.insert(back);
				s_dirty = true;
			}
			if (bHuman && bStraight)
			{
				Confirm(s.node, next);
				if (std::fabs(waypoints[next].origin.z - waypoints[s.node].origin.z) <= 18.0f)
					Confirm(next, s.node);
			}
		}
		StartRun(s, next);
	}

	// a point to be passed by: close, on the same height, not behind a wall
	int PointHere(const Vector& pos, const float range, const int ignore, edict_t* pEdict)
	{
		int best = -1;
		float bestDist = range;
		for (int i = 0; i < num_waypoints; i++)
		{
			if (i == ignore || !Usable(i) || std::fabs(waypoints[i].origin.z - pos.z) > 30.0f)
				continue;
			const float d = (waypoints[i].origin - pos).Length2D();
			if (d > bestDist)
				continue;
			TraceResult tr;
			UTIL_TraceLine(pos, waypoints[i].origin, ignore_monsters, pEdict, &tr);
			if (tr.flFraction >= 1.0f)
			{
				best = i;
				bestDist = d;
			}
		}
		return best;
	}

	// how far the trail goes away from the straight line start - end
	float Bend(const NavState& s, const Vector& end)
	{
		const Vector line = end - s.nodeOrigin;
		const float length = line.Length2D();
		if (length < 1.0f)
			return 0;
		float worst = 0;
		for (int i = 0; i < s.trailCount; i++)
		{
			const Vector p = s.trail[i] - s.nodeOrigin;
			float t = (p.x * line.x + p.y * line.y) / (length * length);
			t = t < 0 ? 0 : t > 1 ? 1 : t;
			const float x = p.x - line.x * t, y = p.y - line.y * t;
			worst = std::max(worst, std::sqrt(x * x + y * y));
		}
		return worst;
	}

	// ground that carries the bot: a lift, a train, a moving door
	bool OnMover(const entvars_t* pev)
	{
		const edict_t* g = pev->groundentity;
		if (g == nullptr || ENTINDEX(const_cast<edict_t*>(g)) == 0)
			return false;
		const char* name = STRING(g->v.classname);
		return g->v.velocity.Length() > 1.0f || !std::strcmp(name, "func_plat") ||
			!std::strcmp(name, "func_platrot") || !std::strcmp(name, "func_train") ||
			!std::strcmp(name, "func_tracktrain");
	}

	// a new point of whoever walks here: a human's goes into the .rcw, a bot's into the .rcb
	int NewPoint(const Vector& origin, edict_t* pEdict, const bool bHuman)
	{
		if (bHuman)
			return AddHumanPoint(origin, pEdict);
		const int index = AddBotPoint(origin, 0);
		if (index != -1)
		{
			s_newPoints++;
			s_dirty = true;
		}
		return index;
	}

	// somebody has walked off an edge without a jump: the way down, one way only
	void WalkedDown(edict_t* pEdict, NavState& s, const Vector& landing, const bool bHuman)
	{
		int from = PointHere(s.ground, 48.0f, -1, pEdict);
		if (from == -1)
			from = NewPoint(s.ground, pEdict, bHuman);
		if (from == -1)
		{
			s.node = -1;
			return;
		}
		if (s.node != -1 && s.node != from)
			Walked(s, from, bHuman, Bend(s, waypoints[from].origin) <= 32.0f);
		else
			StartRun(s, from);
		int to = PointHere(landing, 48.0f, from, pEdict);
		if (to == -1)
			to = NewPoint(landing, pEdict, bHuman);
		if (to == -1)
			s.node = -1;
		else
			Walked(s, to, bHuman, true); // no way back: the heights differ
	}

	// follows a run: a link only joins what has really been run. A human also leaves
	// new points on the way, a bot only links the points there are
	void Log(const char* text); // below

	// a human has got off a ladder onto a floor: a way from where he got on, one way
	void WalkedLadder(edict_t* pEdict, NavState& s, const Vector& landing)
	{
		if (std::fabs(landing.z - s.climbFrom.z) <= 40.0f)
		{
			s.node = -1;
			return;
		}
		int from = PointHere(s.climbFrom, 40.0f, -1, pEdict);
		if (from == -1)
			from = AddHumanPoint(s.climbFrom, pEdict);
		if (from == -1)
		{
			s.node = -1;
			return;
		}
		if (s.node != -1 && s.node != from)
			Walked(s, from, true, Bend(s, waypoints[from].origin) <= 32.0f);
		else
			StartRun(s, from);
		int to = PointHere(landing, 40.0f, from, pEdict);
		if (to == -1)
			to = AddHumanPoint(landing, pEdict);
		if (to == -1)
		{
			s.node = -1;
			return;
		}
		Walked(s, to, true, true);
		if (s_ladderWays.insert(std::make_pair(from, to)).second)
		{
			s_dirty = true;
			char text[200];
			snprintf(text, sizeof(text), "ladder way: %.0f %.0f %.0f -> %.0f %.0f %.0f",
				waypoints[from].origin.x, waypoints[from].origin.y, waypoints[from].origin.z,
				waypoints[to].origin.x, waypoints[to].origin.y, waypoints[to].origin.z);
			Log(text);
		}
		const std::pair<int, int> back(to, from);
		if (!s_blocked.count(back) && s_ladderWays.insert(back).second)
		{
			Link(to, from);
			s_dirty = true;
		}
	}

	void Record(edict_t* pEdict, NavState& s, const bool bHuman)
	{
		entvars_t* pev = &pEdict->v;
		const Vector pos = pev->origin;
		const bool bJumped = (pos - s.lastPos).Length() > 100.0f; // teleport, respawn
		s.lastPos = pos;

		if (bJumped || pev->deadflag != DEAD_NO || pev->health <= 0)
			s.bClimbing = false;
		else if (bHuman && pev->movetype == MOVETYPE_FLY)
		{
			if (pev->button & (IN_JUMP | IN_DUCK))
				s.bClimbing = false;
			else if (!s.bClimbing)
			{
				s.bClimbing = true;
				s.bClimbFrom = s.bGround;
				s.climbFrom = s.ground;
			}
			if (!s.bClimbing || !s.bClimbFrom)
				s.node = -1;
			s.offGround = 0;
			s.ride = -1;
			return;
		}
		else if (s.bClimbing && (pev->flags & FL_ONGROUND))
		{
			s.bClimbing = false;
			if (s.bClimbFrom && !(pev->flags & FL_DUCKING) && !(pev->button & (IN_JUMP | IN_DUCK)) &&
				pev->waterlevel <= 1)
				WalkedLadder(pEdict, s, pos);
			else
				s.node = -1;
			s.offGround = 0;
			s.ground = pos;
			s.bGround = true;
			return;
		}

		// on a lift that stands still the run goes through the lift's point, so a human's
		// way from a lift is joined to it
		const bool bOntoFromAbove = bHuman && s.offGround != 0 && s.bGround && s.ground.z - pos.z > 40.0f;
		if (!bJumped && !bOntoFromAbove && (pev->flags & FL_ONGROUND) && !(pev->flags & FL_DUCKING) &&
			!(pev->button & (IN_JUMP | IN_DUCK)))
			for (int k = 0; k < static_cast<int>(s_lifts.size()); k++)
			{
				const Lift& l = s_lifts[k];
				if (pev->groundentity != l.door)
					continue;
				if (s.ride != k)
					s.bRideTop = false;
				s.ride = k;
				if (l.door->v.velocity.Length() > 1.0f)
					break; // on the way, the run is broken below
				s.offGround = 0;
				const bool bBottom = DoorAt(l.door, false);
				if (!bBottom && !DoorAt(l.door, true))
					break;
				const int point = bBottom ? l.pBottom : l.pTop;
				if (point < 0)
					break;
				if (bBottom && s.bRideTop && bHuman && l.pTop >= 0)
				{
					StartRun(s, l.pTop); // a human has ridden down
					Walked(s, point, true, true);
				}
				else if (s.node != point && s.node != -1 && bBottom && Bend(s, pos) <= 32.0f)
					Walked(s, point, bHuman, true);
				else
					StartRun(s, point);
				s.bRideTop = !bBottom;
				s.ground = pos; // he may walk off it
				s.bGround = true;
				return;
			}

		// a jump or ducking breaks the run: no link goes over a window
		if (bJumped || pev->deadflag != DEAD_NO || pev->health <= 0 || pev->movetype != MOVETYPE_WALK ||
			pev->waterlevel > 1 || (pev->flags & FL_DUCKING) || ((pev->flags & FL_ONGROUND) && OnMover(pev)) ||
			(bHuman && (pev->button & (IN_JUMP | IN_DUCK))))
		{
			s.node = -1;
			s.bGround = false;
			s.offGround = 0;
			// the moving platform itself is no reason to forget the ride
			if (bJumped || pev->deadflag != DEAD_NO || pev->health <= 0 || (pev->flags & FL_DUCKING) ||
				(pev->button & (IN_JUMP | IN_DUCK)))
				s.ride = -1;
			return;
		}
		if (!(pev->flags & FL_ONGROUND))
		{
			if (s.offGround == 0)
			{
				s.offGround = gpGlobals->time;
				s.airHealth = pev->health;
			}
			// a jump or a blast is not a way
			const float air = gpGlobals->time - s.offGround;
			if (air > 3.0f)
				s.bClimbing = false;
			if ((pev->velocity.z > 100.0f && !s.bClimbing) || air > 3.0f)
			{
				s.node = -1;
				s.bGround = false;
				s.ride = -1;
			}
			return;
		}
		// off a lift, level with its top or bottom: the way goes on from the lift's point,
		// also when he has stepped off before the platform stood still
		if (s.ride >= 0)
		{
			if (s.ride < static_cast<int>(s_lifts.size()))
			{
				const Lift& l = s_lifts[s.ride];
				const int point = std::fabs(pos.z - l.top.z) <= 30.0f ? l.pTop :
					std::fabs(pos.z - l.bottom.z) <= 30.0f ? l.pBottom : -1;
				if (point >= 0 && (pos - l.top).Length2D() <= 128.0f)
				{
					if (s.node != point)
						StartRun(s, point);
					s.offGround = 0;
					s.bGround = false;
				}
			}
			s.ride = -1;
		}
		const bool bLanded = s.offGround != 0;
		const bool bLong = bLanded && gpGlobals->time - s.offGround > 0.35f;
		s.offGround = 0;
		const bool bFrom = bLanded && s.bGround;
		if (bFrom && s.ground.z - pos.z > 40.0f)
		{
			// any fall that took no health is a way down
			if (pev->health >= s.airHealth)
				WalkedDown(pEdict, s, pos, bHuman);
			else
				s.node = -1;
			s.ground = pos;
			return;
		}
		if (bLong)
			s.node = -1; // long in the air and not down: not walking
		s.ground = pos;
		s.bGround = true;

		if (s.node != -1 && ((waypoints[s.node].flags & W_FL_DELETED) || waypoints[s.node].origin != s.nodeOrigin))
			s.node = -1;

		if (s.node == -1)
		{
			int here = PointHere(pos, 48.0f, -1, pEdict);
			if (here == -1 && PointHere(pos, 96.0f, -1, pEdict) == -1)
				here = NewPoint(pos, pEdict, bHuman);
			if (here != -1)
				StartRun(s, here);
			return;
		}

		if (s.trailCount > 0 && (pos - s.trail[s.trailCount - 1]).Length() < 16.0f)
			return;

		// passing an existing point: join, if the way to it was straight enough
		const int here = PointHere(pos, 48.0f, s.node, pEdict);
		if (here != -1 && std::fabs(waypoints[here].origin.z - s.nodeOrigin.z) <= 96.0f &&
			Bend(s, waypoints[here].origin) <= 32.0f)
		{
			Walked(s, here, bHuman, true);
			return;
		}

		// the run has turned or got long: put a point where it was still straight
		if (s.trailCount > 0 && (s.trailCount >= MAX_TRAIL || (pos - s.nodeOrigin).Length2D() > 200.0f ||
			Bend(s, pos) > 24.0f))
		{
			const Vector corner = s.trail[s.trailCount - 1];
			if ((corner - s.nodeOrigin).Length2D() < 48.0f)
			{
				s.node = -1;
				return;
			}
			s.trailCount--;
			int point = PointHere(corner, 48.0f, s.node, pEdict);
			// a bot runs less straight: no new point for him where one is near
			if (point == -1 && (bHuman || PointHere(corner, 80.0f, s.node, pEdict) == -1))
				point = NewPoint(corner, pEdict, bHuman);
			// no room for a point: the link goes through the nearest one there is
			if (point == -1 && PointsFull())
				point = PointHere(corner, 96.0f, s.node, pEdict);
			if (point == -1)
			{
				s.node = -1;
				return;
			}
			Walked(s, point, true, Bend(s, waypoints[point].origin) <= 32.0f);
		}

		if (s.trailCount < MAX_TRAIL)
			s.trail[s.trailCount++] = pos;
	}

	// only the flag the game itself sets on the PowerUp carrier (CBasePlayer::SetPowerUp)
	edict_t* PowerUpCarrier()
	{
		for (int i = 1; i <= gpGlobals->maxClients; i++)
		{
			edict_t* p = INDEXENT(i);
			if (p == nullptr || p->free || !p->v.netname || !*STRING(p->v.netname))
				continue;
			if (p->v.renderfx == kRenderFxGlowShell && p->v.renderamt == 20 &&
				p->v.rendercolor == Vector(255, 90, 0) && p->v.deadflag == DEAD_NO &&
				p->v.health > 0 && !(p->v.effects & EF_NODRAW))
				return p;
		}
		return nullptr;
	}

	bool Fighting(CBot* pBot, NavState& s)
	{
		const float now = gpGlobals->time;
		const float health = pBot->pev->health;
		if (health < s.lastHealth || pBot->m_pEnemy != nullptr || (pBot->pev->button & (IN_ATTACK | IN_ATTACK2)))
			s.calmAfter = now + 5.0f;
		s.lastHealth = health;
		if (s.calmAfter > now + 5.0f)
			s.calmAfter = 0; // new map, the clock restarted
		return s.calmAfter > now;
	}

	void StopWalking(CBot* pBot, NavState& s)
	{
		s.nextSearch = gpGlobals->time + 0.3f;
		s.mode = NAV_IDLE;
		s.button = -1;
		pBot->m_Tasks.FlushTasks();
		pBot->m_stBotPaths.Destroy();
		pBot->m_iCurrentWaypointIndex = -1;
	}

	void StartWalking(CBot* pBot, NavState& s, const Vector& target, const float seconds)
	{
		const float now = gpGlobals->time;
		s.mode = NAV_DIRECT;
		s.button = -1;
		s.target = target;
		s.deadline = now + seconds;
		s.progressTime = now;
		s.bestDist = (target - pBot->pev->origin).Length2D();
		s.airSince = 0;
		s.lastGroundZ = pBot->pev->origin.z;
	}

	// a run off the network, so that the bots find new places: the open direction
	// whose end is the farthest from every known point
	// on top of something: the floor is lower on most sides. Off he jumps where it is not too deep
	bool DropOff(CBot* pBot, NavState& s)
	{
		const Vector from = pBot->pev->origin;
		const Vector up(0, 0, 20);
		const int first = RANDOM_LONG(0, 7);
		int lower = 0;
		Vector best(0, 0, 0); // stays zero when no side is safe: no jump
		for (int k = 0; k < 8; k++)
		{
			const float angle = (first + k) * 45.0f * 3.14159265f / 180.0f;
			const Vector dir(std::cos(angle), std::sin(angle), 0);
			for (float d = 40.0f; d <= 112.0f; d += 24.0f)
			{
				const Vector over = from + dir * d + up;
				TraceResult tr;
				(*g_engfuncs.pfnTraceHull)(from + up, over, 1 /*ignore monsters*/, human_hull, pBot->m_pEdict, &tr);
				if (tr.fStartSolid || tr.flFraction < 1.0f)
					break; // a wall or a rail
				(*g_engfuncs.pfnTraceHull)(over, over - Vector(0, 0, 256), 1, human_hull, pBot->m_pEdict, &tr);
				if (tr.fStartSolid || from.z - tr.vecEndPos.z < 24.0f)
					continue;
				lower++;
				bool bSafe = tr.flFraction < 1.0f && from.z - tr.vecEndPos.z <= 200.0f;
				edict_t* hurt = nullptr;
				while (bSafe && !FNullEnt(hurt = FIND_ENTITY_BY_STRING(hurt, "classname", "trigger_hurt")))
				{
					const Vector at = tr.vecEndPos;
					bSafe = !(hurt->v.solid == SOLID_TRIGGER && at.x >= hurt->v.absmin.x && at.x <= hurt->v.absmax.x &&
						at.y >= hurt->v.absmin.y && at.y <= hurt->v.absmax.y &&
						at.z - 36 <= hurt->v.absmax.z && at.z + 36 >= hurt->v.absmin.z);
				}
				if (bSafe)
					best = dir;
				break;
			}
		}
		if (lower < 5 || best.Length() < 0.5f)
			return false;
		StopWalking(pBot, s);
		s.dropDir = best;
		s.dropFrom = from.z;
		s.dropUntil = gpGlobals->time + 1.5f;
		s.bDropJumped = false;
		char text[160];
		snprintf(text, sizeof(text), "bot jumps down at %.0f %.0f %.0f", from.x, from.y, from.z);
		Log(text);
		return true;
	}

	// bStuck: he has nothing else to do, so any way will do, however short or well known
	bool Explore(CBot* pBot, NavState& s, const bool bStuck = false)
	{
		const Vector from = pBot->pev->origin;
		const float turn = RANDOM_FLOAT(0.0f, 45.0f);
		Vector best;
		float bestFree = -1, bestLength = 0;
		// long runs first; in a tight place short ones
		for (int pass = 0; pass < 2 && bestFree < 0; pass++)
			for (int k = 0; k < 8; k++)
			{
				const float angle = (turn + k * 45.0f) * 3.14159265f / 180.0f;
				const float length = pass == 0 ? RANDOM_FLOAT(200.0f, 450.0f) : RANDOM_FLOAT(64.0f, 180.0f);
				const Vector to = from + Vector(std::cos(angle) * length, std::sin(angle) * length, 0);
				float free = 1000.0f;
				for (int i = 0; i < num_waypoints; i++)
					if (!(waypoints[i].flags & W_FL_DELETED))
						free = std::min(free, (waypoints[i].origin - to).Length());
				if (bStuck)
					free += RANDOM_FLOAT(0.0f, 100.0f); // not the same corner every time
				if (free > bestFree && CanWalkStraight(from, to, pBot->m_pEdict))
				{
					best = to;
					bestFree = free;
					bestLength = length;
				}
			}
		if (bestFree < (bStuck ? 0.0f : 80.0f))
			return false;
		StartWalking(pBot, s, best, bestLength / 150.0f + 1.0f);
		s_walks++;
		return true;
	}
	// an energy cell of the PowerUp (rcr/powerup): everybody takes it; without the PowerUp it is saved
	bool IsCell(const edict_t* p)
	{
		return !std::strcmp(STRING(p->v.classname), "rcr_energy_cell");
	}

	bool ForHim(const CBot* pBot, const edict_t* p)
	{
		return true;
	}

	// weapons, ammo, health, armour, upgrades and energy cells lying on the map right now
	bool IsItem(const edict_t* p)
	{
		if (p == nullptr || p->free || (p->v.effects & EF_NODRAW) || p->v.owner != nullptr || p->v.aiment != nullptr)
			return false;
		const char* name = STRING(p->v.classname);
		return !std::strncmp(name, "weapon_", 7) || !std::strncmp(name, "ammo_", 5) ||
			!std::strcmp(name, "weaponbox") || !std::strcmp(name, "item_healthkit") ||
			!std::strcmp(name, "item_battery") || !std::strcmp(name, "item_longjump") || IsCell(p);
	}

	bool TakenLately(const NavState& s, const int index)
	{
		const auto it = s.taken.find(index);
		if (it == s.taken.end())
			return false;
		const float age = gpGlobals->time - std::fabs(it->second); // the sign is for GrabNearItem
		return age >= 0 && age < 60.0f;
	}

	float ItemWorth(const CBot* pBot, const edict_t* p)
	{
		const char* name = STRING(p->v.classname);
		if (!std::strcmp(name, "item_healthkit"))
			return pBot->pev->health < 70.0f ? 5.0f : pBot->pev->health < 100.0f ? 1.0f : 0.2f;
		if (IsCell(p))
			return PowerUpCarrier() == pBot->m_pEdict ? 20.0f : 3.0f; // the carrier goes for them before the rest
		if (!std::strncmp(name, "weapon_", 7) || !std::strcmp(name, "item_longjump"))
			return 2.0f;
		return 1.0f;
	}

	void Log(const char* text)
	{
		char name[512];
		char file[] = "navbot.log";
		UTIL_BuildFileName(name, file);
		if (std::FILE* f = std::fopen(name, "a"))
		{
			std::fprintf(f, "%s t=%.0f %s\n", STRING(gpGlobals->mapname), gpGlobals->time, text);
			std::fclose(f);
		}
	}

	bool Banned(const int index)
	{
		const auto it = s_items.find(index);
		return it != s_items.end() && it->second.bannedUntil > gpGlobals->time &&
			it->second.bannedUntil <= gpGlobals->time + ITEM_BAN;
	}

	int Chasers(const int index, const NavState& self)
	{
		int n = 0;
		for (const NavState& o : s_state)
		{
			const float age = gpGlobals->time - o.wantSince;
			if (&o != &self && o.want == index && age >= 0 && age < WANT_TIME)
				n++;
		}
		return n;
	}

	// he gives up on his item; if he had been close and it still lies there, that counts
	void GiveUp(NavState& s, const bool bTried)
	{
		const int index = s.want;
		s.want = -1;
		s.nearSince = 0;
		if (!bTried || index < 0 || !IsItem(INDEXENT(index)) || Banned(index))
			return;
		ItemState& item = s_items[index];
		if (++item.fails < ITEM_FAILS)
			return;
		item.fails = 0;
		item.bannedUntil = gpGlobals->time + ITEM_BAN;
		s_banned++;
		const edict_t* p = INDEXENT(index);
		char text[200];
		snprintf(text, sizeof(text), "item left alone for 5 min: %s at %.0f %.0f %.0f",
			STRING(p->v.classname), p->v.origin.x, p->v.origin.y, p->v.origin.z);
		Log(text);
	}

	void Want(NavState& s, const int index)
	{
		if (s.want == index)
			return;
		if (s.want != -1)
			GiveUp(s, s.nearSince != 0 && gpGlobals->time - s.nearSince > 2.0f);
		s.want = index;
		s.wantSince = gpGlobals->time;
		s.nearSince = 0;
	}

	// the bot's main business: go round everything that can be collected.
	// Returns the waypoint at an item he has not been to lately, nearer ones more often
	int ItemGoal(CBot* pBot, NavState& s)
	{
		std::vector<std::pair<float, int>> items; // weight, entity
		float total = 0;
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			const edict_t* p = INDEXENT(i);
			if (!IsItem(p) || !ForHim(pBot, p) || TakenLately(s, i) || Banned(i) || Chasers(i, s) >= ITEM_CHASERS)
				continue;
			const float w = ItemWorth(pBot, p) / ((p->v.origin - pBot->pev->origin).Length() + 300.0f);
			items.push_back(std::make_pair(w, i));
			total += w;
		}
		for (int attempt = 0; attempt < 5 && !items.empty() && total > 0; attempt++)
		{
			float pick = RANDOM_FLOAT(0.0f, total);
			size_t k = 0;
			while (k + 1 < items.size() && pick > items[k].first)
				pick -= items[k++].first;
			const int index = items[k].second;
			const int goal = WaypointLocations.NearestWaypoint(INDEXENT(index)->v.origin + Vector(0, 0, 36),
				REACHABLE_RANGE, -1, true, false, false, nullptr);
			s.taken[index] = gpGlobals->time;
			total -= items[k].first;
			items.erase(items.begin() + k);
			if (goal != -1 && Usable(goal))
			{
				s_itemGoals++;
				Want(s, index);
				return goal;
			}
		}
		return -1;
	}

	// an item close by that can be walked to: go and take it
	bool GrabNearItem(CBot* pBot, NavState& s, const float range)
	{
		const Vector from = pBot->pev->origin;
		std::vector<std::pair<float, int>> items;
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			const edict_t* p = INDEXENT(i);
			if (!IsItem(p) || !ForHim(pBot, p) || Banned(i) || Chasers(i, s) >= ITEM_CHASERS || (p->v.origin - from).Length() > range || std::fabs(p->v.origin.z + 36.0f - from.z) > 40.0f)
				continue;
			const auto it = s.taken.find(i);
			// a goal chosen long ago is still wanted when the bot gets near it
			if (it != s.taken.end() && it->second < 0 && -it->second <= gpGlobals->time && gpGlobals->time + it->second < 60.0f)
				continue;
			items.push_back(std::make_pair((p->v.origin - from).Length(), i));
		}
		std::sort(items.begin(), items.end());
		for (size_t k = 0; k < items.size() && k < 4; k++)
		{
			const Vector to = INDEXENT(items[k].second)->v.origin + Vector(0, 0, 36);
			if (CanWalkStraight(from, to, pBot->m_pEdict))
			{
				s.taken[items[k].second] = -gpGlobals->time; // negative: he has run to it
				StartWalking(pBot, s, to, items[k].first / 150.0f + 1.5f);
				s_itemRuns++;
				Want(s, items[k].second);
				return true;
			}
		}
		return false;
	}

	Vector Middle(const edict_t* e)
	{
		return (e->v.absmin + e->v.absmax) * 0.5f;
	}

	// a button that is worked by the use key; the lifts have their own ride
	bool IsButton(const edict_t* b)
	{
		if (b == nullptr || b->free || b->v.health > 0 || (b->v.spawnflags & 256 /*touch only*/) ||
			!b->v.target || !*STRING(b->v.target))
			return false;
		const char* name = STRING(b->v.classname);
		if (std::strcmp(name, "func_button") != 0 && std::strcmp(name, "func_rot_button") != 0)
			return false;
		for (const Lift& l : s_lifts)
			if (l.button == b || (Middle(l.button) - Middle(b)).Length() < 160.0f)
				return false;
		return true;
	}

	// the nearest button that waits to be pressed and has a straight way to its front
	int FindButton(CBot* pBot, const NavState& s, Vector& stand, float& distance)
	{
		const Vector from = pBot->pev->origin;
		const float range = ITEM_RANGE * BUTTON_WEIGHT;
		int found = -1;
		distance = range;
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			edict_t* b = INDEXENT(i);
			if (!IsButton(b))
				continue;
			const Vector middle = Middle(b);
			const float d = (middle - from).Length();
			if (d >= distance || std::fabs(middle.z - from.z) > 48.0f)
				continue;
			const auto it = s.pressed.find(i);
			if ((it != s.pressed.end() && gpGlobals->time >= it->second && gpGlobals->time - it->second < BUTTON_REST) ||
				!RcrButtonReady(b))
				continue;
			const Vector half = (b->v.absmax - b->v.absmin) * 0.5f;
			// the four sides, the nearest to him first
			std::vector<std::pair<float, Vector>> sides;
			for (int k = 0; k < 4; k++)
			{
				Vector p(middle.x, middle.y, from.z);
				if (k < 2)
					p.x += (k == 0 ? 1.0f : -1.0f) * (half.x + 20.0f);
				else
					p.y += (k == 2 ? 1.0f : -1.0f) * (half.y + 20.0f);
				sides.push_back(std::make_pair((p - from).Length2D(), p));
			}
			std::sort(sides.begin(), sides.end(),
				[](const std::pair<float, Vector>& a, const std::pair<float, Vector>& c) { return a.first < c.first; });
			for (const auto& side : sides)
			{
				if ((middle - side.second).Length() >= 60.0f) // the use key reaches 64
					continue;
				TraceResult tr;
				UTIL_TraceLine(side.second, middle, ignore_monsters, pBot->m_pEdict, &tr);
				if (tr.pHit != b || !CanWalkStraight(from, side.second, pBot->m_pEdict))
					continue;
				found = i;
				distance = d;
				stand = side.second;
				break;
			}
		}
		return found;
	}

	void Stand(CBot* pBot); // below

	// in front of the button: look at it and press once
	bool PressButton(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		edict_t* b = INDEXENT(s.button);
		if (!IsButton(b) || !RcrButtonReady(b))
		{
			StopWalking(pBot, s); // somebody else was first
			return true;
		}
		const Vector middle = Middle(b);
		if ((middle - pev->origin).Length() >= 60.0f)
			return false;
		Vector angles = UTIL_VecToAngles(middle - (pev->origin + pev->view_ofs));
		if (angles.x > 180.0f)
			angles.x -= 360.0f;
		StopWalking(pBot, s);
		Stand(pBot);
		pev->v_angle = Vector(-angles.x, angles.y, 0);
		pev->angles = pev->v_angle;
		pev->button |= IN_USE; // one frame
		s.nextSearch = gpGlobals->time + 1.0f;
		s_presses++;
		char text[160];
		snprintf(text, sizeof(text), "bot pressed a button at %.0f %.0f %.0f", middle.x, middle.y, middle.z);
		Log(text);
		return true;
	}

	int PointAt(const Vector& origin, const float range)
	{
		const int near = PointNear(origin, range);
		return near != -1 ? near : AddHumanPoint(origin, nullptr);
	}

	void FindLifts()
	{
		s_liftsFound = true;
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			edict_t* b = INDEXENT(i);
			if (b == nullptr || b->free || std::strcmp(STRING(b->v.classname), "func_button") != 0 ||
				!b->v.target || !*STRING(b->v.target))
				continue;
			edict_t* d = nullptr;
			while (!FNullEnt(d = FIND_ENTITY_BY_STRING(d, "targetname", STRING(b->v.target))))
			{
				if (std::strcmp(STRING(d->v.classname), "func_door") != 0 || d->v.size.x < 80.0f || d->v.size.y < 80.0f)
					continue;
				float closed[3], open[3];
				if (!RcrDoorEnds(d, closed, open) || open[2] - closed[2] < 64.0f)
					continue;
				const Vector down(closed[0], closed[1], closed[2]), up(open[0], open[1], open[2]);
				Lift l;
				l.door = d;
				l.button = b;
				l.bottom = down + (d->v.mins + d->v.maxs) * 0.5f;
				l.bottom.z = down.z + d->v.maxs.z - 1.0f + 36.0f; // the engine pads the box by 1
				l.top = l.bottom + (up - down);
				l.pBottom = PointAt(l.bottom, 40.0f);
				l.pTop = PointAt(l.top, 40.0f);
				if (l.pBottom == -1 || l.pTop == -1)
					continue;
				s_lifts.push_back(l);
				Confirm(l.pBottom, l.pTop); // the way up: the lift itself
				char text[200];
				snprintf(text, sizeof(text), "lift %s: %.0f %.0f %.0f -> z %.0f", STRING(d->v.targetname),
					l.bottom.x, l.bottom.y, l.bottom.z, l.top.z);
				Log(text);
			}
		}
	}

	bool OverShaft(const edict_t* door, const Vector& p)
	{
		return p.x >= door->v.absmin.x && p.x <= door->v.absmax.x &&
			p.y >= door->v.absmin.y && p.y <= door->v.absmax.y;
	}

	// from the top of a lift to a point beside it: no wall, and a level floor all the way
	// once off the platform (the shaft is empty when the platform is down)
	bool RoofWalk(const Lift& l, const Vector& b)
	{
		TraceResult tr;
		const Vector up(0, 0, 18);
		(*g_engfuncs.pfnTraceHull)(l.top + up, b + up, 1 /*ignore monsters*/, human_hull, nullptr, &tr);
		if (tr.fStartSolid || tr.flFraction < 1.0f)
			return false;
		const Vector d = b - l.top;
		const int steps = static_cast<int>(d.Length2D() / 16.0f) + 1;
		for (int i = 1; i <= steps; i++)
		{
			const Vector p = l.top + d * (static_cast<float>(i) / steps);
			if (OverShaft(l.door, p))
				continue;
			UTIL_TraceLine(p + up, p - Vector(0, 0, 64), ignore_monsters, nullptr, &tr);
			if (tr.flFraction >= 1.0f || std::fabs(tr.vecEndPos.z - (l.top.z - 36.0f)) > 18.0f)
				return false;
		}
		return true;
	}

	// a lift with no way off its top gets one to the points beside it, one way only
	void LiftExits()
	{
		for (const Lift& l : s_lifts)
		{
			bool bExit = false;
			std::vector<std::pair<float, int>> near;
			for (int i = 0; i < num_waypoints; i++)
			{
				if (i == l.pTop || !Usable(i) || std::fabs(waypoints[i].origin.z - l.top.z) > 18.0f ||
					OverShaft(l.door, waypoints[i].origin))
					continue;
				if (Linked(l.pTop, i))
					bExit = true;
				const float d = (waypoints[i].origin - l.top).Length2D();
				if (d <= 200.0f && !s_blocked.count(std::make_pair(l.pTop, i)))
					near.push_back(std::make_pair(d, i));
			}
			if (bExit)
				continue;
			std::sort(near.begin(), near.end());
			int made = 0;
			for (size_t k = 0; k < near.size() && made < 3; k++)
			{
				const Vector to = waypoints[near[k].second].origin;
				if (!RoofWalk(l, to))
					continue;
				Link(l.pTop, near[k].second);
				s_dirty = true;
				made++;
				char text[200];
				snprintf(text, sizeof(text), "lift exit: %.0f %.0f %.0f -> %.0f %.0f %.0f",
					l.top.x, l.top.y, l.top.z, to.x, to.y, to.z);
				Log(text);
			}
		}
	}

	// the points the mod puts itself: lifts once, items now and then (some come back later)
	// a point on the floor under a spot, if a man fits there
	bool FloorPoint(const Vector& at, const float depth, Vector& stand)
	{
		TraceResult tr;
		UTIL_TraceLine(at, at - Vector(0, 0, depth), ignore_monsters, nullptr, &tr);
		if (tr.fStartSolid || tr.flFraction >= 1.0f)
			return false;
		stand = tr.vecEndPos + Vector(0, 0, 37);
		(*g_engfuncs.pfnTraceHull)(stand, stand, 1 /*ignore monsters*/, human_hull, nullptr, &tr);
		return !tr.fStartSolid;
	}

	// where he stands to work a button or a wall charger: in front of it, close enough to use
	bool UsePoint(edict_t* e, Vector& stand)
	{
		const Vector middle = Middle(e);
		const Vector half = (e->v.absmax - e->v.absmin) * 0.5f;
		for (int k = 0; k < 4; k++)
		{
			Vector side = middle;
			if (k < 2)
				side.x += (k == 0 ? 1.0f : -1.0f) * (half.x + 20.0f);
			else
				side.y += (k == 2 ? 1.0f : -1.0f) * (half.y + 20.0f);
			TraceResult tr;
			UTIL_TraceLine(side, middle, ignore_monsters, nullptr, &tr);
			if (tr.fStartSolid || tr.pHit != e)
				continue;
			if (FloorPoint(side, 96.0f, stand) && (middle - stand).Length() < 64.0f)
				return true;
		}
		return false;
	}

	void AutoPoints()
	{
		const float now = gpGlobals->time;
		if (!s_loaded || now < 5.0f || (s_nextAuto > now && s_nextAuto <= now + 30.0f))
			return;
		s_nextAuto = now + 30.0f;
		if (!s_liftsFound)
			FindLifts();
		LiftExits();
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			edict_t* p = INDEXENT(i);
			if (p == nullptr || p->free)
				continue;
			// buttons, wall chargers, trampolines and teleports
			const char* kind = STRING(p->v.classname);
			const bool bUse = IsButton(p) || !std::strcmp(kind, "func_healthcharger") || !std::strcmp(kind, "func_recharge");
			const bool bPad = p->v.solid == SOLID_TRIGGER &&
				((!std::strcmp(kind, "trigger_push") && p->v.movedir.z >= 0.7f) || !std::strcmp(kind, "trigger_teleport"));
			if (bUse || bPad)
			{
				Vector spot;
				const Vector middle = Middle(p);
				if ((bUse ? UsePoint(p, spot) :
					FloorPoint(Vector(middle.x, middle.y, p->v.absmax.z + 8.0f), p->v.absmax.z - p->v.absmin.z + 72.0f, spot)) &&
					PointNear(spot, 48.0f) == -1 && AddHumanPoint(spot, nullptr) != -1)
				{
					char text[160];
					snprintf(text, sizeof(text), "point: %s at %.0f %.0f %.0f", kind, spot.x, spot.y, spot.z);
					Log(text);
				}
				continue;
			}
			if (!IsItem(p) || IsCell(p) || !std::strcmp(kind, "weaponbox") || p->v.velocity.Length() > 1.0f)
				continue;
			TraceResult tr;
			UTIL_TraceLine(p->v.origin + Vector(0, 0, 8), p->v.origin - Vector(0, 0, 64), ignore_monsters, nullptr, &tr);
			if (tr.fStartSolid || tr.flFraction >= 1.0f)
				continue;
			const Vector stand = tr.vecEndPos + Vector(0, 0, 36);
			if (PointNear(stand, 48.0f) == -1)
				AddHumanPoint(stand, nullptr);
		}
	}

	bool Lacks(const CBot* pBot, const char* name)
	{
		static const struct { const char* name; int id; } weapons[] = {
			{ "weapon_9mmhandgun", 2 }, { "weapon_glock", 2 }, { "weapon_357", 3 }, { "weapon_python", 3 },
			{ "weapon_9mmAR", 4 }, { "weapon_mp5", 4 }, { "weapon_crossbow", 6 }, { "weapon_shotgun", 7 },
			{ "weapon_rpg", 8 }, { "weapon_gauss", 9 }, { "weapon_egon", 10 }, { "weapon_hornetgun", 11 },
			{ "weapon_handgrenade", 12 }, { "weapon_tripmine", 13 }, { "weapon_satchel", 14 }, { "weapon_snark", 15 } };
		for (const auto& w : weapons)
			if (!std::strcmp(name, w.name))
				return !(pBot->pev->weapons & (1 << w.id));
		return false;
	}

	// in a fight: what he needs and can see close by. Low health sends him further for a
	// medkit, having no good weapon further for a weapon; otherwise he just fights
	bool CombatGrab(CBot* pBot, NavState& s)
	{
		const Vector from = pBot->pev->origin;
		// python, mp5, crossbow, shotgun, rpg, gauss, egon
		const bool bArmed = (pBot->pev->weapons & ((1 << 3) | (1 << 4) | (1 << 6) | (1 << 7) | (1 << 8) | (1 << 9) | (1 << 10))) != 0;
		std::vector<std::pair<float, int>> items; // order, entity
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			const edict_t* p = INDEXENT(i);
			if (!IsItem(p) || !ForHim(pBot, p) || Banned(i) || Chasers(i, s) >= ITEM_CHASERS || std::fabs(p->v.origin.z + 36.0f - from.z) > 40.0f)
				continue;
			const char* name = STRING(p->v.classname);
			const float d = (p->v.origin - from).Length();
			float range = 250.0f, first = 1000.0f;
			if (IsCell(p) && PowerUpCarrier() == pBot->m_pEdict)
			{
				range = 600.0f;
				first = 150.0f; // after a badly needed medkit
			}
			else if (!std::strcmp(name, "item_healthkit"))
			{
				if (pBot->pev->health >= 100.0f)
					continue;
				if (pBot->pev->health < 50.0f)
				{
					range = 600.0f;
					first = 0;
				}
			}
			else if (!std::strncmp(name, "weapon_", 7))
			{
				if (!Lacks(pBot, name))
					continue;
				if (!bArmed)
				{
					range = 600.0f;
					first = 300.0f;
				}
			}
			else if (!std::strcmp(name, "item_battery"))
			{
				if (pBot->pev->armorvalue >= 100.0f)
					continue;
			}
			else if (std::strncmp(name, "ammo_", 5) != 0 && std::strcmp(name, "weaponbox") != 0)
				continue;
			if (d <= range)
				items.push_back(std::make_pair(first + d, i));
		}
		std::sort(items.begin(), items.end());
		for (size_t k = 0; k < items.size() && k < 4; k++)
		{
			const Vector to = INDEXENT(items[k].second)->v.origin + Vector(0, 0, 36);
			if (CanWalkStraight(from, to, pBot->m_pEdict))
			{
				StartWalking(pBot, s, to, (to - from).Length() / 150.0f + 1.5f);
				s.mode = NAV_COMBAT;
				s_combatRuns++;
				Want(s, items[k].second);
				return true;
			}
		}
		return false;
	}

	// runs to the target without turning: where he looks and shoots stays as the fight wants
	void StrafeTo(CBot* pBot, const Vector& target)
	{
		entvars_t* pev = pBot->pev;
		const Vector d = target - pev->origin;
		const float length = d.Length2D();
		if (length < 1.0f)
			return;
		const float yaw = pev->angles.y * 3.14159265f / 180.0f; // the move goes by these angles
		const float forward = (d.x * std::cos(yaw) + d.y * std::sin(yaw)) / length;
		const float right = (d.x * std::sin(yaw) - d.y * std::cos(yaw)) / length;
		pev->button &= ~(IN_JUMP | IN_DUCK | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
		pBot->m_fMoveSpeed = forward * pBot->m_fMaxSpeed;
		pBot->m_fStrafeSpeed = right * pBot->m_fMaxSpeed;
		pBot->m_fUpSpeed = 0;
	}

	void Stand(CBot* pBot)
	{
		pBot->pev->button &= ~(IN_JUMP | IN_DUCK | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_ATTACK | IN_ATTACK2);
		pBot->m_fMoveSpeed = pBot->m_fStrafeSpeed = pBot->m_fUpSpeed = 0;
	}

	// walking straight at the target: no jumps, no ducking, no shooting
	void Steer(CBot* pBot, const NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const Vector angles = UTIL_VecToAngles(s.target - pev->origin);
		pev->v_angle = Vector(0, angles.y, 0);
		pev->angles = Vector(0, angles.y, 0);
		pev->button &= ~(IN_JUMP | IN_DUCK | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_ATTACK | IN_ATTACK2);
		pev->button |= IN_FORWARD;
		pBot->m_fMoveSpeed = pBot->m_fMaxSpeed;
		pBot->m_fStrafeSpeed = 0;
		pBot->m_fUpSpeed = 0;
	}

	bool LiftResting(const NavState& s)
	{
		const float left = s.liftRest - gpGlobals->time;
		return left > 0 && left <= LIFT_REST;
	}

	// away from the lift: the point he can walk straight to that is the farthest from it
	void RunFromLift(CBot* pBot, NavState& s, const Vector& lift)
	{
		const Vector from = pBot->pev->origin;
		int best = -1;
		float far = (from - lift).Length2D() + 64.0f;
		for (int i = 0; i < num_waypoints; i++)
		{
			const Vector v = waypoints[i].origin;
			const float d = (v - lift).Length2D();
			if (d > far && Usable(i) && std::fabs(v.z - from.z) <= 40.0f && (v - from).Length() < 600.0f &&
				CanWalkStraight(from, v, pBot->m_pEdict))
			{
				best = i;
				far = d;
			}
		}
		if (best != -1)
		{
			StartWalking(pBot, s, waypoints[best].origin, (waypoints[best].origin - from).Length() / 150.0f + 1.5f);
			Steer(pBot, s);
		}
	}

	// a raised lift comes down on whoever is under it: nobody goes there, who is there
	// leaves by the nearest side where he fits
	bool KeepFromUnder(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const Vector pos = pev->origin;
		for (const Lift& l : s_lifts)
		{
			float closed[3], open[3];
			if (DoorAt(l.door, false) || !RcrDoorEnds(l.door, closed, open))
				continue;
			const float stand = l.bottom.z + l.door->v.origin.z - closed[2]; // on the platform
			if (pos.z > stand - 24.0f || pos.z < l.bottom.z - 220.0f)
				continue;
			const float halfX = (l.door->v.maxs.x - l.door->v.mins.x) * 0.5f;
			const float halfY = (l.door->v.maxs.y - l.door->v.mins.y) * 0.5f;
			const float x = pos.x - l.bottom.x, y = pos.y - l.bottom.y;
			if (std::fabs(x) > halfX + 20.0f || std::fabs(y) > halfY + 20.0f)
				continue;
			const Vector sides[4] = { Vector(l.bottom.x + halfX + 48.0f, pos.y, pos.z),
				Vector(l.bottom.x - halfX - 48.0f, pos.y, pos.z), Vector(pos.x, l.bottom.y + halfY + 48.0f, pos.z),
				Vector(pos.x, l.bottom.y - halfY - 48.0f, pos.z) };
			Vector out = sides[0];
			float best = 100000.0f;
			for (const Vector& side : sides)
			{
				TraceResult tr;
				const Vector up(0, 0, 4);
				(*g_engfuncs.pfnTraceHull)(side + up, side + up, 1 /*ignore monsters*/, human_hull, pBot->m_pEdict, &tr);
				const float d = (side - pos).Length2D() + (tr.fStartSolid ? 10000.0f : 0.0f);
				if (d < best)
				{
					best = d;
					out = side;
				}
			}
			if (s.underLog <= gpGlobals->time || s.underLog > gpGlobals->time + 5.0f)
			{
				s.underLog = gpGlobals->time + 5.0f;
				char text[200];
				snprintf(text, sizeof(text), "bot kept from under a lift at %.0f %.0f %.0f", pos.x, pos.y, pos.z);
				Log(text);
			}
			s.anchor = pos;
			s.anchorTime = gpGlobals->time;
			s.node = -1;
			StrafeTo(pBot, out);
			return true;
		}
		return false;
	}

	void FindLadders()
	{
		s_laddersFound = true;
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			edict_t* e = INDEXENT(i);
			if (e != nullptr && !e->free && std::strcmp(STRING(e->v.classname), "func_ladder") == 0)
				s_ladders.push_back(e);
		}
		char text[60];
		snprintf(text, sizeof(text), "ladders=%d", static_cast<int>(s_ladders.size()));
		Log(text);
	}

	float BoxDistance(const edict_t* e, const Vector& p)
	{
		const float x = std::max(0.0f, std::max(e->v.absmin.x - p.x, p.x - e->v.absmax.x));
		const float y = std::max(0.0f, std::max(e->v.absmin.y - p.y, p.y - e->v.absmax.y));
		const float z = std::max(0.0f, std::max(e->v.absmin.z - p.z, p.z - e->v.absmax.z));
		return std::sqrt(x * x + y * y + z * z);
	}

	// the ladder a way from a to b goes over: near both of its ends
	int LadderOfWay(const Vector& a, const Vector& b)
	{
		int best = -1;
		float bestDist = 200.0f;
		for (size_t k = 0; k < s_ladders.size(); k++)
		{
			const float d = BoxDistance(s_ladders[k], a) + BoxDistance(s_ladders[k], b);
			if (d < bestDist)
			{
				best = static_cast<int>(k);
				bestDist = d;
			}
		}
		return best;
	}

	// the way from the ladder's face to the side where `from` is
	Vector LadderFront(const edict_t* e, const Vector& from)
	{
		const Vector middle = Middle(e), size = e->v.absmax - e->v.absmin;
		if (size.x < size.y)
			return Vector(from.x > middle.x ? 1.0f : -1.0f, 0, 0);
		return Vector(0, from.y > middle.y ? 1.0f : -1.0f, 0);
	}

	// look (pitch up is negative) and go forward; the engine takes the view from pev->angles
	void Climbing(CBot* pBot, const Vector& way, const float pitch)
	{
		entvars_t* pev = pBot->pev;
		const Vector angles(pitch, UTIL_VecToAngles(way).y, 0);
		pev->v_angle = angles;
		pev->angles = angles;
		pev->button &= ~(IN_JUMP | IN_DUCK | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT | IN_ATTACK | IN_ATTACK2 | IN_USE);
		pev->button |= IN_FORWARD;
		pBot->m_fMoveSpeed = pBot->m_fMaxSpeed;
		pBot->m_fStrafeSpeed = 0;
		pBot->m_fUpSpeed = 0;
	}

	// not on the ladder yet: first to a spot right in front of its middle, then straight
	// at it, facing it square. Returns the way to go
	Vector LineUp(NavState& s, const edict_t* e, const Vector& front, const Vector& pos)
	{
		const Vector middle = Middle(e), half = (e->v.absmax - e->v.absmin) * 0.5f;
		const Vector face = front * -1.0f, right(face.y, -face.x, 0);
		const float aside = std::fabs(DotProduct(pos - middle, right));
		if (aside > 14.0f)
			s.bLined = false;
		const float depth = std::fabs(front.x) > 0 ? half.x : half.y;
		const Vector spot = middle + front * (depth + 30.0f);
		if (!s.bLined && (aside <= 8.0f || (spot - pos).Length2D() <= 10.0f))
			s.bLined = true;
		if (s.bLined)
			return face;
		return Vector(spot.x - pos.x, spot.y - pos.y, 0);
	}

	// on the ladder: back to its middle without turning away
	void KeepMiddle(CBot* pBot, const edict_t* e, const Vector& face)
	{
		const Vector middle = Middle(e), half = (e->v.absmax - e->v.absmin) * 0.5f;
		const Vector right(face.y, -face.x, 0);
		const float room = std::max(8.0f, (std::fabs(face.x) > 0 ? half.y : half.x) - 16.0f);
		const float aside = DotProduct(pBot->pev->origin - middle, right);
		if (aside > room)
			pBot->pev->button |= IN_MOVELEFT;
		else if (aside < -room)
			pBot->pev->button |= IN_MOVERIGHT;
	}

	// on the ladder he looks level and square at it, always: forward goes up, back goes
	// down, and sideways is a step to the side
	void OnLadderGo(CBot* pBot, const Vector& face, const int buttons)
	{
		Climbing(pBot, face, 0);
		pBot->pev->button &= ~IN_FORWARD;
		pBot->pev->button |= buttons;
		pBot->m_fMoveSpeed = (buttons & IN_FORWARD) ? pBot->m_fMaxSpeed : (buttons & IN_BACK) ? -pBot->m_fMaxSpeed : 0;
	}

	// the keys that take him `way` without turning; a way behind him is climbed over first
	int LadderKeys(const Vector& face, Vector way)
	{
		way.z = 0;
		way = way.Normalize();
		const Vector right(face.y, -face.x, 0);
		const float ahead = DotProduct(way, face), side = DotProduct(way, right);
		int keys = side > 0.38f ? IN_MOVERIGHT : side < -0.38f ? IN_MOVELEFT : 0;
		if (ahead > 0.38f || ahead <= -0.5f || keys == 0)
			keys |= IN_FORWARD;
		return keys;
	}

	// off the ladder, still looking square at it: walk `way` with whatever keys that takes
	void WalkFacing(CBot* pBot, const Vector& face, Vector way, const float speed)
	{
		way.z = 0;
		way = way.Normalize();
		const Vector right(face.y, -face.x, 0);
		const float ahead = DotProduct(way, face), side = DotProduct(way, right);
		OnLadderGo(pBot, face, (ahead > 0.3f ? IN_FORWARD : ahead < -0.3f ? IN_BACK : 0) |
			(side > 0.3f ? IN_MOVERIGHT : side < -0.3f ? IN_MOVELEFT : 0));
		pBot->m_fMoveSpeed = ahead * speed;
		pBot->m_fStrafeSpeed = side * speed;
	}

	// from the top he comes to the ladder the way a human does: facing it and backing to
	// the edge in front of its middle. From behind, the same keys take him over it
	void BackDown(CBot* pBot, const edict_t* e, const Vector& face)
	{
		const Vector pos = pBot->pev->origin, middle = Middle(e), half = (e->v.absmax - e->v.absmin) * 0.5f;
		const Vector front = face * -1.0f, right(face.y, -face.x, 0);
		const float depth = std::fabs(face.x) > 0 ? half.x : half.y;
		const float aside = DotProduct(pos - middle, right);
		Vector way = middle + front * (depth + 10.0f) - pos;
		way.z = 0;
		// first to the middle line, then straight back over the edge
		if (std::fabs(aside) <= 10.0f)
			way = front;
		const bool bNear = (Vector(middle.x, middle.y, pos.z) - pos).Length() < 64.0f;
		WalkFacing(pBot, face, way, pBot->m_fMaxSpeed * (bNear ? 0.4f : 1.0f));
	}

	// a ladder a human has gone one way is a way back too (not confirmed: the bots can
	// block it if they keep failing)
	void MirrorLadderWays()
	{
		std::vector<std::pair<int, int>> back;
		for (const std::pair<int, int>& way : s_ladderWays)
		{
			const std::pair<int, int> other(way.second, way.first);
			if (Usable(way.first) && Usable(way.second) && !s_ladderWays.count(other) && !s_blocked.count(other))
				back.push_back(other);
		}
		for (const std::pair<int, int>& way : back)
		{
			Link(way.first, way.second);
			s_ladderWays.insert(way);
			s_dirty = true;
		}
	}

	// getting off at the top: first where a human got off (if shown), then ahead, then to
	// the right, then to the left. False when nothing is left to try
	bool GetOff(CBot* pBot, NavState& s, const Vector* shown, const Vector& face)
	{
		const float now = gpGlobals->time;
		if (s.exitTime == 0)
			s.exitTime = now;
		else if (now - s.exitTime > 1.2f)
		{
			s.exitTime = now;
			s.exitTry++;
		}
		if (shown == nullptr && s.exitTry == 0)
			s.exitTry = 1;
		if (s.exitTry > 3)
			return false;
		const Vector right(face.y, -face.x, 0);
		const Vector way = s.exitTry == 0 ? *shown - pBot->pev->origin : s.exitTry == 1 ? face :
			s.exitTry == 2 ? right : right * -1.0f;
		if (pBot->pev->movetype == MOVETYPE_FLY)
			OnLadderGo(pBot, face, LadderKeys(face, way));
		else
			Climbing(pBot, way, 0); // off the ladder he may turn
		return true;
	}

	// no floor to walk on this far ahead
	bool EdgeAhead(const Vector& pos, const Vector& dir, const float distance, edict_t* pIgnore)
	{
		TraceResult tr;
		const Vector p = pos + dir * distance;
		UTIL_TraceLine(p, p - Vector(0, 0, 36 + 24), ignore_monsters, pIgnore, &tr);
		return tr.flFraction >= 1.0f;
	}

	const float RUN_ON_TIME = 10.0f;

	// the next stretch of the run: straight on, else with as small a turn as there is,
	// level floor only
	bool NextLeg(CBot* pBot, NavState& s, const Vector& want)
	{
		const Vector pos = pBot->pev->origin;
		for (const float turn : { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f, 180.0f })
		{
			const float angle = turn * 3.14159265f / 180.0f;
			const Vector dir(want.x * std::cos(angle) - want.y * std::sin(angle),
				want.x * std::sin(angle) + want.y * std::cos(angle), 0);
			for (const float length : { 320.0f, 224.0f, 144.0f, 80.0f })
			{
				const Vector to = pos + dir * length;
				if ((to - s.climbedAt).Length2D() < 64.0f || !CanWalkStraight(pos, to, pBot->m_pEdict))
					continue;
				s.runDir = dir;
				s.target = to;
				s.bestDist = length;
				s.progressTime = gpGlobals->time;
				return true;
			}
		}
		return false;
	}

	void LearnedLadder(const int ladder, const Vector& foot, const Vector& landing); // below

	// a climb is good when he has then run on at the top without falling or jumping down;
	// a siren cuts the run short and says nothing
	void EndRunOn(CBot* pBot, NavState& s, const char* why, const bool bSiren = false)
	{
		const float ran = gpGlobals->time - s.climbedTime;
		const bool bFell = s.airSince != 0 && gpGlobals->time - s.airSince > 0.35f;
		const bool bGood = !bFell && !s.bStepIn && ran >= 2.0f;
		const Vector v = pBot->pev->origin;
		char text[200];
		snprintf(text, sizeof(text), "  %s ran on %.1f s to %.0f %.0f %.0f, %s: %s", pBot->m_szBotName, ran, v.x, v.y, v.z,
			why, bGood ? "ladder good" : bSiren ? "no verdict" : "ladder not good");
		Log(text);
		if (s.newLadder >= 0)
		{
			if (bGood)
				LearnedLadder(s.newLadder, s.newFoot, s.climbedAt);
			else if (!bSiren)
				s_learnFails[s.newLadder].insert(pBot->m_szBotName);
			s.newLadder = -1;
		}
		StopWalking(pBot, s);
		s.node = -1;
	}

	void RunningOn(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		s.anchor = pos;
		s.anchorTime = now;
		if (pev->flags & FL_ONGROUND)
			s.airSince = 0;
		else if (s.airSince == 0)
			s.airSince = now;
		if (now - s.climbedTime >= RUN_ON_TIME)
		{
			EndRunOn(pBot, s, "done");
			return;
		}
		if (s.bStepIn)
		{
			const float moved = (pos - s.climbedAt).Length2D();
			if (moved >= 24.0f && NextLeg(pBot, s, s.runDir))
				s.bStepIn = false;
			else if (now - s.climbedTime > 1.5f || pos.z < s.climbedAt.z - 40.0f)
			{
				char text[200];
				snprintf(text, sizeof(text), "no way on at %.0f %.0f %.0f", pos.x, pos.y, pos.z);
				EndRunOn(pBot, s, text);
				return;
			}
			else
			{
				// at an edge further on he waits instead of walking over it
				if (moved > 48.0f && EdgeAhead(pos, s.runDir, 24.0f, pBot->m_pEdict))
					Stand(pBot);
				else
					Climbing(pBot, s.runDir, 0);
				s.airSince = 0;
				return;
			}
		}
		if (pev->movetype != MOVETYPE_WALK || pev->waterlevel > 1 || (s.airSince != 0 && now - s.airSince > 0.35f))
		{
			EndRunOn(pBot, s, "off the floor");
			return;
		}
		const float left = (s.target - pos).Length2D();
		if (left < s.bestDist - 8.0f)
		{
			s.bestDist = left;
			s.progressTime = now;
		}
		const bool bStopped = now - s.progressTime > 0.7f;
		if (left < 48.0f || bStopped)
		{
			// stopped by something: a side way, not into it again
			const Vector want = bStopped ? Vector(-s.runDir.y, s.runDir.x, 0) : s.runDir;
			if (!NextLeg(pBot, s, want))
			{
				EndRunOn(pBot, s, "no way on");
				return;
			}
		}
		StrafeTo(pBot, s.target); // he looks and shoots where he likes
	}

	// up and off: on he runs for a while, straight away from the ladder
	void RunOn(CBot* pBot, NavState& s, const Vector& face)
	{
		const Vector pos = pBot->pev->origin;
		s.climbedTime = gpGlobals->time;
		s.climbedAt = pos;
		s.newLadder = -1;
		s.airSince = 0;
		char text[200];
		snprintf(text, sizeof(text), "ladder up: %s got off at %.0f %.0f %.0f", pBot->m_szBotName, pos.x, pos.y, pos.z);
		Log(text);
		s.mode = NAV_RUNON;
		s.runDir = face;
		s.bStepIn = !NextLeg(pBot, s, face);
	}

	// just up a ladder and still by it: he is not to go down beside it
	bool OffLadder(const NavState& s, const Vector& at)
	{
		const float since = gpGlobals->time - s.climbedTime;
		return s.climbedTime > 0 && since >= 0 && since < RUN_ON_TIME && (at - s.climbedAt).Length2D() < 256.0f &&
			std::fabs(at.z - s.climbedAt.z) < 64.0f;
	}

	// by the upper end of a ladder the bots know
	bool NearLadderTop(const Vector& at)
	{
		for (const std::pair<int, int>& way : s_ladderWays)
			if (Usable(way.first) && Usable(way.second) &&
				waypoints[way.second].origin.z > waypoints[way.first].origin.z &&
				(at - waypoints[way.second].origin).Length2D() < 400.0f &&
				std::fabs(at.z - waypoints[way.second].origin.z) < 64.0f)
				return true;
		return false;
	}

	// writes down every way down from a ladder's top or soon after a climb: how he went
	void LogDrop(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const Vector pos = pev->origin;
		const bool bDead = pev->deadflag != DEAD_NO || pev->health <= 0;
		const bool bLand = (pev->flags & FL_ONGROUND) != 0 || pev->waterlevel > 1;
		if (!bDead && pev->movetype != MOVETYPE_WALK)
		{
			s.bFalling = s.bFloorSeen = false; // on a ladder
			return;
		}
		if (!bDead && !bLand)
		{
			if (!s.bFalling && s.bFloorSeen)
			{
				s.bFalling = true;
				s.fallMode = s.mode;
				s.fallJumpA = s.jumpA;
				s.bFallEnemy = pBot->m_pEnemy != nullptr;
				s.bFallJump = pev->velocity.z > 100.0f;
				s.fallPrev = pBot->m_iPrevWaypointIndex;
				s.fallTo = pBot->m_iCurrentWaypointIndex;
			}
			else if (s.bFalling && pev->velocity.z > 100.0f)
				s.bFallJump = true;
			return;
		}
		const float since = gpGlobals->time - s.climbedTime;
		const bool bAfter = s.climbedTime > 0 && since >= 0 && since < 60.0f;
		if (s.bFalling && s.fallFrom.z - pos.z >= 64.0f && (bAfter || NearLadderTop(s.fallFrom)))
		{
			const char* how = s.fallMode == NAV_JUMP ? (s.fallJumpA >= 0 ? "learned jump" : "trial jump") :
				s.fallMode == NAV_DIRECT ? "straight run" : s.fallMode == NAV_COMBAT ? "grab in a fight" :
				s.fallMode == NAV_RUNON ? "run after a ladder" : s.fallMode == NAV_LIFT ? "lift" : s.fallMode == NAV_IDLE ? "usual walking" : "ladder";
			char after[40] = "no climb before";
			if (bAfter)
				snprintf(after, sizeof(after), "%.0f s after a climb", since);
			char text[256];
			snprintf(text, sizeof(text), "ladder down: %s %.0f %.0f %.0f -> %.0f %.0f %.0f, by %s%s, %s, %s, health lost %.0f%s",
				pBot->m_szBotName, s.fallFrom.x, s.fallFrom.y, s.fallFrom.z, pos.x, pos.y, pos.z, how,
				s.bFallJump ? " (jumped)" : " (no jump)", s.bFallEnemy ? "fighting" : "no enemy", after,
				std::max(0.0f, s.fallHealth - std::max(0.0f, pev->health)), bDead ? ", died" : "");
			Log(text);
			if (s.fallPrev >= 0 && s.fallPrev < num_waypoints && s.fallTo >= 0 && s.fallTo < num_waypoints)
			{
				const Vector a = waypoints[s.fallPrev].origin, b = waypoints[s.fallTo].origin;
				snprintf(text, sizeof(text), "  on the way %.0f %.0f %.0f -> %.0f %.0f %.0f%s", a.x, a.y, a.z, b.x, b.y, b.z,
					Linked(s.fallPrev, s.fallTo) ? "" : " (no link)");
				Log(text);
			}
		}
		s.bFalling = false;
		s.bFloorSeen = !bDead;
		s.fallFrom = pos;
		s.fallHealth = pev->health;
	}

	void EndClimb(CBot* pBot, NavState& s, const bool bDone)
	{
		if (bDone)
			s_climbs++;
		else
		{
			NavLinkFailed(pBot, s.climbA, s.climbB);
			s.ladderRest = gpGlobals->time + 20.0f;
			char text[200];
			const Vector v = pBot->pev->origin;
			snprintf(text, sizeof(text), "bot gave up on a ladder at %.0f %.0f %.0f", v.x, v.y, v.z);
			Log(text);
		}
		StopWalking(pBot, s);
		s.ladder = s.climbA = s.climbB = -1;
		s.node = -1;
	}

	void Climb(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		if (s.ladder < 0 || s.ladder >= static_cast<int>(s_ladders.size()) || !Usable(s.climbA) || !Usable(s.climbB))
		{
			EndClimb(pBot, s, false);
			return;
		}
		const edict_t* e = s_ladders[s.ladder];
		const Vector a = waypoints[s.climbA].origin, b = waypoints[s.climbB].origin, pos = pev->origin;
		const bool bUp = b.z > a.z;
		const bool bOn = pev->movetype == MOVETYPE_FLY;
		const bool bFloor = (pev->flags & FL_ONGROUND) != 0;
		s.anchor = pos; // slow going is not being stuck
		s.anchorTime = now;
		s.node = -1;

		// off the ladder on to the floor at the right height; after another way out it
		// does not have to be the human's spot
		if (s.bWasOn && !bOn && bFloor && std::fabs(pos.z - b.z) <= 30.0f &&
			((pos - b).Length2D() < 56.0f || (s.exitTry > 0 && BoxDistance(e, pos) > 20.0f)))
		{
			EndClimb(pBot, s, true);
			if (bUp)
				RunOn(pBot, s, LadderFront(e, a) * -1.0f);
			return;
		}
		if (std::fabs(pos.z - s.bestZ) > 12.0f)
		{
			s.bestZ = pos.z;
			s.zTime = now;
		}
		if (now > s.deadline || now - s.zTime > 4.0f)
		{
			EndClimb(pBot, s, false);
			return;
		}
		const bool bThere = bUp ? pos.z >= b.z + 2.0f : pos.z <= b.z + 4.0f;
		const Vector face = LadderFront(e, bUp ? a : b) * -1.0f;
		if (bUp && (s.exitTime != 0 || (bOn && bThere)))
		{
			if (pos.z >= b.z - 30.0f)
			{
				s.bWasOn = true;
				s.zTime = now; // the height stays while he tries his ways out
				s.deadline = std::max(s.deadline, now + 2.0f);
				if (!GetOff(pBot, s, &b, face))
					EndClimb(pBot, s, false);
				return;
			}
			// fallen back: up again, and the next way out
			s.exitTime = 0;
			s.exitTry++;
			s.bWasOn = false;
			s.bLined = false;
			s.deadline = now + (b.z - pos.z) / 80.0f + 8.0f;
			if (s.exitTry > 3)
			{
				EndClimb(pBot, s, false);
				return;
			}
		}
		if (bOn)
		{
			s.bWasOn = true;
			if (bThere && !bFloor)
				OnLadderGo(pBot, face, LadderKeys(face, b - pos));
			else
			{
				// down: back; at the bottom this also steps him off the ladder
				OnLadderGo(pBot, face, bUp ? IN_FORWARD : IN_BACK);
				if (!bThere)
					KeepMiddle(pBot, e, face);
			}
			return;
		}
		if (s.bWasOn && (bThere || std::fabs(pos.z - b.z) <= 30.0f))
		{
			Climbing(pBot, b - pos, 0); // off it, on to the landing
			return;
		}
		// not on it yet: somebody coming the other way has it first
		for (int i = 1; i <= gpGlobals->maxClients; i++)
		{
			const NavState& o = s_state[i];
			if (i != ENTINDEX(pBot->m_pEdict) && o.mode == NAV_CLIMB && o.ladder == s.ladder && o.bWasOn &&
				now - o.lastFrame < 0.5f && Usable(o.climbA) && Usable(o.climbB) &&
				(waypoints[o.climbB].origin.z > waypoints[o.climbA].origin.z) != bUp)
			{
				Stand(pBot);
				s.zTime = now;
				return;
			}
		}
		// from below he lines up in front; from above he backs to it
		if (bUp)
			Climbing(pBot, LineUp(s, e, face * -1.0f, pos), 0);
		else
			BackDown(pBot, e, face);
	}

	// his way goes over a ladder and he is where it begins
	bool StartClimb(CBot* pBot, NavState& s)
	{
		const int to = pBot->m_iCurrentWaypointIndex;
		const float now = gpGlobals->time;
		if (to < 0 || (s.ladderRest > now && s.ladderRest < now + 21.0f) || !(pBot->pev->flags & FL_ONGROUND))
			return false;
		for (const std::pair<int, int>& way : s_ladderWays)
		{
			if (way.second != to || !Usable(way.first) || !Usable(way.second))
				continue;
			const Vector a = waypoints[way.first].origin, pos = pBot->pev->origin;
			if ((pos - a).Length2D() > 56.0f || std::fabs(pos.z - a.z) > 40.0f)
				continue;
			const int ladder = LadderOfWay(a, waypoints[way.second].origin);
			if (ladder == -1)
				continue;
			StopWalking(pBot, s);
			s.mode = NAV_CLIMB;
			s.ladder = ladder;
			s.climbA = way.first;
			s.climbB = way.second;
			s.bWasOn = false;
			s.bLined = false;
			s.exitTry = 0;
			s.exitTime = 0;
			s.bestZ = pos.z;
			s.zTime = now;
			s.deadline = now + std::fabs(waypoints[way.second].origin.z - a.z) / 80.0f + 8.0f;
			Climb(pBot, s);
			return true;
		}
		return false;
	}

	// in deep water: to the nearest ladder that leads up, and up it
	bool Swim(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		const bool bOn = pev->movetype == MOVETYPE_FLY;
		const bool bFloor = (pev->flags & FL_ONGROUND) != 0;
		if (s.mode != NAV_SWIM)
		{
			if (pev->waterlevel < 2 || s.mode == NAV_CLIMB || s.mode == NAV_LEARN || s.mode == NAV_JUMP)
				return false;
			int best = -1;
			float bestDist = 1e9f;
			for (size_t k = 0; k < s_ladders.size(); k++)
			{
				const edict_t* e = s_ladders[k];
				if (e->v.absmax.z < pos.z + 24.0f || (static_cast<int>(k) == s.badLadder && s.badTill > now))
					continue;
				TraceResult tr;
				UTIL_TraceLine(pos, Middle(e) + LadderFront(e, pos) * 20.0f, ignore_monsters, pBot->m_pEdict, &tr);
				// one he can't see counts as far away
				const float d = BoxDistance(e, pos) + (tr.flFraction >= 1.0f ? 0.0f : 600.0f);
				if (d < bestDist)
				{
					best = static_cast<int>(k);
					bestDist = d;
				}
			}
			if (best == -1)
				return false;
			StopWalking(pBot, s);
			s.mode = NAV_SWIM;
			s.ladder = best;
			s.bWasOn = false;
			s.bLined = false;
			s.exitTry = 0;
			s.exitTime = 0;
			s.deadline = now + 25.0f;
		}
		if (s.ladder < 0 || s.ladder >= static_cast<int>(s_ladders.size()))
		{
			StopWalking(pBot, s);
			return false;
		}
		if (pev->waterlevel < 2 && !bOn && bFloor)
		{
			StopWalking(pBot, s); // out of the water
			return false;
		}
		if (now > s.deadline)
		{
			s.badLadder = s.ladder; // try another
			s.badTill = now + 40.0f;
			StopWalking(pBot, s);
			return false;
		}
		const edict_t* e = s_ladders[s.ladder];
		const Vector middle = Middle(e);
		s.anchor = pos;
		s.anchorTime = now;
		s.node = -1;
		// the side he came from; once on it, the face he is on
		const Vector front = LadderFront(e, pos);
		if (bOn && !s.bWasOn)
			s.target = front;
		if (bOn)
			s.bWasOn = true;
		const Vector face = s.bWasOn ? s.target * -1.0f : front * -1.0f;
		if (s.bWasOn)
		{
			// where a human got off this ladder at the top
			const Vector* shown = nullptr;
			float top = e->v.absmax.z - 4.0f;
			for (const std::pair<int, int>& way : s_ladderWays)
			{
				if (!Usable(way.first) || !Usable(way.second))
					continue;
				const Vector& a = waypoints[way.first].origin;
				const Vector& b = waypoints[way.second].origin;
				if (b.z > a.z && b.z > pos.z - 48.0f && LadderOfWay(a, b) == s.ladder)
				{
					shown = &b;
					top = b.z + 2.0f;
					break;
				}
			}
			if (s.exitTime != 0 ? pos.z >= top - 40.0f : bOn && pos.z >= top)
			{
				if (!GetOff(pBot, s, shown, face))
				{
					s.badLadder = s.ladder;
					s.badTill = now + 40.0f;
					StopWalking(pBot, s);
				}
				return true;
			}
			if (s.exitTime != 0)
			{
				s.exitTime = 0; // fallen back: the next way out
				s.exitTry++;
				s.bWasOn = bOn;
			}
		}
		if (bOn)
		{
			OnLadderGo(pBot, face, IN_FORWARD);
			KeepMiddle(pBot, e, face);
			return true;
		}
		if (s.bWasOn)
		{
			Climbing(pBot, face, -45.0f);
			return true;
		}
		const Vector level = LineUp(s, e, front, pos);
		const float z = std::max(e->v.absmin.z + 8.0f, std::min(pos.z + 16.0f, e->v.absmax.z));
		const float flat = s.bLined ? (middle - pos).Length2D() : level.Length2D();
		const float pitch = -std::atan2(z - pos.z, std::max(flat, 1.0f)) * 180.0f / 3.14159265f;
		Climbing(pBot, level, pitch);
		return true;
	}

	// a way between a new point and the points one can walk to straight from it, so that
	// it is not a dead end. Not confirmed: the bots can block it
	void JoinPoint(const int index)
	{
		const Vector a = waypoints[index].origin;
		std::vector<std::pair<float, int>> near;
		for (int i = 0; i < num_waypoints; i++)
		{
			const float d = (waypoints[i].origin - a).Length();
			if (i != index && Usable(i) && HasWay(i) && d <= 250.0f && std::fabs(waypoints[i].origin.z - a.z) <= 18.0f)
				near.push_back(std::make_pair(d, i));
		}
		std::sort(near.begin(), near.end());
		int made = 0;
		for (size_t k = 0; k < near.size() && made < 3; k++)
		{
			const int other = near[k].second;
			const Vector b = waypoints[other].origin;
			if (!CanWalkStraight(a, b, nullptr) || !CanWalkStraight(b, a, nullptr))
				continue;
			for (const std::pair<int, int>& l : { std::make_pair(index, other), std::make_pair(other, index) })
				if (!Linked(l.first, l.second) && !s_blocked.count(l) && !ShaftWay(l.first, l.second))
				{
					Link(l.first, l.second);
					if (!s_botPoint[l.first] && !s_botPoint[l.second])
						s_botLinks.insert(l);
					s_dirty = true;
				}
			made++;
		}
	}

	// the point of a ladder's end: one that is there, or a new one of the bots (.rcb)
	int LadderPoint(const Vector& v, const int ignore)
	{
		int point = PointHere(v, 40.0f, ignore, nullptr);
		if (point == -1 && (point = AddBotPoint(v, 0)) != -1)
			s_dirty = true;
		if (point != -1 && !HasWay(point))
			JoinPoint(point);
		return point;
	}

	// a bot has got up a ladder nobody has shown: a way both directions, not confirmed
	void LearnedLadder(const int ladder, const Vector& foot, const Vector& landing)
	{
		const int from = LadderPoint(foot, -1);
		const int to = from == -1 ? -1 : LadderPoint(landing, from);
		if (to == -1 || LadderOfWay(waypoints[from].origin, waypoints[to].origin) != ladder)
			return;
		for (const std::pair<int, int>& l : { std::make_pair(from, to), std::make_pair(to, from) })
		{
			if (s_blocked.count(l))
				continue;
			if (!Linked(l.first, l.second))
			{
				Link(l.first, l.second);
				if (!s_botPoint[l.first] && !s_botPoint[l.second])
					s_botLinks.insert(l);
			}
			s_ladderWays.insert(l);
			s_dirty = true;
		}
		s_learned++;
		char text[200];
		snprintf(text, sizeof(text), "bot learned a ladder: %.0f %.0f %.0f -> %.0f %.0f %.0f",
			waypoints[from].origin.x, waypoints[from].origin.y, waypoints[from].origin.z,
			waypoints[to].origin.x, waypoints[to].origin.y, waypoints[to].origin.z);
		Log(text);
	}

	void EndLearn(CBot* pBot, NavState& s)
	{
		s.ladderRest = gpGlobals->time + 20.0f;
		StopWalking(pBot, s);
		s.ladder = -1;
		s.node = -1;
	}

	// up a ladder nobody has shown: in front of it, up, then ahead, right or left
	void Learn(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		if (s.ladder < 0 || s.ladder >= static_cast<int>(s_ladders.size()))
		{
			EndLearn(pBot, s);
			return;
		}
		const edict_t* e = s_ladders[s.ladder];
		const Vector pos = pev->origin;
		const bool bOn = pev->movetype == MOVETYPE_FLY;
		const bool bFloor = (pev->flags & FL_ONGROUND) != 0;
		s.anchor = pos;
		s.anchorTime = now;
		s.node = -1;

		if (!s.bWasOn && !bOn && bFloor)
			s.climbFrom = pos; // where he gets on
		if (s.bWasOn && !bOn && bFloor && pos.z - s.climbFrom.z > 40.0f)
		{
			const int ladder = s.ladder;
			EndLearn(pBot, s);
			RunOn(pBot, s, LadderFront(e, s.climbFrom) * -1.0f);
			s.newLadder = ladder;
			s.newFoot = s.climbFrom;
			return;
		}
		if (std::fabs(pos.z - s.bestZ) > 12.0f)
		{
			s.bestZ = pos.z;
			s.zTime = now;
		}
		const Vector front = LadderFront(e, s.bWasOn ? s.climbFrom : pos);
		const Vector face = front * -1.0f;
		if (now > s.deadline || (s.exitTime == 0 && now - s.zTime > 4.0f))
		{
			s_learnFails[s.ladder].insert(pBot->m_szBotName);
			EndLearn(pBot, s);
			return;
		}
		if (bOn)
			s.bWasOn = true;
		const float top = e->v.absmax.z - 4.0f;
		// at the top, or no higher for a while: look for the way off
		if (s.exitTime != 0 || (bOn && (pos.z >= top || (pos.z - s.climbFrom.z > 64.0f && now - s.zTime > 1.0f))))
		{
			if (s.exitTime != 0 && pos.z < s.bestZ - 48.0f)
			{
				s.exitTime = 0; // fallen back: the next way off
				s.exitTry++;
				return;
			}
			if (!GetOff(pBot, s, nullptr, face))
			{
				s_learnFails[s.ladder].insert(pBot->m_szBotName);
				EndLearn(pBot, s);
			}
			return;
		}
		if (bOn)
		{
			OnLadderGo(pBot, face, IN_FORWARD);
			KeepMiddle(pBot, e, face);
		}
		else if (s.bWasOn)
			Climbing(pBot, face, -45.0f);
		else
			Climbing(pBot, LineUp(s, e, front, pos), 0);
	}

	// a ladder nearby that leads up and that nobody has gone up yet: have a try
	bool StartLearn(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		if (s.ladderRest > now && s.ladderRest < now + 21.0f)
			return false;
		for (int k = 0; k < static_cast<int>(s_ladders.size()); k++)
		{
			const edict_t* e = s_ladders[k];
			if (e->v.absmin.z > pos.z || e->v.absmin.z < pos.z - 100.0f || e->v.absmax.z < pos.z + 48.0f ||
				BoxDistance(e, pos) > LEARN_RANGE)
				continue;
			const auto it = s.tried.find(k);
			if (it != s.tried.end() && now >= it->second && now - it->second < LEARN_REST)
				continue;
			const auto fails = s_learnFails.find(k);
			if (fails != s_learnFails.end() && fails->second.size() >= BOTS_TO_BLOCK)
				continue;
			bool bTaken = false;
			for (const NavState& o : s_state)
				if (&o != &s && (o.mode == NAV_LEARN || o.mode == NAV_CLIMB) && o.ladder == k &&
					now - o.lastFrame < 0.5f)
					bTaken = true;
			if (bTaken)
				continue;
			bool bKnown = false;
			for (const std::pair<int, int>& way : s_ladderWays)
				if (Usable(way.first) && Usable(way.second) &&
					waypoints[way.second].origin.z > waypoints[way.first].origin.z &&
					LadderOfWay(waypoints[way.first].origin, waypoints[way.second].origin) == k)
				{
					bKnown = true;
					break;
				}
			if (bKnown)
				continue;
			const Vector front = LadderFront(e, pos), half = (e->v.absmax - e->v.absmin) * 0.5f;
			Vector spot = Middle(e) + front * ((std::fabs(front.x) > 0 ? half.x : half.y) + 30.0f);
			spot.z = pos.z;
			if (!CanWalkStraight(pos, spot, pBot->m_pEdict))
				continue;
			StopWalking(pBot, s);
			s.tried[k] = now;
			s.mode = NAV_LEARN;
			s.ladder = k;
			s.climbFrom = pos;
			s.bWasOn = false;
			s.bLined = false;
			s.exitTry = 0;
			s.exitTime = 0;
			s.bestZ = pos.z;
			s.zTime = now;
			s.deadline = now + (spot - pos).Length2D() / 150.0f + (e->v.absmax.z - pos.z) / 80.0f + 10.0f;
			Learn(pBot, s);
			return true;
		}
		return false;
	}

	// something in the way that a step does not get over; returns how far, or -1
	float ObstacleAhead(const Vector& pos, const Vector& dir, const float distance, edict_t* pIgnore)
	{
		TraceResult tr;
		const Vector up(0, 0, 18);
		(*g_engfuncs.pfnTraceHull)(pos + up, pos + up + dir * distance, 1 /*ignore monsters*/, human_hull, pIgnore, &tr);
		if (tr.fStartSolid || tr.flFraction >= 1.0f ||
			(tr.pHit != nullptr && std::strncmp(STRING(tr.pHit->v.classname), "func_door", 9) == 0))
			return -1.0f;
		return distance * tr.flFraction;
	}

	// room for a ducked player to fly this far, as high as a jump takes him
	bool JumpRoom(const Vector& pos, const Vector& dir, const float distance, edict_t* pIgnore)
	{
		TraceResult tr;
		const Vector a = pos + Vector(0, 0, JUMP_HIGH - 18.0f);
		(*g_engfuncs.pfnTraceHull)(a, a + dir * distance, 1 /*ignore monsters*/, head_hull, pIgnore, &tr);
		return !tr.fStartSolid && tr.flFraction >= 1.0f;
	}

	// the floor under a spot ahead, relative to his feet; false: none, too deep or deadly
	bool FloorAhead(const Vector& pos, const Vector& dir, const float distance, edict_t* pIgnore, float& height)
	{
		TraceResult tr;
		const Vector p = pos + dir * distance + Vector(0, 0, JUMP_HIGH - 18.0f);
		UTIL_TraceLine(p, p - Vector(0, 0, JUMP_HIGH + 18.0f + JUMP_DEEP), ignore_monsters, pIgnore, &tr);
		if (tr.fStartSolid || tr.flFraction >= 1.0f)
			return false;
		const int contents = POINT_CONTENTS(tr.vecEndPos + Vector(0, 0, 1));
		height = tr.vecEndPos.z - (pos.z - 36.0f);
		return contents != CONTENTS_LAVA && contents != CONTENTS_SLIME;
	}

	// is there something this way that only a jump may get him to: up on a box, over a
	// fence, over a gap or down from an edge
	bool JumpWorth(const Vector& pos, const Vector& dir, edict_t* pIgnore)
	{
		float height = 0;
		const float wall = ObstacleAhead(pos, dir, 64.0f, pIgnore);
		if (wall >= 0)
		{
			for (const float extra : { 24.0f, 48.0f })
				if (JumpRoom(pos, dir, wall + extra, pIgnore) &&
					FloorAhead(pos, dir, wall + extra, pIgnore, height) && height > 18.0f && height <= JUMP_HIGH)
					return true;
			return JumpRoom(pos, dir, wall + 80.0f, pIgnore) &&
				FloorAhead(pos, dir, wall + 80.0f, pIgnore, height) && height <= 18.0f;
		}
		for (float d = 24.0f; d <= 72.0f; d += 16.0f)
			if (EdgeAhead(pos, dir, d, pIgnore))
				return JumpRoom(pos, dir, d + 64.0f, pIgnore) && FloorAhead(pos, dir, d + 64.0f, pIgnore, height);
		return false;
	}

	void EndJump(CBot* pBot, NavState& s)
	{
		s.nextJump = gpGlobals->time + RANDOM_FLOAT(2.0f, 6.0f);
		StopWalking(pBot, s);
		s.jumpA = s.jumpB = -1;
		s.node = -1;
		s.bGround = false;
		s.offGround = 0;
	}

	// a jump that did not work: against the link, or against that place and direction
	void JumpFailed(CBot* pBot, NavState& s)
	{
		if (s.jumpA >= 0)
		{
			NavLinkFailed(pBot, s.jumpA, s.jumpB);
		}
		else
			s_jumpFails[s.jumpKey].insert(pBot->m_szBotName);
		EndJump(pBot, s);
	}

	// a new jump has worked: points where he got off the ground and landed, one way
	void LearnedJump(const Vector& takeoff, const Vector& landing)
	{
		int from = PointHere(takeoff, 24.0f, -1, nullptr);
		if (from == -1)
			from = NewPoint(takeoff, nullptr, false);
		if (from == -1)
			return;
		int to = PointHere(landing, 32.0f, from, nullptr);
		if (to == -1)
			to = NewPoint(landing, nullptr, false);
		if (to == -1 || to == from || ShaftWay(from, to))
			return;
		const std::pair<int, int> link(from, to);
		if (s_blocked.count(link) || s_jumpWays.count(link) || s_confirmed.count(link))
			return;
		if (!HasWay(to))
			JoinPoint(to);
		// walking to the takeoff point and from it
		if (!HasWay(from))
			JoinPoint(from);
		if (!Linked(from, to))
		{
			Link(from, to);
			if (!s_botPoint[from] && !s_botPoint[to])
				s_botLinks.insert(link);
		}
		s_jumpWays.insert(link);
		s_dirty = true;
		s_jumpsLearned++;
		char text[200];
		snprintf(text, sizeof(text), "bot learned a jump: %.0f %.0f %.0f -> %.0f %.0f %.0f",
			waypoints[from].origin.x, waypoints[from].origin.y, waypoints[from].origin.z,
			waypoints[to].origin.x, waypoints[to].origin.y, waypoints[to].origin.z);
		Log(text);
	}

	const float JUMP_HURT = 20.0f; // a jump that costs him less than this is a good one
	const float PROVE_TIME = 2.0f, PROVE_PATH = 128.0f;

	// a new jump counts only if he then runs on the level without falling or jumping down
	void Prove(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		if (pev->flags & FL_ONGROUND)
			s.airSince = 0;
		else if (s.airSince == 0)
			s.airSince = now;
		if (pos.z < s.landing.z - 32.0f || (s.airSince != 0 && now - s.airSince > 0.35f) || OnMover(pev))
		{
			JumpFailed(pBot, s);
			return;
		}
		s.provedPath += (pos - s.provePos).Length2D();
		s.provePos = pos;
		const float left = (s.target - pos).Length2D();
		if (left < s.bestDist - 8.0f)
		{
			s.bestDist = left;
			s.progressTime = now;
		}
		const bool bStopped = now - s.progressTime > 0.7f;
		bool bNoWay = false;
		if (left < 48.0f || bStopped)
			bNoWay = !NextLeg(pBot, s, bStopped ? Vector(-s.runDir.y, s.runDir.x, 0) : s.runDir);
		if (bNoWay || now - s.jumpTime >= PROVE_TIME)
		{
			if (s.provedPath >= PROVE_PATH)
			{
				LearnedJump(s.jumpFrom, s.landing);
				EndJump(pBot, s);
			}
			else
				JumpFailed(pBot, s);
			return;
		}
		StrafeTo(pBot, s.target);
	}

	// run, jump, duck in the air, land; what he has lost or gained decides
	void Jumping(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		const bool bFloor = (pev->flags & FL_ONGROUND) != 0;
		s.anchor = pos;
		s.anchorTime = now;
		s.node = -1;

		if (s.jumpHealth - pev->health >= JUMP_HURT || pev->health <= 0)
		{
			// hurt by somebody just now: that says nothing about the jump
			if (pev->euser3 != nullptr && pev->fuser3 > now + 9.0f)
				EndJump(pBot, s);
			else
				JumpFailed(pBot, s);
			return;
		}
		if (now > s.deadline || pev->waterlevel > 1 || pev->movetype != MOVETYPE_WALK)
		{
			JumpFailed(pBot, s);
			return;
		}
		if (s.jumpPhase == JUMP_APPROACH)
		{
			const float left = (s.jumpFrom - pos).Length2D();
			if (left > 12.0f && !(left <= 24.0f && now - s.jumpTime > 1.0f))
			{
				Climbing(pBot, s.jumpFrom - pos, 0);
				return;
			}
			s.jumpPhase = JUMP_RUN;
			s.jumpTime = now;
		}
		if (s.jumpPhase == JUMP_RUN)
		{
			Climbing(pBot, s.jumpDir, 0);
			const float soon = pev->velocity.Length2D() * 0.1f + 8.0f;
			if (bFloor && (ObstacleAhead(pos, s.jumpDir, soon, pBot->m_pEdict) >= 0 ||
				EdgeAhead(pos, s.jumpDir, 18.0f, pBot->m_pEdict) || (pos - s.jumpFrom).Length2D() >= 64.0f ||
				now - s.jumpTime > 0.8f))
			{
				pev->button |= IN_JUMP; // the duck comes after, or it would be a long jump
				s.jumpPhase = JUMP_AIR;
				s.jumpTime = now;
				s.bAirborne = false;
			}
			return;
		}
		if (s.jumpPhase == JUMP_AIR)
		{
			Climbing(pBot, s.jumpDir, 0);
			if (!bFloor)
				s.bAirborne = true;
			if (!s.bAirborne && now - s.jumpTime > 0.3f)
			{
				JumpFailed(pBot, s);
				return;
			}
			if (!s.bAirborne || !bFloor)
			{
				pev->button |= IN_DUCK;
				return;
			}
			s.jumpPhase = JUMP_LANDED;
			s.jumpTime = now;
		}
		if (s.jumpPhase == JUMP_PROVE)
		{
			Prove(pBot, s);
			return;
		}
		// landed: stand up and see where he is
		Stand(pBot);
		if (now - s.jumpTime < 0.5f || !bFloor)
			return;
		if (pev->flags & FL_DUCKING)
		{
			if (now - s.jumpTime > 1.2f)
				JumpFailed(pBot, s); // no room to stand there
			return;
		}
		if (s.jumpA >= 0)
		{
			const Vector to = waypoints[s.jumpB].origin;
			if ((pos - to).Length2D() <= 64.0f && std::fabs(pos.z - to.z) <= 32.0f)
			{
				s_jumps++;
				EndJump(pBot, s);
			}
			else
				JumpFailed(pBot, s);
			return;
		}
		// somewhere else, and not a place he could simply have walked to
		if ((std::fabs(pos.z - s.jumpFrom.z) > 18.0f || (pos - s.jumpFrom).Length2D() >= 48.0f) &&
			!OnMover(pev) && !CanWalkStraight(s.jumpFrom, pos, pBot->m_pEdict))
		{
			s.landing = s.provePos = pos;
			s.provedPath = 0;
			s.airSince = 0;
			s.jumpPhase = JUMP_PROVE;
			s.jumpTime = now;
			s.deadline = now + PROVE_TIME + 2.0f;
			if (!NextLeg(pBot, s, s.jumpDir))
				JumpFailed(pBot, s); // nowhere to run from there
		}
		else
			JumpFailed(pBot, s);
	}

	void BeginJump(CBot* pBot, NavState& s, const Vector& from, Vector dir, const int phase)
	{
		StopWalking(pBot, s);
		s.mode = NAV_JUMP;
		s.jumpFrom = from;
		dir.z = 0;
		s.jumpDir = dir.Normalize();
		s.jumpPhase = phase;
		s.jumpHealth = pBot->pev->health;
		s.jumpTime = gpGlobals->time;
		s.bAirborne = false;
		s.deadline = gpGlobals->time + 6.0f;
		Jumping(pBot, s);
	}

	// his way goes over a jump and he is where it begins
	bool StartJump(CBot* pBot, NavState& s)
	{
		const int to = pBot->m_iCurrentWaypointIndex;
		entvars_t* pev = pBot->pev;
		if (to < 0 || !(pev->flags & FL_ONGROUND) || (pev->flags & FL_DUCKING))
			return false;
		for (const std::pair<int, int>& way : s_jumpWays)
		{
			if (way.second != to || !Usable(way.first) || !Usable(way.second) || s_blocked.count(way))
				continue;
			const Vector a = waypoints[way.first].origin;
			if ((pev->origin - a).Length2D() > 48.0f || std::fabs(pev->origin.z - a.z) > 24.0f)
				continue;
			if (OffLadder(s, a) && waypoints[way.second].origin.z < a.z - 32.0f)
				continue;
			s.jumpA = way.first;
			s.jumpB = way.second;
			BeginJump(pBot, s, a, waypoints[way.second].origin - a, JUMP_APPROACH);
			return true;
		}
		return false;
	}

	// where walking stops, now and then try a jump nobody has made yet
	bool TryJump(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		if ((s.nextJump > now && s.nextJump < now + 7.0f) || OffLadder(s, pos))
			return false;
		s.nextJump = now + 1.0f;
		const int first = RANDOM_LONG(0, 7);
		for (int n = 0; n < 8; n++)
		{
			const int k = (first + n) % 8;
			const float angle = k * 45.0f * 3.14159265f / 180.0f;
			const Vector dir(std::cos(angle), std::sin(angle), 0);
			char key[80];
			snprintf(key, sizeof(key), "%d %d %d %d", static_cast<int>(std::floor(pos.x / 48.0f)),
				static_cast<int>(std::floor(pos.y / 48.0f)), static_cast<int>(std::floor(pos.z / 48.0f)), k);
			const auto it = s.jumped.find(key);
			if (it != s.jumped.end() && now >= it->second && now - it->second < JUMP_REST)
				continue;
			const auto fails = s_jumpFails.find(key);
			if (fails != s_jumpFails.end() && fails->second.size() >= BOTS_TO_BLOCK)
				continue;
			bool bKnown = false;
			for (const std::pair<int, int>& way : s_jumpWays)
			{
				if (!Usable(way.first) || !Usable(way.second) || (waypoints[way.first].origin - pos).Length() > 64.0f)
					continue;
				Vector d = waypoints[way.second].origin - waypoints[way.first].origin;
				d.z = 0;
				if (DotProduct(d.Normalize(), dir) > 0.8f)
				{
					bKnown = true;
					break;
				}
			}
			if (bKnown || !JumpWorth(pos, dir, pBot->m_pEdict))
				continue;
			s.jumped[key] = now;
			s.jumpKey = key;
			s.jumpA = s.jumpB = -1;
			s_jumpTries++;
			BeginJump(pBot, s, pos, dir, JUMP_RUN);
			return true;
		}
		return false;
	}

	bool InBoxes(const char* classname, const char* targetname, const Vector& v, const float more)
	{
		edict_t* e = nullptr;
		while (!FNullEnt(e = FIND_ENTITY_BY_STRING(e, "targetname", targetname)))
			if (!std::strcmp(STRING(e->v.classname), classname) &&
				v.x > e->v.absmin.x - more && v.x < e->v.absmax.x + more &&
				v.y > e->v.absmin.y - more && v.y < e->v.absmax.y + more &&
				v.z > e->v.absmin.z - more && v.z < e->v.absmax.z + more)
				return true;
		return false;
	}

	// out of reach of the strike and clear of the bunker's doors
	bool Sheltered(const Vector& v)
	{
		if (s_strikeButton == nullptr)
			return false;
		const Vector near = s_info.bHasShelter ? s_info.shelter : Middle(s_strikeButton);
		return (near - v).Length() < s_info.radius &&
			!InBoxes("trigger_hurt", s_info.danger.c_str(), v, 24.0f) && !InBoxes("func_door", "bunker_maindoor", v, 40.0f);
	}

	using MapEntity = std::map<std::string, std::string>;

	// the entities as the map file has them: only there is it seen what a multi_manager turns on
	std::vector<MapEntity> ReadMapEntities()
	{
		std::vector<MapEntity> out;
		char path[128];
		snprintf(path, sizeof(path), "maps/%s.bsp", STRING(gpGlobals->mapname));
		int length = 0;
		byte* file = (*g_engfuncs.pfnLoadFileForMe)(path, &length);
		if (file == nullptr)
			return out;
		int lump[2] = { 0, 0 }; // offset and size of the entity text, right after the version
		if (length > 12)
			std::memcpy(lump, file + 4, sizeof(lump));
		if (lump[0] > 0 && lump[1] > 0 && lump[0] <= length && lump[1] <= length - lump[0])
		{
			const char* at = reinterpret_cast<const char*>(file) + lump[0];
			const char* end = at + lump[1];
			MapEntity entity;
			std::string key;
			bool bKey = false;
			for (; at < end && *at; at++)
			{
				if (*at == '{')
				{
					entity.clear();
					bKey = false;
				}
				else if (*at == '}')
					out.push_back(entity);
				else if (*at == '"')
				{
					const char* from = ++at;
					while (at < end && *at != '"')
						at++;
					const std::string word(from, at);
					if (bKey)
						entity[key] = word;
					else
						key = word;
					bKey = !bKey;
				}
			}
		}
		(*g_engfuncs.pfnFreeFile)(file);
		return out;
	}

	// a strike: one multi_manager sounds a siren and turns on a named hurt that kills
	bool StrikeFromMap(StrikeInfo& info)
	{
		const std::vector<MapEntity> all = ReadMapEntities();
		const auto get = [](const MapEntity& e, const char* key) {
			const auto it = e.find(key);
			return it == e.end() ? std::string() : it->second;
		};
		std::set<std::string> sirens, deadly;
		for (const MapEntity& e : all)
		{
			const std::string name = get(e, "targetname"), kind = get(e, "classname");
			if (name.empty())
				continue;
			std::string sound = get(e, "message");
			for (char& c : sound)
				c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
			if (kind == "ambient_generic" && (sound.find("siren") != std::string::npos ||
				sound.find("alarm") != std::string::npos || sound.find("klaxon") != std::string::npos))
				sirens.insert(name);
			if (kind == "trigger_hurt" && std::atof(get(e, "dmg").c_str()) >= 1000.0)
				deadly.insert(name);
		}
		for (const MapEntity& e : all)
		{
			if (get(e, "classname") != "multi_manager")
				continue;
			bool bSiren = false;
			std::string danger;
			float fall = 0;
			for (const auto& kv : e)
			{
				const std::string target = kv.first.substr(0, kv.first.find('#'));
				bSiren = bSiren || sirens.count(target) != 0;
				const float at = static_cast<float>(std::atof(kv.second.c_str()));
				if (deadly.count(target) != 0 && (danger.empty() || at < fall))
				{
					danger = target;
					fall = at;
				}
			}
			// a trap that kills at once gives nobody time to run
			if (bSiren && !danger.empty() && fall >= 10.0f)
			{
				info.manager = get(e, "targetname");
				info.danger = danger;
				info.fall = fall;
				return !info.manager.empty();
			}
		}
		return false;
	}

	// rcbot/strike/<map>.txt, any of the lines: manager NAME, danger NAME, fall SECONDS, radius UNITS, shelter X Y Z
	bool StrikeFromFile(StrikeInfo& info)
	{
		char path[128];
		snprintf(path, sizeof(path), "rcbot/strike/%s.txt", STRING(gpGlobals->mapname));
		int length = 0;
		byte* file = (*g_engfuncs.pfnLoadFileForMe)(path, &length);
		if (file == nullptr)
			return false;
		const std::string text(reinterpret_cast<const char*>(file), static_cast<size_t>(length));
		(*g_engfuncs.pfnFreeFile)(file);
		for (size_t from = 0; from < text.size();)
		{
			size_t to = text.find('\n', from);
			if (to == std::string::npos)
				to = text.size();
			const std::string line = text.substr(from, to - from);
			from = to + 1;
			char word[64];
			float x, y, z;
			if (std::sscanf(line.c_str(), "manager %63s", word) == 1)
				info.manager = word;
			else if (std::sscanf(line.c_str(), "danger %63s", word) == 1)
				info.danger = word;
			else if (std::sscanf(line.c_str(), "fall %f", &x) == 1)
				info.fall = x;
			else if (std::sscanf(line.c_str(), "radius %f", &x) == 1)
				info.radius = x;
			else if (std::sscanf(line.c_str(), "shelter %f %f %f", &x, &y, &z) == 3)
			{
				info.shelter = Vector(x, y, z);
				info.bHasShelter = true;
			}
		}
		return true;
	}

	bool IsTouchButton(const edict_t* e)
	{
		return !std::strncmp(STRING(e->v.classname), "trigger_", 8);
	}

	void FindStrike()
	{
		s_strikeButton = nullptr;
		s_buttonPoint = -1;
		s_shelters.clear();
		s_info = StrikeInfo();
		const bool bAuto = StrikeFromMap(s_info);
		const bool bFile = StrikeFromFile(s_info);
		if (s_info.manager.empty() || s_info.danger.empty() || s_info.fall <= 0)
		{
			Log("strike map: none");
			return;
		}
		// what starts it: a spot to walk into comes before a button to press
		for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++)
		{
			edict_t* e = INDEXENT(i);
			if (e == nullptr || e->free || !e->v.target || std::strcmp(STRING(e->v.target), s_info.manager.c_str()) != 0)
				continue;
			const char* kind = STRING(e->v.classname);
			if (!std::strcmp(kind, "trigger_multiple") || !std::strcmp(kind, "trigger_once"))
				s_strikeButton = e;
			else if (!std::strcmp(kind, "func_button") && (s_strikeButton == nullptr || !IsTouchButton(s_strikeButton)))
				s_strikeButton = e;
		}
		char text[240];
		snprintf(text, sizeof(text), "strike map: %s%s: manager %s, danger %s, falls in %.1f s, button %s",
			bAuto ? "found in the map" : "", bFile ? (bAuto ? ", changed by the file" : "from the file") : "",
			s_info.manager.c_str(), s_info.danger.c_str(), s_info.fall,
			s_strikeButton == nullptr ? "NOT FOUND" : STRING(s_strikeButton->v.classname));
		Log(text);
	}

	// ready to be pressed, going on, or neither; looked at twice a second
	void LookAtStrike()
	{
		const float now = gpGlobals->time;
		if (s_strikeLook > now && s_strikeLook < now + 1.0f)
			return;
		s_strikeLook = now + 0.5f;
		if (s_strikeButton == nullptr)
			return;
		int state = STRIKE_NONE;
		edict_t* e = nullptr;
		while (!FNullEnt(e = FIND_ENTITY_BY_STRING(e, "targetname", s_info.manager.c_str())))
			if (!std::strcmp(STRING(e->v.classname), "multi_manager") && e->v.nextthink > 0)
				state = STRIKE_ON; // the manager that runs the siren, the doors and the strike
		if (state == STRIKE_NONE && (IsTouchButton(s_strikeButton) ? s_strikeButton->v.nextthink <= now :
			RcrButtonReady(s_strikeButton)))
		{
			// the little door in front of it, where the map has one, must be open
			bool bDoor = false, bOpen = false;
			e = nullptr;
			while (!FNullEnt(e = FIND_ENTITY_BY_STRING(e, "targetname", "strike_ready_door")))
				if (!std::strncmp(STRING(e->v.classname), "func_door", 9))
				{
					bDoor = true;
					bOpen = bOpen || DoorAt(e, true);
				}
			if (!bDoor || bOpen)
				state = STRIKE_READY;
		}
		if (state != STRIKE_NONE && s_shelters.empty())
		{
			// the points of this moment: the button's and those of the bunker
			const Vector button = Middle(s_strikeButton) - Vector(0, IsTouchButton(s_strikeButton) ? 45.0f : 0.0f, 0);
			float best = 300.0f;
			for (int i = 0; i < num_waypoints; i++)
			{
				if (!Usable(i) || !HasWay(i))
					continue;
				const float d = (waypoints[i].origin - button).Length();
				if (d < best)
				{
					best = d;
					s_buttonPoint = i;
				}
				if (Sheltered(waypoints[i].origin))
					s_shelters.push_back(i);
			}
			// a bunker farther from the button than usual: look wider, once
			if (s_shelters.size() < 10 && s_info.radius < 1600.0f)
			{
				s_info.radius = 1600.0f;
				s_shelters.clear();
				for (int i = 0; i < num_waypoints; i++)
					if (Usable(i) && HasWay(i) && Sheltered(waypoints[i].origin))
						s_shelters.push_back(i);
			}
		}
		if (state != s_strike)
		{
			char text[160];
			snprintf(text, sizeof(text), "strike: %s, button point %d, bunker points %d",
				state == STRIKE_ON ? "siren" : state == STRIKE_READY ? "button ready" : "over", s_buttonPoint,
				static_cast<int>(s_shelters.size()));
			Log(text);
			if (state == STRIKE_ON)
			{
				s_strikeStart = now;
				s_strikeCounted = false;
				s_strikeSeen = 0;
			}
			if (state == STRIKE_NONE)
				s_shelters.clear();
			s_strike = state;
		}
		// halfway and just before the strike: who is not in the bunker yet and what he is at
		const float run = now - s_strikeStart;
		if (s_strike == STRIKE_ON && ((s_strikeSeen == 0 && run > s_info.fall * 0.5f) || (s_strikeSeen == 1 && run > s_info.fall - 7.0f)))
		{
			s_strikeSeen++;
			for (int i = 1; i <= gpGlobals->maxClients; i++)
			{
				edict_t* p = INDEXENT(i);
				CBot* pBot = p == nullptr || p->free ? nullptr : UTIL_GetBotPointer(p);
				if (pBot == nullptr || p->v.health <= 0 || p->v.deadflag != DEAD_NO || Sheltered(p->v.origin))
					continue;
				const NavState& s = StateOf(pBot);
				const int at = pBot->m_iCurrentWaypointIndex;
				char text[240];
				snprintf(text, sizeof(text), "strike late %.0f s: %s at %.0f %.0f %.0f, speed %.0f, to the bunker %.0f, mode %d, goal %d (shelter %d), point %d, enemy %s",
					run, pBot->m_szBotName, p->v.origin.x, p->v.origin.y, p->v.origin.z, p->v.velocity.Length2D(),
					s.shelter >= 0 ? (waypoints[s.shelter].origin - p->v.origin).Length() : -1.0f, static_cast<int>(s.mode),
					pBot->m_iWaypointGoalIndex, s.shelter, at, pBot->m_pEnemy ? STRING(pBot->m_pEnemy->v.netname) : "none");
				Log(text);
			}
		}
		// counted a second before the strike falls
		if (s_strike == STRIKE_ON && !s_strikeCounted && now - s_strikeStart > s_info.fall - 1.0f)
		{
			s_strikeCounted = true;
			int inside = 0, alive = 0;
			for (int i = 1; i <= gpGlobals->maxClients; i++)
			{
				edict_t* p = INDEXENT(i);
				if (p == nullptr || p->free || p->v.health <= 0 || p->v.deadflag != DEAD_NO ||
					UTIL_GetBotPointer(p) == nullptr)
					continue;
				alive++;
				if (Sheltered(p->v.origin))
					inside++;
			}
			char text[100];
			snprintf(text, sizeof(text), "strike: %d bots of %d alive are in the bunker", inside, alive);
			Log(text);
		}
	}

	// his way goes where the strike calls him. True when this frame's move is set here
	// while the strike is on he runs from spot to spot and does not leave the bunker
	void RunAbout(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		const float left = (s.roam - pos).Length2D();
		if (left < s.bestDist - 8.0f)
		{
			s.bestDist = left;
			s.progressTime = now;
		}
		if (left < 40.0f || now > s.roamUntil || s.roamUntil > now + 10.0f || now - s.progressTime > 0.7f)
		{
			s.roam = pos;
			s.roamUntil = now + 0.3f; // nowhere to go: he looks again soon
			for (int tries = 0; tries < 24 && !s_shelters.empty(); tries++)
			{
				const int i = s_shelters[RANDOM_LONG(0, static_cast<int>(s_shelters.size()) - 1)];
				if (!Usable(i))
					continue;
				const Vector v = waypoints[i].origin;
				const float d = (v - pos).Length2D();
				if (d < 96.0f || d > 600.0f || std::fabs(v.z - pos.z) > 40.0f || !Sheltered((v + pos) * 0.5f) ||
					!CanWalkStraight(pos, v, pBot->m_pEdict))
					continue;
				s.roam = v;
				s.roamUntil = now + d / 150.0f + 1.0f;
				break;
			}
			s.bestDist = (s.roam - pos).Length2D();
			s.progressTime = now;
		}
		pev->button &= ~(IN_JUMP | IN_DUCK | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
		if ((s.roam - pos).Length2D() < 24.0f)
			pBot->m_fMoveSpeed = pBot->m_fStrafeSpeed = pBot->m_fUpSpeed = 0;
		else if (pBot->m_pEnemy != nullptr)
			StrafeTo(pBot, s.roam);
		else
			Climbing(pBot, s.roam - pos, 0);
	}

	bool Rush(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const Vector pos = pev->origin;
		if (s.rush != s_strike)
		{
			s.rush = s_strike;
			s.shelter = s_strike == STRIKE_ON && !s_shelters.empty() ?
				s_shelters[RANDOM_LONG(0, static_cast<int>(s_shelters.size()) - 1)] : -1;
			s.nextRush = 0;
			s.bInBunker = false;
			if (s_strike != STRIKE_NONE)
				StopWalking(pBot, s); // drop what he was after
		}
		if (s_strike == STRIKE_NONE)
			return false;
		if (s_strike == STRIKE_ON && !Sheltered(pos))
			s.bInBunker = false;
		else if (s_strike == STRIKE_ON && !s.bInBunker &&
			(now - s_strikeStart > s_info.fall - 14.0f || (s.shelter >= 0 && (waypoints[s.shelter].origin - pos).Length() < 64.0f)))
		{
			s.bInBunker = true;
			s.roamUntil = 0;
		}
		if (s_strike == STRIKE_ON && s.bInBunker)
		{
			RunAbout(pBot, s);
			s.anchor = pos;
			s.anchorTime = now;
			s.node = -1;
			return true;
		}
		if (s_strike == STRIKE_READY)
		{
			// in front of the button: walk right into it, or press it
			const Vector button = Middle(s_strikeButton);
			if (!IsTouchButton(s_strikeButton) && (button - pos).Length() < 60.0f)
			{
				s.button = ENTINDEX(s_strikeButton);
				if (PressButton(pBot, s))
					return true;
			}
			if ((button - pos).Length2D() < 160.0f && std::fabs(button.z - pos.z) < 48.0f)
			{
				Vector way(button.x - pos.x, button.y - pos.y, 0);
				if (way.Length() > 1.0f)
				{
					way = way.Normalize();
					TraceResult tr;
					UTIL_TraceLine(pos, Vector(button.x, button.y, pos.z) - way * 24.0f, ignore_monsters, pBot->m_pEdict, &tr);
					if (tr.flFraction >= 1.0f)
					{
						Climbing(pBot, way, 0);
						s.anchor = pos;
						s.anchorTime = now;
						s.node = -1;
						return true;
					}
				}
			}
		}
		// still on another errand: send him again
		const int goal = s_strike == STRIKE_ON ? s.shelter : s_buttonPoint;
		if (s.mode == NAV_IDLE && goal >= 0 && pBot->m_iWaypointGoalIndex != goal &&
			!(s.nextRush > now && s.nextRush < now + 5.0f))
		{
			s.nextRush = now + 4.0f;
			StopWalking(pBot, s);
		}
		return false;
	}

	// get on the lift, press its button, stand while it goes up, step off
	void Ride(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const Lift& l = s_lifts[s.lift];
		const float now = gpGlobals->time;
		const bool bOn = (pev->flags & FL_ONGROUND) && pev->groundentity == l.door;
		s.anchor = pev->origin; // waiting here is not being stuck
		s.anchorTime = now;
		s.node = -1;
		pev->button &= ~IN_USE;

		// somebody else has the lift (no link is blamed), or it has brought him down again:
		// he does not press twice
		const bool bBack = s.pressTime != 0 && now - s.pressTime > 2.5f && DoorAt(l.door, false);
		if (now > s.deadline || bBack)
		{
			const Vector bottom = l.bottom;
			s.liftRest = now + LIFT_REST;
			StopWalking(pBot, s);
			s.nextSearch = now + 3.0f;
			RunFromLift(pBot, s, bottom);
			return;
		}
		if (pev->origin.z > l.top.z - 24.0f && DoorAt(l.door, true))
		{
			// step off at once, the lift goes down after a second
			std::vector<int> ways;
			for (const PATH* p = paths[l.pTop]; p != nullptr; p = p->next)
				for (const short i : p->index)
					if (i >= 0 && i < num_waypoints && Usable(i))
						ways.push_back(i);
			StopWalking(pBot, s);
			s.liftRest = now + LIFT_REST;
			s_rides++;
			if (!ways.empty())
			{
				StartWalking(pBot, s, waypoints[ways[RANDOM_LONG(0, static_cast<int>(ways.size()) - 1)]].origin, 2.0f);
				Steer(pBot, s);
			}
			return;
		}
		if (!DoorAt(l.door, false))
		{
			Stand(pBot); // riding, or waiting for it to come down
			return;
		}
		if (!bOn)
		{
			s.target = l.bottom;
			Steer(pBot, s);
			return;
		}
		const Vector button = (l.button->v.absmin + l.button->v.absmax) * 0.5f;
		s.target = button;
		Steer(pBot, s);
		pev->v_angle = pev->angles;
		if ((button - pev->origin).Length2D() < 40.0f)
		{
			Stand(pBot);
			if (now >= s.nextPress || s.nextPress > now + 1.0f)
			{
				s.nextPress = now + 0.5f;
				pev->button |= IN_USE; // one frame: the game takes the press, not the hold
				if (s.pressTime == 0)
					s.pressTime = now;
				s.liftRest = now + LIFT_REST;
			}
		}
	}
}

void NavReset()
{
	std::fill_n(s_botPoint, MAX_WAYPOINTS, false);
	s_botLinks.clear();
	s_blocked.clear();
	s_confirmed.clear();
	s_ladderWays.clear();
	s_ladders.clear();
	s_laddersFound = false;
	s_climbs = 0;
	s_learnFails.clear();
	s_learned = 0;
	s_jumpWays.clear();
	s_jumpFails.clear();
	s_strike = STRIKE_NONE;
	s_strikeLook = 0;
	s_strikeButton = nullptr;
	s_shelters.clear();
	s_jumps = s_jumpsLearned = s_jumpTries = 0;
	s_fails.clear();
	s_fenced.clear();
	s_loaded = false;
	s_dirty = false;
	s_nextSave = 0;
	s_nextLog = 0;
	s_newPoints = s_newLinks = s_walks = s_walksDone = s_stuck = 0;
	s_itemGoals = s_itemRuns = 0;
	s_banned = s_stood = 0;
	s_items.clear();
	s_lifts.clear();
	s_liftsFound = false;
	s_nextAuto = 0;
	s_combatRuns = s_rides = s_presses = 0;
	for (NavState& s : s_state)
		s = NavState();
}

void NavOnPointAdded(const int index)
{
	s_botPoint[index] = false;
	for (auto it = s_fenced.begin(); it != s_fenced.end();)
		it = it->first.first == index || it->first.second == index ? s_fenced.erase(it) : std::next(it);
	for (std::set<std::pair<int, int>>* links : { &s_botLinks, &s_blocked, &s_confirmed, &s_ladderWays, &s_jumpWays })
		for (auto it = links->begin(); it != links->end();)
		{
			if (it->first == index || it->second == index)
				it = links->erase(it);
			else
				++it;
		}
}

// called every frame for a human while autowaypoint is on for him
void NavHumanFrame(edict_t* pPlayer)
{
	const int i = ENTINDEX(pPlayer);
	// the game drops FL_FAKECLIENT from its bots, so the bot list is asked as well
	if (i < 1 || i > 32 || (pPlayer->v.flags & (FL_FAKECLIENT | FL_FROZEN)) || UTIL_GetBotPointer(pPlayer) != nullptr)
		return;
	NavState& s = s_state[i];
	const float now = gpGlobals->time;
	if (now - s.lastFrame > 0.5f || now < s.lastFrame)
	{
		s.node = -1;
		s.want = -1;
		s.offGround = 0;
		s.bGround = false;
		s.ride = -1;
		s.bClimbing = false;
	}
	s.lastFrame = now;
	AutoPoints();
	Record(pPlayer, s, true);

	// saved here too: there may be no bots
	if (s_nextSave > now + 10.0f)
		s_nextSave = 0;
	if (s_nextSave < now)
	{
		s_nextSave = now + 10.0f;
		NavFlush();
	}
}

bool NavIsBotPoint(const int index) { return s_botPoint[index]; }

bool NavIsHumanLink(const int from, const int to)
{
	return to >= 0 && to < num_waypoints && !s_botPoint[from] && !s_botPoint[to] &&
		!s_botLinks.count(std::make_pair(from, to));
}

// index of a human point in the .rcw, where bot points are left out
int NavHumanIndex(const int index)
{
	int n = 0;
	for (int i = 0; i < index; i++)
		if (!s_botPoint[i])
			n++;
	return n;
}

int NavHumanCount() { return NavHumanIndex(num_waypoints); }

void NavLoadBot()
{
	s_loaded = true;

	char name[512];
	BotFileName(name);
	std::FILE* f = std::fopen(name, "r");
	if (f == nullptr)
		return;

	char line[256];
	int points = 0, links = 0;
	while (std::fgets(line, sizeof(line), f))
	{
		int flags;
		float a[3], b[3];
		if (std::sscanf(line, "P %d %f %f %f", &flags, &a[0], &a[1], &a[2]) == 4)
		{
			const Vector v(a[0], a[1], a[2]);
			if (PointNear(v, 1.0f) == -1 && AddBotPoint(v, flags) != -1)
				points++;
		}
		else if (std::sscanf(line, "L %f %f %f %f %f %f", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
		{
			const int i = PointNear(Vector(a[0], a[1], a[2]), 1.0f);
			const int j = PointNear(Vector(b[0], b[1], b[2]), 1.0f);
			if (i == -1 || j == -1 || i == j)
				continue;
			if (!s_botPoint[i] && !s_botPoint[j] && !Linked(i, j))
				s_botLinks.insert(std::make_pair(i, j));
			Link(i, j);
			links++;
		}
		else if (std::sscanf(line, "X %f %f %f %f %f %f", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
		{
			const int i = PointNear(Vector(a[0], a[1], a[2]), 1.0f);
			const int j = PointNear(Vector(b[0], b[1], b[2]), 1.0f);
			if (i != -1 && j != -1)
				s_blocked.insert(std::make_pair(i, j));
		}
		else if (std::sscanf(line, "H %f %f %f %f %f %f", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
		{
			const int i = PointNear(Vector(a[0], a[1], a[2]), 1.0f);
			const int j = PointNear(Vector(b[0], b[1], b[2]), 1.0f);
			if (i != -1 && j != -1)
				s_confirmed.insert(std::make_pair(i, j));
		}
		else if (std::sscanf(line, "J %f %f %f %f %f %f", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
		{
			const int i = PointNear(Vector(a[0], a[1], a[2]), 1.0f);
			const int j = PointNear(Vector(b[0], b[1], b[2]), 1.0f);
			if (i != -1 && j != -1)
				s_jumpWays.insert(std::make_pair(i, j));
		}
		else if (std::sscanf(line, "D %f %f %f %f %f %f", &a[0], &a[1], &a[2], &b[0], &b[1], &b[2]) == 6)
		{
			const int i = PointNear(Vector(a[0], a[1], a[2]), 1.0f);
			const int j = PointNear(Vector(b[0], b[1], b[2]), 1.0f);
			if (i != -1 && j != -1)
				s_ladderWays.insert(std::make_pair(i, j));
		}
	}
	std::fclose(f);
	ALERT(at_console, "navbot: %d bot points, %d bot links loaded\n", points, links);
}

void NavSaveBot()
{
	if (!s_loaded)
		return;

	std::vector<int> points;
	std::vector<std::pair<int, int>> links;
	for (int i = 0; i < num_waypoints; i++)
	{
		if (waypoints[i].flags & W_FL_DELETED)
			continue;
		if (s_botPoint[i])
			points.push_back(i);
		for (const PATH* p = paths[i]; p != nullptr; p = p->next)
			for (const short j : p->index)
				if (j >= 0 && j < num_waypoints && !(waypoints[j].flags & W_FL_DELETED) && !NavIsHumanLink(i, j))
					links.push_back(std::make_pair(i, static_cast<int>(j)));
	}

	char name[512], temp[520];
	BotFileName(name);
	if (points.empty() && links.empty() && s_blocked.empty() && s_confirmed.empty())
	{
		// nothing of the bots is left (a human has walked over all of it)
		std::remove(name);
		return;
	}

	snprintf(temp, sizeof(temp), "%s.tmp", name);
	std::FILE* f = std::fopen(temp, "w");
	if (f == nullptr)
	{
		ALERT(at_console, "navbot: can't write %s\n", temp);
		return;
	}
	for (const int i : points)
	{
		const Vector v = waypoints[i].origin;
		std::fprintf(f, "P %d %.3f %.3f %.3f\n", waypoints[i].flags, v.x, v.y, v.z);
	}
	for (const std::pair<int, int>& l : links)
	{
		const Vector a = waypoints[l.first].origin, b = waypoints[l.second].origin;
		std::fprintf(f, "L %.3f %.3f %.3f %.3f %.3f %.3f\n", a.x, a.y, a.z, b.x, b.y, b.z);
	}
	for (const std::pair<int, int>& l : s_blocked)
	{
		const Vector a = waypoints[l.first].origin, b = waypoints[l.second].origin;
		std::fprintf(f, "X %.3f %.3f %.3f %.3f %.3f %.3f\n", a.x, a.y, a.z, b.x, b.y, b.z);
	}
	for (const std::pair<int, int>& l : s_confirmed)
	{
		const Vector a = waypoints[l.first].origin, b = waypoints[l.second].origin;
		std::fprintf(f, "H %.3f %.3f %.3f %.3f %.3f %.3f\n", a.x, a.y, a.z, b.x, b.y, b.z);
	}
	for (const std::pair<int, int>& l : s_ladderWays)
	{
		const Vector a = waypoints[l.first].origin, b = waypoints[l.second].origin;
		std::fprintf(f, "D %.3f %.3f %.3f %.3f %.3f %.3f\n", a.x, a.y, a.z, b.x, b.y, b.z);
	}
	for (const std::pair<int, int>& l : s_jumpWays)
	{
		const Vector a = waypoints[l.first].origin, b = waypoints[l.second].origin;
		std::fprintf(f, "J %.3f %.3f %.3f %.3f %.3f %.3f\n", a.x, a.y, a.z, b.x, b.y, b.z);
	}
	const bool bad = std::ferror(f) != 0;
	if (std::fclose(f) != 0 || bad || std::rename(temp, name) != 0)
		ALERT(at_console, "navbot: can't save %s\n", name);
}

// a way the bots must not take: ladders, lifts, jumps, and links they failed on
// a door that is one of the lifts: the old RCBot lift code must leave it alone
bool NavIsLift(const edict_t* pDoor)
{
	for (const Lift& l : s_lifts)
		if (l.door == pDoor)
			return true;
	return false;
}

namespace { bool TripWay(const Vector& from, const Vector& to); }

bool NavAvoid(CBot* pBot, const int from, const int to)
{
	if (pBot != nullptr && LiftTop(to) != -1 && s_lifts[LiftTop(to)].pBottom == from && LiftResting(StateOf(pBot)))
		return true;
	if (waypoints[to].flags & (W_FL_LADDER | W_FL_LIFT | W_FL_WAIT_FOR_LIFT | W_FL_JUMP))
		return true;
	if (TripWay(waypoints[from].origin, waypoints[to].origin))
		return true;
	const std::pair<int, int> link(from, to);
	if (s_blocked.count(link))
		return true;
	if (pBot != nullptr && waypoints[to].origin.z < waypoints[from].origin.z - 32.0f && !s_ladderWays.count(link) &&
		OffLadder(StateOf(pBot), waypoints[from].origin))
		return true;
	if (s_confirmed.count(link) || s_jumpWays.count(link))
		return false;
	auto it = s_fenced.find(link);
	if (it == s_fenced.end())
	{
		const bool bCrouch = ((waypoints[from].flags | waypoints[to].flags) & W_FL_CROUCH) != 0;
		it = s_fenced.insert(std::make_pair(link, !bCrouch && !s_botPoint[from] && !s_botPoint[to] &&
			!s_botLinks.count(link) && FenceBetween(waypoints[from].origin, waypoints[to].origin))).first;
	}
	return it->second;
}

// the point a bot starts from must not be on the other side of a fence
int NavCurrentPoint(CBot* pBot, const int iPoint)
{
	const Vector from = pBot->pev->origin;
	if (iPoint < 0 || iPoint >= num_waypoints || (HasWay(iPoint) && !FenceBetween(from, waypoints[iPoint].origin)))
		return iPoint;
	std::vector<std::pair<float, int>> near;
	for (int i = 0; i < num_waypoints; i++)
	{
		const float d = (waypoints[i].origin - from).Length();
		if (i != iPoint && Usable(i) && HasWay(i) && d < REACHABLE_RANGE && std::fabs(waypoints[i].origin.z - from.z) <= 45.0f)
			near.push_back(std::make_pair(d, i));
	}
	std::sort(near.begin(), near.end());
	for (const std::pair<float, int>& n : near)
	{
		TraceResult tr;
		UTIL_TraceLine(from, waypoints[n.second].origin, ignore_monsters, pBot->m_pEdict, &tr);
		if (tr.flFraction >= 1.0f && !FenceBetween(from, waypoints[n.second].origin))
			return n.second;
	}
	return iPoint;
}

// the bot got stuck on the way from one point to the next
void NavLinkFailed(CBot* pBot, const int from, const int to)
{
	NavState& s = StateOf(pBot);
	if (s_strike != STRIKE_NONE || from < 0 || to < 0 || from == to || from >= num_waypoints || to >= num_waypoints ||
		s.calmAfter > gpGlobals->time || !Linked(from, to))
		return;
	s_stuck++;
	const std::pair<int, int> link(from, to);
	if (s_confirmed.count(link))
		return;
	std::set<std::string>& bots = s_fails[link];
	bots.insert(pBot->m_szBotName);
	if (bots.size() >= BOTS_TO_BLOCK && s_blocked.insert(link).second)
		s_dirty = true;
}

// saves what the bots have learned (every 10 seconds and when the map ends)
void NavFlush()
{
	if (!s_dirty || !s_loaded || num_waypoints <= 0)
		return;
	if (WaypointSave(false, nullptr))
		s_dirty = false;
	else
		Log("can't save the waypoints");
}

// a new roaming goal: things to collect first. The PowerUp carrier gets 20 % more
// attention: one new goal in five leads to him
int NavRoamGoal(CBot* pBot, const int iGoal)
{
	const NavState& rush = StateOf(pBot);
	if (s_strike == STRIKE_READY && s_buttonPoint >= 0)
		return s_buttonPoint;
	if (s_strike == STRIKE_ON && rush.shelter >= 0)
		return rush.shelter;
	edict_t* pCarrier = PowerUpCarrier();
	if (pCarrier != nullptr && pCarrier != pBot->m_pEdict && RANDOM_LONG(1, 100) <= 20)
	{
		const int i = WaypointLocations.NearestWaypoint(pCarrier->v.origin, REACHABLE_RANGE, -1, false, false, false, nullptr);
		if (i != -1)
			return i;
	}
	const int item = ItemGoal(pBot, StateOf(pBot));
	return item != -1 ? item : iGoal;
}

// and as an enemy he counts as if he were 20 % closer than he is
edict_t* NavPreferCarrier(CBot* pBot, edict_t* pEnemy)
{
	edict_t* pCarrier = PowerUpCarrier();
	if (pCarrier == nullptr || pEnemy == nullptr || pCarrier == pBot->m_pEdict || pCarrier == pEnemy ||
		!pBot->IsEnemy(pCarrier) || !pBot->FVisible(pCarrier))
		return pEnemy;
	const float toCarrier = (pCarrier->v.origin - pBot->pev->origin).Length();
	const float toEnemy = (pEnemy->v.origin - pBot->pev->origin).Length();
	return toCarrier <= toEnemy * 1.2f ? pCarrier : pEnemy;
}

// the bots only hit back. The game puts in pev->euser3 who has hurt the bot (a player or
// a turret) and in pev->fuser3 until when he is remembered (CBasePlayer::TakeDamage)
edict_t* NavFoe(entvars_t* pev)
{
	edict_t* pFoe = pev->euser3;
	if (pFoe == nullptr)
		return nullptr;
	if (pFoe->free || pev->health <= 0 || pev->fuser3 <= gpGlobals->time || pev->fuser3 > gpGlobals->time + 11.0f ||
		pFoe->v.health <= 0 || pFoe->v.deadflag != DEAD_NO || pFoe->v.takedamage == DAMAGE_NO ||
		(!(pFoe->v.flags & FL_CLIENT) && std::strcmp(STRING(pFoe->v.classname), "rpg_mine_turret") != 0))
	{
		pev->euser3 = nullptr; // forgotten for good
		return nullptr;
	}
	return pFoe;
}

// called every frame right before the bot's move goes to the engine
// once for every death: a dead bot does not get to NavFrame
void NavDied(CBot* pBot)
{
	NavState& s = StateOf(pBot);
	entvars_t* pev = pBot->pev;
	if (s_strike == STRIKE_ON)
	{
		const edict_t* by = pev->dmg_inflictor;
		char text[200];
		snprintf(text, sizeof(text), "strike death: %s at %.0f %.0f %.0f, %s, by %s", pBot->m_szBotName,
			pev->origin.x, pev->origin.y, pev->origin.z, Sheltered(pev->origin) ? "in the bunker" : "outside",
			by == nullptr ? "?" : by == pBot->m_pEdict ? "himself" : STRING(by->v.classname));
		Log(text);
	}
	LogDrop(pBot, s);
	s.tripPhase = 0;
	s.backUntil = 0;
	// died in a jump: that jump has failed, unless somebody has killed him
	if (s.mode == NAV_JUMP && !(pev->euser3 != nullptr && pev->fuser3 > gpGlobals->time + 9.0f))
		JumpFailed(pBot, s);
	s.mode = NAV_IDLE;
	s.climbedTime = 0;
	s.newLadder = -1;
	s.bFalling = s.bFloorSeen = false;
}

namespace
{
	constexpr int TRIP_ROWS = 128;
	constexpr int TRIPS_PER_BOT = 2, TRIPS_ON_MAP = 10;
	float s_beams[TRIP_ROWS][7];
	int s_beamCount = 0;
	float s_beamTime = -1;

	void LookAtBeams()
	{
		if (s_beamTime == gpGlobals->time)
			return;
		s_beamTime = gpGlobals->time;
		s_beamCount = Rl_TripBeams(s_beams, TRIP_ROWS);
	}

	// does the beam go through the box
	bool BeamInBox(const float* beam, const Vector& mins, const Vector& maxs)
	{
		const float lo[3] = { mins.x, mins.y, mins.z }, hi[3] = { maxs.x, maxs.y, maxs.z };
		float enter = 0, leave = 1;
		for (int a = 0; a < 3; a++)
		{
			const float from = beam[a], way = beam[3 + a] - beam[a];
			if (std::fabs(way) < 0.001f)
			{
				if (from < lo[a] || from > hi[a])
					return false;
				continue;
			}
			float t0 = (lo[a] - from) / way, t1 = (hi[a] - from) / way;
			if (t0 > t1)
				std::swap(t0, t1);
			enter = std::max(enter, t0);
			leave = std::min(leave, t1);
			if (enter > leave)
				return false;
		}
		return true;
	}

	bool PlayerOnBeam(const float* beam, const Vector& at)
	{
		return BeamInBox(beam, at - Vector(22, 22, 40), at + Vector(22, 22, 40));
	}

	// the feet in a jump with a duck get 63 up: a beam this low he clears
	constexpr float HOP_HEIGHT = 48.0f;

	// is the beam, by a man standing here, in the way of him jumping too
	bool TooHigh(const float* beam, const Vector& at)
	{
		return BeamInBox(beam, at + Vector(-22, -22, HOP_HEIGHT - 36), at + Vector(22, 22, 68));
	}

	// a way between two points: through a beam, or into a target mine's sight
	bool TripWay(const Vector& from, const Vector& to)
	{
		LookAtBeams();
		if (s_beamCount == 0)
			return false;
		const Vector way = to - from;
		const int steps = std::max(1, static_cast<int>(way.Length() / 12.0f));
		for (int b = 0; b < s_beamCount; b++)
		{
			const float* beam = s_beams[b];
			bool bNear = true;
			const float a0[3] = { from.x, from.y, from.z }, a1[3] = { to.x, to.y, to.z };
			for (int a = 0; a < 3 && bNear; a++)
				bNear = std::max(a0[a], a1[a]) + 40 >= std::min(beam[a], beam[3 + a]) &&
					std::min(a0[a], a1[a]) - 40 <= std::max(beam[a], beam[3 + a]);
			// a low one he jumps over, unless the way goes steeply
			const bool bSteep = std::fabs(way.z) > way.Length2D();
			if (bNear)
				for (int i = 0; i <= steps; i++)
				{
					const Vector at = from + way * (static_cast<float>(i) / steps);
					if (PlayerOnBeam(beam, at) && (bSteep || beam[6] > 0 || TooHigh(beam, at)))
						return true;
				}
			if (beam[6] > 0)
			{
				const Vector tip(beam[3], beam[4], beam[5]);
				if ((to - tip).Length() < beam[6] && (from - tip).Length() >= beam[6])
				{
					TraceResult tr;
					UTIL_TraceLine(tip, to, ignore_monsters, nullptr, &tr);
					if (tr.flFraction >= 1.0f)
						return true;
				}
			}
		}
		return false;
	}

	// would going this way for so far put him on a beam he is not on yet
	bool BeamAhead(const Vector& from, const Vector& dir, const float far)
	{
		for (int b = 0; b < s_beamCount; b++)
		{
			if (PlayerOnBeam(s_beams[b], from))
				continue;
			for (float d = 8.0f; d <= far; d += 12.0f)
				if (PlayerOnBeam(s_beams[b], from + dir * d))
					return true;
		}
		return false;
	}

	void MoveWay(CBot* pBot, const Vector& dir, const float speed)
	{
		UTIL_MakeVectors(Vector(0, pBot->pev->angles.y, 0));
		pBot->m_fMoveSpeed = DotProduct(dir, gpGlobals->v_forward) * speed;
		pBot->m_fStrafeSpeed = DotProduct(dir, gpGlobals->v_right) * speed;
		pBot->m_fUpSpeed = 0;
		pBot->pev->button &= ~(IN_JUMP | IN_FORWARD | IN_BACK | IN_MOVELEFT | IN_MOVERIGHT);
	}

	void NewRoute(CBot* pBot)
	{
		pBot->m_stBotPaths.Destroy();
		pBot->m_iCurrentWaypointIndex = -1;
		pBot->m_iWaypointGoalIndex = -1;
	}

	// how far ahead the first beam is, and whether all there is by it can be jumped over
	float BeamDistance(const Vector& from, const Vector& dir, const float far, bool& bLow)
	{
		float first = -1;
		bLow = true;
		for (float d = 4.0f; d <= far && (first < 0 || d <= first + 64.0f); d += 4.0f)
			for (int b = 0; b < s_beamCount; b++)
			{
				const float* beam = s_beams[b];
				const Vector at = from + dir * d;
				if (PlayerOnBeam(beam, from) || !PlayerOnBeam(beam, at))
					continue;
				if (first < 0)
					first = d;
				if (beam[6] > 0 || TooHigh(beam, at))
					bLow = false;
			}
		return first;
	}

	void HopLog(CBot* pBot, const char* what)
	{
		const Vector& at = pBot->pev->origin;
		char text[160];
		snprintf(text, sizeof(text), "tripmine: %s %s at %.0f %.0f %.0f, speed %.0f", pBot->m_szBotName, what,
			at.x, at.y, at.z, pBot->pev->velocity.Length2D());
		Log(text);
	}

	// one step of the jump over a beam; false: there is none going on
	bool Hop(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		if (s.hopPhase == 0)
			return false;
		const bool bGround = (pev->flags & FL_ONGROUND) != 0;
		const float took = now - s.hopTime;
		if (took < 0 || took > 2.0f || pev->waterlevel > 1 || pev->movetype != MOVETYPE_WALK)
		{
			s.hopPhase = 0;
			return false;
		}
		s.calmAfter = now + 2.0f; // none of this is a failed way
		s.anchorTime = now;
		pev->button &= ~IN_DUCK;
		if (s.hopPhase == 3)
		{
			if (bGround && took > 0.2f)
			{
				s.hopPhase = 0;
				s.noHopUntil = now + 0.3f;
				HopLog(pBot, "landed after a beam");
				return false;
			}
			MoveWay(pBot, s.hopDir, pBot->m_fMaxSpeed);
			pev->button |= IN_FORWARD;
			if (!bGround)
				pev->button |= IN_DUCK; // the knees up; not before he is off the ground, or it is a long jump
			return true;
		}
		bool bLow = true;
		const float far = BeamDistance(pev->origin, s.hopDir, 220.0f, bLow);
		if (far < 0 || !bLow)
		{
			s.hopPhase = 0; // the mine is gone, or another one is in the way
			return false;
		}
		if (s.hopPhase == 1)
		{
			const Vector back = s.hopDir * -1.0f;
			if (far < 140.0f && took < 0.8f && !BeamAhead(pev->origin, back, 32.0f))
			{
				MoveWay(pBot, back, pBot->m_fMaxSpeed);
				return true;
			}
			s.hopPhase = 2;
			s.hopTime = now;
		}
		MoveWay(pBot, s.hopDir, pBot->m_fMaxSpeed);
		pev->button |= IN_FORWARD;
		if (far > 68.0f && now - s.hopTime < 1.2f)
			return true;
		if (bGround && far >= 28.0f && far <= 72.0f && DotProduct(pev->velocity, s.hopDir) >= 200.0f)
		{
			pev->button |= IN_JUMP;
			s.hopPhase = 3;
			s.hopTime = now;
			HopLog(pBot, "jumps over a beam");
			return true;
		}
		// no room for a run-up: the other way for a while
		s.hopPhase = 0;
		s.noHopUntil = now + 8.0f;
		return false;
	}

	// the last word before the move: never into a beam on foot
	void BeamGuard(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		LookAtBeams();
		if (s_beamCount == 0)
		{
			if (s.hopPhase != 3)
				s.hopPhase = 0;
			Hop(pBot, s);
			return;
		}
		if (Hop(pBot, s))
			return;
		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
		Vector wish = gpGlobals->v_forward * pBot->m_fMoveSpeed + gpGlobals->v_right * pBot->m_fStrafeSpeed;
		wish.z = 0;
		Vector going(pev->velocity.x, pev->velocity.y, 0);
		Vector dir;
		if (wish.Length() > 10.0f && BeamAhead(pev->origin, wish.Normalize(), 48.0f))
			dir = wish.Normalize();
		else if (going.Length() > 40.0f && BeamAhead(pev->origin, going.Normalize(), 16.0f + going.Length() * 0.2f))
			dir = going.Normalize();
		else
		{
			if (s.backUntil > now && !BeamAhead(pev->origin, s.backDir, 48.0f))
				MoveWay(pBot, s.backDir, pBot->m_fMaxSpeed);
			else
				s.beamSince = 0;
			return;
		}
		// a low one he jumps over
		bool bLow = true;
		if (s.tripPhase == 0 && (pev->flags & FL_ONGROUND) && !(pev->flags & FL_DUCKING) && pev->waterlevel < 2 &&
			pev->movetype == MOVETYPE_WALK && (s.noHopUntil < now || s.noHopUntil > now + 10.0f) &&
			BeamDistance(pev->origin, dir, 96.0f, bLow) >= 0 && bLow)
		{
			s.hopPhase = DotProduct(going, dir) >= 200.0f && BeamDistance(pev->origin, dir, 96.0f, bLow) >= 40.0f ? 2 : 1;
			s.hopTime = now;
			s.hopDir = dir;
			s.beamSince = s.backUntil = 0;
			Hop(pBot, s);
			return;
		}
		s.calmAfter = now + 2.0f; // standing before a beam is no failed way
		s.anchorTime = now;
		const Vector back = dir * -1.0f;
		const bool bBack = going.Length() > 60.0f && !BeamAhead(pev->origin, back, 32.0f);
		MoveWay(pBot, bBack ? back : Vector(0, 0, 0), bBack ? pBot->m_fMaxSpeed : 0);
		if (s.beamSince <= 0 || s.beamSince > now)
			s.beamSince = now;
		else if (now - s.beamSince > 0.3f)
		{
			NewRoute(pBot);
			s.beamSince = 0;
			s.backDir = back;
			s.backUntil = now + 0.7f;
			if (s.beamLog < now || s.beamLog > now + 30.0f)
			{
				s.beamLog = now + 15.0f;
				char text[160];
				snprintf(text, sizeof(text), "tripmine: %s turned back before a beam at %.0f %.0f %.0f",
					pBot->m_szBotName, pev->origin.x, pev->origin.y, pev->origin.z);
				Log(text);
			}
		}
	}

	bool NearSpawnOrLadder(const Vector& at)
	{
		edict_t* p = nullptr;
		while (!FNullEnt(p = FIND_ENTITY_BY_STRING(p, "classname", "info_player_deathmatch")))
			if ((p->v.origin - at).Length() < 256.0f)
				return true;
		for (int i = 0; i < num_waypoints; i++)
			if ((waypoints[i].flags & W_FL_LADDER) && !(waypoints[i].flags & W_FL_DELETED) &&
				(waypoints[i].origin - at).Length() < 160.0f)
				return true;
		for (const std::pair<int, int>& way : s_ladderWays)
			if (way.first >= 0 && way.first < num_waypoints && (waypoints[way.first].origin - at).Length() < 160.0f)
				return true;
		return false;
	}

	// a wall close by and another one across: a way worth closing
	bool TripSpot(CBot* pBot, Vector& at, const float yaw)
	{
		const Vector from = pBot->pev->origin + Vector(0, 0, -8);
		UTIL_MakeVectors(Vector(0, yaw, 0));
		const Vector right = gpGlobals->v_right;
		TraceResult side[2];
		float far[2];
		for (int i = 0; i < 2; i++)
		{
			UTIL_TraceLine(from, from + right * (i == 0 ? 300.0f : -300.0f), ignore_monsters, pBot->m_pEdict, &side[i]);
			if (side[i].flFraction >= 1.0f)
				return false;
			far[i] = side[i].flFraction * 300.0f;
		}
		const int n = far[0] <= far[1] ? 0 : 1;
		if (far[n] > 90.0f || far[0] + far[1] < 64.0f || far[0] + far[1] > 384.0f ||
			std::fabs(side[n].vecPlaneNormal.z) > 0.3f || (side[n].pHit != nullptr && ENTINDEX(side[n].pHit) != 0))
			return false;
		at = side[n].vecEndPos;
		LookAtBeams();
		for (int b = 0; b < s_beamCount; b++)
			if ((Vector(s_beams[b][0], s_beams[b][1], s_beams[b][2]) - at).Length() < 200.0f)
				return false;
		return !Sheltered(pBot->pev->origin) && !NearSpawnOrLadder(pBot->pev->origin);
	}

	void LookAt(CBot* pBot, const Vector& at)
	{
		entvars_t* pev = pBot->pev;
		const Vector a = UTIL_VecToAngles(at - (pev->origin + pev->view_ofs));
		float pitch = a.x > 180.0f ? a.x - 360.0f : a.x;
		pev->v_angle = Vector(-pitch, a.y, 0);
		pev->angles = Vector(-pitch, a.y, 0); // the view the engine gets
		pev->punchangle = Vector(0, 0, 0);
	}

	// off for now (owner, 28.11): the bots planted them and then stood about. true = they plant again
	const bool BOTS_PLANT_TRIPS = false;

	void PlantTrips(CBot* pBot, NavState& s)
	{
		if (!BOTS_PLANT_TRIPS)
			return;
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		if (s.nextTrip > now + 90.0f)
			s.nextTrip = 0;
		const bool bBusy = s_strike != STRIKE_NONE || pBot->m_pEnemy != nullptr || NavFoe(pev) != nullptr;
		if (s.tripPhase == 0)
		{
			if (s.nextTrip > now)
				return;
			s.nextTrip = now + 1.0f;
			const Vector going(pev->velocity.x, pev->velocity.y, 0);
			if (bBusy || s.mode != NAV_IDLE || !(pev->flags & FL_ONGROUND) || (pev->flags & FL_DUCKING) ||
				pev->movetype != MOVETYPE_WALK || pev->waterlevel > 1 || going.Length() < 120.0f ||
				!(pev->weapons & (1 << 13)))
				return;
			const bool bPower = PowerUpCarrier() == pBot->m_pEdict;
			const int ammo = Rl_TripAmmo(pBot->m_pEdict);
			if (ammo < (bPower ? 2 : 1))
				return;
			int own = 0, all = 0;
			Rl_TripCount(pBot->m_pEdict, &own, &all);
			const float yaw = UTIL_VecToAngles(going).y;
			if (own >= TRIPS_PER_BOT || all >= TRIPS_ON_MAP || !TripSpot(pBot, s.tripAt, yaw))
				return;
			// the second attack (the bouncy mine, with the PowerUp the target mine) when he has enough
			const bool bSecond = ammo >= (bPower ? 6 : 4) && RANDOM_LONG(0, 1) == 0;
			s.tripButton = bSecond ? IN_ATTACK2 : IN_ATTACK;
			s.tripBefore = ammo;
			s.tripYaw = yaw;
			s.tripPhase = 1;
			s.tripUntil = now + 1.2f;
			FakeClientCommand(pBot->m_pEdict, "weapon_tripmine");
		}
		s.calmAfter = now + 2.0f;
		s.anchorTime = now;
		if (s.tripPhase < 3 && (bBusy || s.tripUntil > now + 10.0f))
		{
			s.tripPhase = 0;
			s.nextTrip = now + 5.0f;
			return;
		}
		if (s.tripPhase < 3)
		{
			Stand(pBot);
			LookAt(pBot, s.tripAt);
			if (s.tripPhase == 1)
			{
				if (now < s.tripUntil)
					return;
				if (std::strstr(STRING(pev->viewmodel), "v_tripmine") == nullptr)
				{
					s.tripPhase = 0; // another weapon in his hands
					s.nextTrip = now + 5.0f;
					return;
				}
				s.tripPhase = 2;
				s.tripUntil = now + 0.8f;
			}
			const int ammo = Rl_TripAmmo(pBot->m_pEdict);
			if (ammo < s.tripBefore)
			{
				const int cost = s.tripBefore - ammo;
				char text[200];
				snprintf(text, sizeof(text), "tripmine: %s planted %s at %.0f %.0f %.0f", pBot->m_szBotName,
					cost == 1 ? "a laser" : cost == 4 ? "a bouncy" : cost == 2 ? "a punch" : "a target",
					s.tripAt.x, s.tripAt.y, s.tripAt.z);
				Log(text);
				s.tripPhase = 3;
				s.tripUntil = now + 1.0f;
				s.nextTrip = now + RANDOM_FLOAT(25.0f, 50.0f);
			}
			else if (now > s.tripUntil)
			{
				s.tripPhase = 0; // it would not stick
				s.nextTrip = now + 5.0f;
			}
			else
				pev->button |= s.tripButton;
			return;
		}
		// back the way he came, while the mine arms
		pev->button &= ~(IN_ATTACK | IN_ATTACK2);
		pev->v_angle = pev->angles = Vector(0, s.tripYaw, 0);
		UTIL_MakeVectors(Vector(0, s.tripYaw, 0));
		const Vector back = gpGlobals->v_forward * -1.0f;
		MoveWay(pBot, back, pBot->m_fMaxSpeed);
		if (now > s.tripUntil)
		{
			s.tripPhase = 0;
			NewRoute(pBot);
		}
	}
}

namespace
{
	// the forward key and the legs, along the way he goes from the trampoline
	void BounceForward(CBot* pBot, const NavState& s)
	{
		MoveWay(pBot, s.bounceDir, pBot->m_fMaxSpeed);
		if (pBot->m_fMoveSpeed > 0)
			pBot->pev->button |= IN_FORWARD;
	}

	// a trampoline is a push upwards: it throws only him who is off the ground, so on it he jumps, and forward
	void Bounce(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		const bool bGround = (pev->flags & FL_ONGROUND) != 0;
		edict_t* p = nullptr;
		bool bOn = false;
		while (bGround && !FNullEnt(p = FIND_ENTITY_BY_STRING(p, "classname", "trigger_push")))
		{
			if (p->v.solid != SOLID_TRIGGER || p->v.movedir.z < 0.7f ||
				pev->absmin.x > p->v.absmax.x || pev->absmax.x < p->v.absmin.x ||
				pev->absmin.y > p->v.absmax.y || pev->absmax.y < p->v.absmin.y ||
				pev->absmin.z > p->v.absmax.z || pev->absmax.z < p->v.absmin.z)
				continue;
			bOn = true;
			break;
		}
		const bool bFlying = s.bounceUntil > now && s.bounceUntil < now + 3.5f;
		if (!bOn)
		{
			s.bounceOn = 0;
			if (bGround)
				s.bounceUntil = 0; // landed
			else if (bFlying)
				BounceForward(pBot, s);
			return;
		}
		const Vector going(pev->velocity.x, pev->velocity.y, 0);
		if (s.bounceOn == 0 || s.bounceOn > now)
		{
			s.bounceOn = now;
			UTIL_MakeVectors(Vector(0, pev->angles.y, 0));
			s.bounceDir = going.Length() > 40.0f ? going.Normalize() : gpGlobals->v_forward;
		}
		BounceForward(pBot, s);
		pev->button &= ~IN_DUCK;
		if (s.nextBounce > now && s.nextBounce < now + 1.0f)
			return;
		// a few steps first if he stood: in the air there is nothing to gain speed from
		if (going.Length() < 150.0f && now - s.bounceOn < 0.3f)
			return;
		pev->button |= IN_JUMP;
		s.nextBounce = now + 0.25f; // the button has to come up between two jumps
		s.bounceUntil = now + 3.0f;
		if (s.bounceLog < now || s.bounceLog > now + 30.0f)
		{
			s.bounceLog = now + 15.0f;
			char text[160];
			snprintf(text, sizeof(text), "trampoline: %s jumps at %.0f %.0f %.0f, speed %.0f",
				pBot->m_szBotName, pev->origin.x, pev->origin.y, pev->origin.z, going.Length());
			Log(text);
		}
	}
}

namespace
{
	// the run off the edge, with a jump at its start
	void Drop(CBot* pBot, NavState& s)
	{
		entvars_t* pev = pBot->pev;
		const float now = gpGlobals->time;
		if (s.dropUntil <= now || s.dropUntil > now + 2.0f)
			return;
		const bool bGround = (pev->flags & FL_ONGROUND) != 0;
		if (bGround && s.dropFrom - pev->origin.z > 20.0f)
		{
			s.dropUntil = 0; // down
			return;
		}
		s.calmAfter = now + 2.0f;
		s.anchorTime = now;
		MoveWay(pBot, s.dropDir, pBot->m_fMaxSpeed);
		pev->button &= ~IN_DUCK;
		pev->button |= IN_FORWARD;
		if (!s.bDropJumped && bGround)
		{
			pev->button |= IN_JUMP;
			s.bDropJumped = true;
		}
	}
}

// Right before the move goes to the engine. A speed that is not a number (or too big to be
// squared) turns the player's velocity into NaN after PM_CheckVelocity has run, and the engine's
// PM_RecursiveHullCheck then never returns: the whole server hangs. Such a move is dropped and
// written down, to find where it comes from.
void NavGuard(CBot* pBot)
{
	// a human who moved this far in one frame has been teleported (or has respawned)
	static Vector s_last[33], s_from[33];
	static float s_jumpAt[33], s_logAt[33];
	entvars_t* pev = pBot->pev;
	const float now = gpGlobals->time;
	for (int i = 1; i <= gpGlobals->maxClients && i < 33; i++)
	{
		edict_t* p = INDEXENT(i);
		if (!p || p->free || !p->v.netname || (p->v.flags & FL_FAKECLIENT) || UTIL_GetBotPointer(p) != nullptr)
			continue;
		if ((p->v.origin - s_last[i]).Length() > 150.0f)
		{
			s_from[i] = s_last[i];
			s_jumpAt[i] = now;
		}
		s_last[i] = p->v.origin;
	}

	const auto bad = [](const float v) { return !std::isfinite(v) || std::fabs(v) > 10000.0f; };
	bool bAngles = false;
	for (int k = 0; k < 3; k++)
		bAngles = bAngles || bad(pev->angles[k]);
	if (!bad(pBot->m_fMoveSpeed) && !bad(pBot->m_fStrafeSpeed) && !bad(pBot->m_fUpSpeed) && !bAngles)
		return;

	NavState& s = StateOf(pBot);
	const int me = ENTINDEX(pBot->m_pEdict);
	const int slot = me > 0 && me < 33 ? me : 0;
	if (s_logAt[slot] > now || now - s_logAt[slot] >= 2.0f) // the map's clock starts anew on a new map
	{
		s_logAt[slot] = now;
		char text[512];
		snprintf(text, sizeof(text), "BAD MOVE %s: move %g %g %g, maxspeed %g (game %g), angles %g %g %g, at %.0f %.0f %.0f, velocity %g %g %g, buttons %x",
			STRING(pev->netname), pBot->m_fMoveSpeed, pBot->m_fStrafeSpeed, pBot->m_fUpSpeed, pBot->m_fMaxSpeed, pev->maxspeed,
			pev->angles.x, pev->angles.y, pev->angles.z, pev->origin.x, pev->origin.y, pev->origin.z,
			pev->velocity.x, pev->velocity.y, pev->velocity.z, pev->button);
		Log(text);
		ALERT(at_logged, "RCBot: %s\n", text);
		snprintf(text, sizeof(text), "  drop left %.2f dir %g %g %g, bounce left %.2f, hop %d, mode %d, enemy %s",
			s.dropUntil - now, s.dropDir.x, s.dropDir.y, s.dropDir.z, s.bounceUntil - now, s.hopPhase, static_cast<int>(s.mode),
			pBot->m_pEnemy ? STRING(pBot->m_pEnemy->v.netname) : "none");
		Log(text);
		for (int i = 1; i < 33; i++)
		{
			edict_t* p = INDEXENT(i);
			if (!p || p->free || !p->v.netname || (p->v.flags & FL_FAKECLIENT) || UTIL_GetBotPointer(p) != nullptr)
				continue;
			snprintf(text, sizeof(text), "  human %s at %.0f %.0f %.0f, last jumped %.2f s ago from %.0f %.0f %.0f", STRING(p->v.netname),
				p->v.origin.x, p->v.origin.y, p->v.origin.z, now - s_jumpAt[i], s_from[i].x, s_from[i].y, s_from[i].z);
			Log(text);
		}
	}

	if (bad(pBot->m_fMoveSpeed))
		pBot->m_fMoveSpeed = 0;
	if (bad(pBot->m_fStrafeSpeed))
		pBot->m_fStrafeSpeed = 0;
	if (bad(pBot->m_fUpSpeed))
		pBot->m_fUpSpeed = 0;
	if (bad(pBot->m_fMaxSpeed))
		pBot->m_fMaxSpeed = 290.0f;
	for (int k = 0; k < 3; k++)
		if (bad(pev->angles[k]))
			pev->angles[k] = 0;
	s.dropUntil = 0;
}

// after NavFrame, right before the bot's move goes to the engine
bool NavHasPowerUp(const edict_t* pEdict)
{
	return PowerUpCarrier() == pEdict;
}

void NavTrips(CBot* pBot)
{
	entvars_t* pev = pBot->pev;
	NavState& s = StateOf(pBot);
	if (pev->deadflag != DEAD_NO || pev->health <= 0 || (pev->flags & FL_FROZEN))
	{
		s.tripPhase = 0;
		s.backUntil = 0;
		s.bounceUntil = s.bounceOn = 0;
		s.dropUntil = 0;
		if (s.hopPhase == 3 && (pev->deadflag != DEAD_NO || pev->health <= 0))
			HopLog(pBot, "died jumping over a beam");
		s.hopPhase = 0;
		return;
	}
	PlantTrips(pBot, s);
	Drop(pBot, s);
	BeamGuard(pBot, s);
	Bounce(pBot, s);
}

void NavFrame(CBot* pBot)
{
	NavState& s = StateOf(pBot);
	entvars_t* pev = pBot->pev;
	const float now = gpGlobals->time;

	const bool gap = now - s.lastFrame > 0.5f || now < s.lastFrame;
	s.lastFrame = now;
	if (gap)
	{
		s.mode = NAV_IDLE;
		s.node = -1;
		s.nextSearch = now + 3.0f;
		s.nextWalk = now + RANDOM_FLOAT(5.0f, 20.0f);
		s.lastHealth = pev->health;
		s.anchor = pev->origin;
		s.anchorTime = now;
		s.bFalling = s.bFloorSeen = false;
	}

	LogDrop(pBot, s);

	if (s_nextSave > now + 10.0f)
		s_nextSave = 0;
	if (s_nextSave < now)
	{
		s_nextSave = now + 10.0f;
		NavFlush();
	}
	if (s_nextLog > now + 60.0f)
		s_nextLog = 0;
	if (s_nextLog < now)
	{
		s_nextLog = now + 60.0f;
		int botPoints = 0;
		for (int i = 0; i < num_waypoints; i++)
			if (s_botPoint[i] && !(waypoints[i].flags & W_FL_DELETED))
				botPoints++;
		char text[256];
		snprintf(text, sizeof(text), "points=%d bot=%d new_points=%d new_links=%d stuck=%d blocked=%d walks=%d done=%d item_goals=%d item_runs=%d items_banned=%d stood=%d confirmed=%d lifts=%d rides=%d combat_runs=%d presses=%d climbs=%d learned=%d jump_tries=%d jumps_learned=%d jumps=%d",
			num_waypoints, botPoints, s_newPoints, s_newLinks, s_stuck, static_cast<int>(s_blocked.size()), s_walks, s_walksDone, s_itemGoals, s_itemRuns, s_banned, s_stood, static_cast<int>(s_confirmed.size()),
			static_cast<int>(s_lifts.size()), s_rides, s_combatRuns, s_presses, s_climbs, s_learned,
			s_jumpTries, s_jumpsLearned, s_jumps);
		Log(text);
	}

	if (pev->deadflag != DEAD_NO || pev->health <= 0 || (pev->flags & FL_FROZEN))
	{
		s.mode = NAV_IDLE;
		s.climbedTime = 0;
		s.node = -1;
		s.want = -1;
		s.nearSince = 0;
		s.anchorTime = now;
		return;
	}

	// the bots jump only in their own jumps below
	pev->button &= ~IN_JUMP;

	AutoPoints();

	if (!s_laddersFound && s_loaded && now > 5.0f)
	{
		FindLadders();
		FindStrike();
		MirrorLadderWays();
	}
	if (Swim(pBot, s))
		return;
	if (s.mode == NAV_CLIMB)
	{
		Climb(pBot, s);
		return;
	}
	if (s.mode == NAV_LEARN)
	{
		Learn(pBot, s);
		return;
	}
	if (s.mode == NAV_JUMP)
	{
		Jumping(pBot, s);
		return;
	}
	if (s.mode == NAV_RUNON)
	{
		if (s_strike != STRIKE_ON)
		{
			if (!Fighting(pBot, s))
				Record(pBot->m_pEdict, s, false);
			else
			{
				s.node = -1;
				s.offGround = 0;
				s.bGround = false;
			}
			RunningOn(pBot, s);
			return;
		}
		EndRunOn(pBot, s, "siren", true); // the bunker comes first
	}

	if (KeepFromUnder(pBot, s))
	{
		s.heldFrame = now;
		return;
	}

	if (s.mode == NAV_LIFT)
	{
		if (s.lift >= 0 && s.lift < static_cast<int>(s_lifts.size()))
		{
			Ride(pBot, s);
			return;
		}
		s.mode = NAV_IDLE;
	}
	// only a ride presses a lift's button, whatever else in the bot wants to use it
	for (const Lift& l : s_lifts)
		if (((l.button->v.absmin + l.button->v.absmax) * 0.5f - pev->origin).Length() < 120.0f)
			pev->button &= ~IN_USE;

	// his way goes up a lift and he is at its foot
	if (!LiftResting(s))
	for (size_t k = 0; k < s_lifts.size(); k++)
	{
		const Lift& l = s_lifts[k];
		if (pBot->m_iCurrentWaypointIndex != l.pTop || (pev->origin - l.bottom).Length2D() > 100.0f ||
			std::fabs(pev->origin.z - l.bottom.z) > 24.0f || !(pev->flags & FL_ONGROUND))
			continue;
		StopWalking(pBot, s);
		s.mode = NAV_LIFT;
		s.lift = static_cast<int>(k);
		s.pressTime = 0;
		s.deadline = now + 12.0f;
		Ride(pBot, s);
		return;
	}

	if (StartClimb(pBot, s) || StartJump(pBot, s))
		return;

	LookAtStrike();
	if (Rush(pBot, s))
		return;

	const bool bFighting = Fighting(pBot, s);
	const bool bOnGround = (pev->flags & FL_ONGROUND) != 0;

	if (!bFighting)
		Record(pBot->m_pEdict, s, false);
	else
	{
		s.node = -1;
		s.offGround = 0;
		s.bGround = false;
	}

	if (s.want != -1)
	{
		const edict_t* p = INDEXENT(s.want);
		const float age = now - s.wantSince;
		if (!IsItem(p))
		{
			s_items.erase(s.want); // somebody has taken it, so it can be taken
			s.want = -1;
		}
		else if (!ForHim(pBot, p))
			s.want = -1;
		else if (age < 0 || age > WANT_TIME)
			GiveUp(s, s.nearSince != 0);
		else if ((p->v.origin - pev->origin).Length2D() < 200.0f)
		{
			if (s.nearSince == 0 || s.nearSince > now)
				s.nearSince = now;
			else if (now - s.nearSince > NEAR_TIME)
			{
				s.taken[s.want] = now;
				GiveUp(s, true);
				StopWalking(pBot, s);
				return;
			}
		}
	}

	if (bFighting || s.anchorTime > now || (pev->origin - s.anchor).Length() > 200.0f)
	{
		s.anchor = pev->origin;
		s.anchorTime = now;
	}
	else if (now - s.anchorTime > STAND_TIME)
	{
		// treading on one spot: drop the goal and go somewhere else
		s.anchorTime = now;
		s_stood++;
		char text[200];
		snprintf(text, sizeof(text), "bot stood at %.0f %.0f %.0f, wanted %s", pev->origin.x, pev->origin.y,
			pev->origin.z, s.want != -1 ? STRING(INDEXENT(s.want)->v.classname) : "-");
		Log(text);
		// the way he was treading on
		const int to = pBot->m_iCurrentWaypointIndex;
		int from = pBot->m_iPrevWaypointIndex;
		if (to >= 0 && to < num_waypoints && (from < 0 || from >= num_waypoints || !Linked(from, to)))
			from = PointNear(pev->origin, 96.0f);
		if (from >= 0 && to >= 0 && from < num_waypoints && to < num_waypoints && from != to)
		{
			const Vector a = waypoints[from].origin, b = waypoints[to].origin;
			snprintf(text, sizeof(text), "  on the way %.0f %.0f %.0f -> %.0f %.0f %.0f%s", a.x, a.y, a.z, b.x, b.y, b.z,
				Linked(from, to) ? "" : " (no link)");
			Log(text);
			NavLinkFailed(pBot, from, to);
		}
		if (s.want != -1)
		{
			s.taken[s.want] = now;
			GiveUp(s, true);
		}
		StopWalking(pBot, s);
		s.nextSearch = now + 3.0f;
		s.node = -1;
		if (Explore(pBot, s))
			Steer(pBot, s);
		else
			DropOff(pBot, s);
		return;
	}

	if (s.mode == NAV_COMBAT)
	{
		const float left = (s.target - pev->origin).Length2D();
		if (left < s.bestDist - 8.0f)
		{
			s.bestDist = left;
			s.progressTime = now;
		}
		if (bOnGround)
			s.airSince = 0;
		else if (s.airSince == 0)
			s.airSince = now;
		if (s.want == -1 || left < 16.0f || now > s.deadline || now - s.progressTime > 1.0f ||
			pev->movetype != MOVETYPE_WALK || (s.airSince != 0 && now - s.airSince > 0.35f))
		{
			s.mode = NAV_IDLE; // the fight goes on, its tasks stay
			s.nextCombat = now + (left < 48.0f ? 0.5f : 3.0f);
			return;
		}
		StrafeTo(pBot, s.target);
		return;
	}
	if (s_strike != STRIKE_NONE && s.mode == NAV_IDLE)
		return;
	if (bFighting && s.mode == NAV_IDLE && bOnGround && pev->movetype == MOVETYPE_WALK && pev->waterlevel <= 1 &&
		!(pev->flags & FL_DUCKING) && !(s.nextCombat > now && s.nextCombat < now + 4.0f))
	{
		s.nextCombat = now + 0.5f;
		if (CombatGrab(pBot, s))
		{
			StrafeTo(pBot, s.target);
			return;
		}
	}

	if (s.mode == NAV_DIRECT && pBot->m_pEnemy != nullptr)
	{
		StopWalking(pBot, s);
		return;
	}

	if (s.mode != NAV_IDLE)
	{
		const float left = (s.target - pev->origin).Length2D();
		if (left < s.bestDist - 8.0f)
		{
			s.bestDist = left;
			s.progressTime = now;
		}

		if (bOnGround)
		{
			s.airSince = 0;
		}
		else if (s.airSince == 0)
			s.airSince = now;

		// before the failure checks: against the button he gets no nearer
		if (s.button >= 0 && !bFighting && bOnGround && PressButton(pBot, s))
			return;

		bool bFailed = now > s.deadline || now - s.progressTime > 1.0f || pev->movetype != MOVETYPE_WALK ||
			(s.airSince != 0 && now - s.airSince > 0.35f) || (pev->flags & FL_DUCKING);

		if (bOnGround)
		{
			if (s.lastGroundZ - pev->origin.z > 40.0f)
				bFailed = true;
			s.lastGroundZ = pev->origin.z;
		}

		if (!bFailed && left < (s.button >= 0 ? 6.0f : 48.0f) && bOnGround)
		{
			s_walksDone++;
			StopWalking(pBot, s);
			return;
		}

		if (bFailed || bFighting)
		{
			StopWalking(pBot, s);
			s.nextSearch = now + 3.0f;
			return;
		}

		Steer(pBot, s);
		return;
	}

	if (!bOnGround || pev->movetype != MOVETYPE_WALK || pev->waterlevel > 1 || (pev->flags & FL_DUCKING))
		return;
	if (s.nextSearch > now && s.nextSearch < now + 7.0f)
		return;
	s.nextSearch = now + 1.0f;

	// nobody moves him: on a new map there are no ways yet, he has to find them himself
	if (bFighting || pev->velocity.Length2D() > 30.0f || now - s.stillSeen > 3.5f || s.stillSince > now)
		s.stillSince = now;
	s.stillSeen = now;
	if (now - s.stillSince >= 0.9f)
	{
		// a long way to a new place first; none: maybe he is up on a box
		const bool bWalk = Explore(pBot, s);
		if (!bWalk && DropOff(pBot, s))
		{
			s.stillSince = now;
			return;
		}
		if (bWalk || Explore(pBot, s, true))
		{
			s.stillSince = now;
			s.nextSearch = 0;
			Steer(pBot, s);
			return;
		}
	}

	// no waypoint around: walk to the nearest one that can be walked to
	if (WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, -1, false, false, false, nullptr) == -1)
	{
		std::vector<std::pair<float, int>> near;
		for (int i = 0; i < num_waypoints; i++)
		{
			const float d = (waypoints[i].origin - pev->origin).Length();
			if (Usable(i) && d < 1500.0f)
				near.push_back(std::make_pair(d, i));
		}
		std::sort(near.begin(), near.end());
		for (size_t k = 0; k < near.size() && k < 8; k++)
		{
			const Vector v = waypoints[near[k].second].origin;
			if (CanWalkStraight(pev->origin, v, pBot->m_pEdict))
			{
				StartWalking(pBot, s, v, near[k].first / 150.0f + 2.0f);
				Steer(pBot, s);
				break;
			}
		}
		return;
	}

	if (!bFighting)
	{
		// a button wins unless an item is nearer than its distance / 1.2
		Vector stand;
		float distance = 0;
		const int button = FindButton(pBot, s, stand, distance);
		if (GrabNearItem(pBot, s, button == -1 ? ITEM_RANGE : std::min(ITEM_RANGE, distance / BUTTON_WEIGHT)))
		{
			Steer(pBot, s);
			return;
		}
		if (button != -1)
		{
			StartWalking(pBot, s, stand, distance / 150.0f + 2.0f);
			s.button = button;
			s.pressed[button] = now; // got there or not, he leaves it alone for a while
			Steer(pBot, s);
			return;
		}
		if (StartLearn(pBot, s) || TryJump(pBot, s))
			return;
	}

	// now and then run off the known way to find new places
	if (!bFighting && !(s.nextWalk > now && s.nextWalk < now + 30.0f))
	{
		s.nextWalk = now + RANDOM_FLOAT(12.0f, 25.0f);
		if (Explore(pBot, s))
			Steer(pBot, s);
	}
}

void NavLog(const char* text)
{
	Log(text);
}

// navigation is not moving him: no ladder, jump, lift, run to an item or the bunker
bool NavFree(CBot* pBot)
{
	const NavState& s = StateOf(pBot);
	return s.mode == NAV_IDLE && s_strike == STRIKE_NONE && s.heldFrame != gpGlobals->time && s.tripPhase == 0 &&
		!(s.backUntil > gpGlobals->time && s.backUntil < gpGlobals->time + 5.0f);
}

// for a step in a fight: no wall, no floor more than a step down, no lava, beam or hurt
bool NavSafeWay(CBot* pBot, const Vector& dir, const float distance)
{
	if (dir.Length() < 0.5f)
		return true;
	const Vector from = pBot->pev->origin;
	if (BeamAhead(from, dir, distance + 16.0f))
		return false;
	const Vector up(0, 0, 18);
	Vector last = from + up;
	for (float d = 24.0f; d < distance + 24.0f; d += 24.0f)
	{
		const Vector over = from + dir * std::min(d, distance) + up;
		TraceResult tr;
		(*g_engfuncs.pfnTraceHull)(last, over, 1 /*ignore monsters*/, human_hull, pBot->m_pEdict, &tr);
		if (tr.fStartSolid || tr.flFraction < 1.0f)
			return false;
		(*g_engfuncs.pfnTraceHull)(over, over - Vector(0, 0, 66), 1, human_hull, pBot->m_pEdict, &tr);
		if (tr.fStartSolid || tr.flFraction >= 1.0f)
			return false;
		const Vector at = tr.vecEndPos;
		const int contents = POINT_CONTENTS(at - Vector(0, 0, 35));
		if (contents == CONTENTS_LAVA || contents == CONTENTS_SLIME)
			return false;
		edict_t* hurt = nullptr;
		while (!FNullEnt(hurt = FIND_ENTITY_BY_STRING(hurt, "classname", "trigger_hurt")))
			if (hurt->v.solid == SOLID_TRIGGER && at.x >= hurt->v.absmin.x && at.x <= hurt->v.absmax.x &&
				at.y >= hurt->v.absmin.y && at.y <= hurt->v.absmax.y &&
				at.z - 36 <= hurt->v.absmax.z && at.z + 36 >= hurt->v.absmin.z)
				return false;
		last = over;
	}
	return true;
}
