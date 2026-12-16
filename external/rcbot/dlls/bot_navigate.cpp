/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */

#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#else
#include "dllapi.h"
#include "meta_api.h"
#endif

#include "cbase.h"

#include "bot.h"
#include "waypoint.h"
#include "navbot.h"

#include <algorithm>
#include <vector>

static std::FILE* fp;

extern WAYPOINTS waypoints;
extern CWaypointLocations WaypointLocations;
extern CBotGlobals gBotGlobals;

AStarNode::AStarNode() : m_iWaypoint(-1), m_fCost(0.0f), m_fHeuristic(0.0f), m_iParent(0), flags(0)
{
}

bool AStarNode::heuristicSet() const
{
	return (flags & FL_ASTAR_HEURISTIC) == FL_ASTAR_HEURISTIC;
}

void AStarNode::setHeuristic(const float botDist, const float goalDist, const bool bIsTeleport)
{
	if (bIsTeleport)
		m_fHeuristic = goalDist;
	else
		m_fHeuristic = botDist + goalDist;

	flags |= FL_ASTAR_HEURISTIC;
}

bool AStarNode::hasParent() const
{
	return (flags & FL_ASTAR_PARENT) == FL_ASTAR_PARENT;
}

bool AStarNode::isOpen() const
{
	return (flags & FL_ASTAR_OPEN) == FL_ASTAR_OPEN;
}

bool AStarNode::isClosed() const
{
	return (flags & FL_ASTAR_CLOSED) == FL_ASTAR_CLOSED;
}

void AStarNode::unClose()
{
	flags &= ~FL_ASTAR_CLOSED;
}

void AStarNode::close()
{
	flags |= FL_ASTAR_CLOSED;
}

void AStarNode::unOpen()
{
	flags &= ~FL_ASTAR_OPEN;
}

void AStarNode::open()
{
	flags |= FL_ASTAR_OPEN;
}

float AStarNode::getHeuristic() const
{
	return m_fHeuristic;
}

short AStarNode::getParent() const
{
	return m_iParent;
}

void AStarNode::setParent(const short iWpt)
{
	m_iParent = iWpt;
	flags |= FL_ASTAR_PARENT;
}

bool AStarNode::precedes(const AStarNode* b) const
{
	return m_fCost + getHeuristic() < b->m_fCost + b->getHeuristic();
}

bool AStarNode::operator()(const AStarNode* a, const AStarNode* b) const
{
	return a < b;
}

bool AStarNode::operator<(const AStarNode* b) const
{
	return precedes(b);
}
bool CompareAStarNode(AStarNode* a, AStarNode* b)
{
	return a->precedes(b);
}
int BotNavigate_AStarAlgo(CBot* pBot, int iFrom, int iTo, bool bContinue)
{
	dataStack<int> sTempList;
	dataUnconstArray<AStarNode*>* sOpenList;

	AStarNode* aPathsFound;
	AStarNode* sCurrNodeInfo = nullptr;
	AStarNode* sSuccNodeInfo = nullptr;

	float fMinCost;
	float fOldCost;
	float fCurCost;

	int iNextWaypoint = -1;
	int iCurrentNode;
	int iSuccNode;
	bool bFoundGoal = false;
	bool bDeleteLoopPath = false;

	WAYPOINT* pSuccWpt;
	WAYPOINT* pCurWpt;

	PATH* pPath;
	int iPathIndex;

	sOpenList = &pBot->sOpenList;
	aPathsFound = pBot->aPathsFound;


	TraceResult tr;

	if (iTo == -1 || iFrom == -1)
	{
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "AStarAlgo() %s has no goal/current waypoint.", pBot->m_szBotName);

		return -1;
	}











	if (!bContinue)
	{


		std::fill_n(aPathsFound, MAX_WAYPOINTS, AStarNode());


		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
		{
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "AStarAlgo() %s finding path from %d to %d", pBot->m_szBotName, iFrom, iTo);
		}

		sOpenList->Clear();
		AStarNode* curr = &aPathsFound[iFrom];
		curr->open();
		curr->m_iWaypoint = iFrom;
		curr->setHeuristic(pBot->DistanceFrom(waypoints[iFrom].origin), (waypoints[iFrom].origin - waypoints[iTo].origin).Length());
		sOpenList->Add(&aPathsFound[iFrom]);
		pBot->iDetPackWaypoints.Clear();
	}
	else
	{
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
		{
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "AStarAlgo() %s continuing to find path from %d to %d", pBot->m_szBotName, iFrom, iTo);
		}
	}


	sCurrNodeInfo = &aPathsFound[iFrom];

	int iLoops = 0;
	const int iMaxLoops = pBot->m_Profile.m_iPathRevs;

	bool bBotCanUseFlyWpt;
	bool bBotCanUseWallStickWpt;

	bBotCanUseFlyWpt = gBotGlobals.IsMod(MOD_NS) && ((pBot->IsMarine() && pBot->HasJetPack()) || ((pBot->IsFade() && pBot->
		hasBlink()) || pBot->IsLerk()));
	bBotCanUseWallStickWpt = gBotGlobals.IsMod(MOD_TS) || (gBotGlobals.IsMod(MOD_NS) && bBotCanUseFlyWpt || pBot->IsSkulk());
	if ((gBotGlobals.IsMod(MOD_GEARBOX) && pBot->HasWeapon(static_cast<int>(GearboxWeapon::GRAPPLE))) || gBotGlobals.IsMod(MOD_DMC)) {
		bBotCanUseFlyWpt = true;
	}

	Vector vGoalWptOrigin = WaypointOrigin(iTo);
	Vector vOrigin;

	int iSuccNodeFlags;

	bool m_bIsLerk = pBot->IsLerk();

	int iBotTeam = pBot->GetTeam();
	bool bCanThrowGren = pBot->HasWeapon(VALVE_WEAPON_HANDGRENADE);

	bool bIsTeleport;
	int iPrevWpt = -1;

	while (bFoundGoal == false && !sOpenList->IsEmpty() && iLoops < iMaxLoops)
	{
		iLoops++;

		iCurrentNode = -1;

		fMinCost = 0.0f;
		int bestIndex = 0;

		bestIndex = sOpenList->GetBestNode(CompareAStarNode);

		sCurrNodeInfo = (*sOpenList)[bestIndex];

		iCurrentNode = sCurrNodeInfo->m_iWaypoint;
		sCurrNodeInfo->unOpen();
		sOpenList->RemoveByIndex(bestIndex);

		bFoundGoal = iCurrentNode == iTo;

		if (bFoundGoal)
			break;

		pBot->m_FailedGoals.Remove(iCurrentNode);

		pCurWpt = &waypoints[iCurrentNode];
		vOrigin = WaypointOrigin(iCurrentNode);

		pPath = nullptr;
		iPathIndex = 0;


		bDeleteLoopPath = false;

		while ((iSuccNode = WaypointFindPath(&pPath, &iPathIndex, iCurrentNode, iBotTeam)) != -1)
		{
			if (iSuccNode == iCurrentNode)
			{
				bDeleteLoopPath = true;
				continue;
			}
			if (iPrevWpt != -1 && iPrevWpt == iSuccNode)
			{
				continue;
			}


			if (pBot->m_stFailedPaths.Violate(pPath))
			{
				continue;
			}

			iSuccNodeFlags = WaypointFlags(iSuccNode);

			if (iBotTeam != -1 && iSuccNodeFlags & W_FL_TEAM_SPECIFIC &&
				(iSuccNodeFlags & W_FL_TEAM) != iBotTeam)
			{
				continue;
			}

			if (NavAvoid(pBot, iCurrentNode, iSuccNode))
				continue;

			if (iSuccNodeFlags & W_FL_UNREACHABLE)
				continue;



















			if (iSuccNodeFlags & W_FL_CROUCH)
			{
				if (gBotGlobals.IsNS() && pBot->IsOnos())
					continue;
			}

			if (gBotGlobals.IsMod(MOD_GEARBOX))
			{

				if (iSuccNodeFlags & W_FL_PAIN)
				{
					edict_t* pent = nullptr;
					bool bFound = false;
					edict_t* pNearest = nullptr;
					float fNearestDist = 0;

					while ((pent = UTIL_FindEntityInSphere(pent, WaypointOrigin(iSuccNode), 64)) != nullptr)
					{
						if (!std::strcmp("trigger_hurt", STRING(pent->v.classname)))
						{
							if (!(pent->v.spawnflags & 8) && pent->v.solid == SOLID_TRIGGER)
							{
								float fDist = (AbsOrigin(pent) - WaypointOrigin(iSuccNode)).Length();

								if (!pNearest || fDist < fNearestDist)
								{
									pNearest = pent;
									fNearestDist = fDist;
								}
							}
						}
					}

					if (pNearest)
						continue;
				}
			}

			if (gBotGlobals.IsNS() && iSuccNodeFlags & W_FL_WALL_STICK)
			{
				if (!bBotCanUseWallStickWpt)
				{
					continue;
				}
			}

			if (iSuccNodeFlags & W_FL_FLY && !bBotCanUseFlyWpt)
			{
				if (iSuccNodeFlags & W_FL_WALL_STICK && bBotCanUseWallStickWpt)
				{
				}
				else
					continue;
			}

			if (iSuccNodeFlags & W_FL_OPENS_LATER)
			{
				UTIL_TraceLine(vOrigin, WaypointOrigin(iSuccNode), ignore_monsters, dont_ignore_glass, nullptr, &tr);


				if (tr.flFraction < 1.0f)
				{





















































					{
						continue;
					}
				}
			}

			fCurCost = sCurrNodeInfo->m_fCost;

			bIsTeleport = (pCurWpt->flags & W_FL_TELEPORT) == W_FL_TELEPORT;
			if (!bIsTeleport)
				fCurCost += (waypoints[iSuccNode].origin - waypoints[iCurrentNode].origin).Length();


			sSuccNodeInfo = &aPathsFound[iSuccNode];

			if (sSuccNodeInfo->isOpen() || sSuccNodeInfo->isClosed())
			{
				if (sSuccNodeInfo->hasParent())
				{
					fOldCost = sSuccNodeInfo->m_fCost;

					if (fOldCost < fCurCost)
						continue;
				}
				else
					continue;
			}

			pSuccWpt = &waypoints[iSuccNode];

			sSuccNodeInfo->unClose();

			sSuccNodeInfo->setParent(iCurrentNode);

			sSuccNodeInfo->m_fCost = fCurCost;

			sSuccNodeInfo->m_iWaypoint = iSuccNode;

			if (!sSuccNodeInfo->heuristicSet())
				sSuccNodeInfo->setHeuristic(pBot->DistanceFrom(pSuccWpt->origin), (vGoalWptOrigin - pSuccWpt->origin).Length(), bIsTeleport);

			if (!sSuccNodeInfo->isOpen())
			{
				sOpenList->Add(sSuccNodeInfo);
				sSuccNodeInfo->open();
			}
		}

		sCurrNodeInfo->close();

		iPrevWpt = iCurrentNode;

		if (bDeleteLoopPath)
			WaypointDeletePath(iCurrentNode, iCurrentNode);
	}

	if (!bFoundGoal && iLoops >= iMaxLoops)
		return -2;

	sOpenList->Clear();

	if (!bFoundGoal)
	{
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "AStarAlgo() %s could not find path from wpt: %d to wpt: %d", pBot->m_szBotName, iFrom, iTo);

		if (!pBot->m_stFailedPaths.ClearViolatedPaths())
		{
			if (!pBot->m_FailedGoals.IsMember(iTo))
			{
				pBot->m_FailedGoals.Push(iTo);
				pBot->m_fNextClearFailedGoals = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);
			}
			else
				pBot->m_FailedGoals.Remove(iTo);
		}

		return -1;
	}

	iCurrentNode = iTo;

	iLoops = 0;

	pBot->m_stBotPaths.Destroy();

	while (iCurrentNode != -1 && iCurrentNode != iFrom && iLoops < MAX_WAYPOINTS)
	{
		iLoops++;
		pBot->m_stBotPaths.Push(iCurrentNode);

		iNextWaypoint = iCurrentNode;

		sSuccNodeInfo = &aPathsFound[iCurrentNode];


		iCurrentNode = sSuccNodeInfo->getParent();
	}

	if (iLoops == MAX_WAYPOINTS)
	{
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "AStarAlgo() %s Too many waypoints to go to", pBot->m_szBotName);

		pBot->m_stBotPaths.Destroy();

		return -1;
	}

	return iNextWaypoint;
}

void BotTurnAtWall(const CBot* pBot, const TraceResult* tr)
{
	edict_t* pEdict = pBot->m_pEdict;
	float Z;


	Vector Normal = UTIL_VecToAngles(tr->vecPlaneNormal);


	float Y = pEdict->v.v_angle.y;
	Y = Y + 180;
	if (Y > 359) Y -= 360;


	Normal.y = Normal.y - 180;
	if (Normal.y < 0)
		Normal.y += 360;


	float Y1 = Normal.y - 90;
	if (RANDOM_LONG(1, 100) <= 50)
	{
		Y1 = Y1 - RANDOM_FLOAT(5.0f, 20.0f);
	}
	if (Y1 < 0) Y1 += 360;

	float Y2 = Normal.y + 90;
	if (RANDOM_LONG(1, 100) <= 50)
	{
		Y2 = Y2 + RANDOM_FLOAT(5.0f, 20.0f);
	}
	if (Y2 > 359) Y2 -= 360;


	float D1 = std::fabs(Y - Y1);
	if (D1 > 179) D1 = std::fabs(D1 - 360);
	float D2 = std::fabs(Y - Y2);
	if (D2 > 179) D2 = std::fabs(D2 - 360);


	if (D1 > D2)
		Z = Y1;
	else
		Z = Y2;


	if (Z > 180)
		UTIL_FixFloatAngle(&Z);

	pEdict->v.ideal_yaw = Z;
}

bool BotCantMoveForward(const CBot* pBot, TraceResult* tr)
{
	const edict_t* pEdict = pBot->m_pEdict;


	UTIL_MakeVectors(pEdict->v.v_angle);


	Vector v_src = pEdict->v.origin + pEdict->v.view_ofs;
	Vector v_forward = v_src + gpGlobals->v_forward * 40;

	UTIL_TraceLine(v_src, v_forward, dont_ignore_monsters,
		pEdict->v.pContainingEntity, tr);

	if (tr->flFraction < 1.0f)
	{
		return !BotCanDuckUnder(pBot);
	}


	v_src = pEdict->v.origin;
	v_forward = v_src + gpGlobals->v_forward * 40;

	UTIL_TraceLine(v_src, v_forward, dont_ignore_monsters,
		pEdict->v.pContainingEntity, tr);

	if (tr->flFraction < 1.0f)
	{
		return !BotCanJumpUp(pBot);
	}

	return false;
}

bool BotCanJumpUp(const CBot* pBot)
{

	TraceResult tr;
	const edict_t* pEdict = pBot->m_pEdict;


	Vector v_jump = pEdict->v.v_angle;
	v_jump.x = 0;
	v_jump.z = 0;

	UTIL_MakeVectors(v_jump);


	Vector v_source = pEdict->v.origin + Vector(0, 0, -36 + (MAX_JUMP_HEIGHT + 1));
	Vector v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * 16 + Vector(0, 0, -36 + 46);
	v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * -16 + Vector(0, 0, -36 + 46);
	v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;


	v_source = pEdict->v.origin + gpGlobals->v_forward * 24;

	v_source.z = v_source.z + 108;

	v_dest = v_source + Vector(0, 0, -99);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * 16 + gpGlobals->v_forward * 24;
	v_source.z = v_source.z + 108;
	v_dest = v_source + Vector(0, 0, -99);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * -16 + gpGlobals->v_forward * 24;
	v_source.z = v_source.z + 108;
	v_dest = v_source + Vector(0, 0, -99);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	return true;
}

bool BotCanDuckUnder(const CBot* pBot)
{

	TraceResult tr;
	const edict_t* pEdict = pBot->m_pEdict;


	Vector v_duck = pEdict->v.v_angle;
	v_duck.x = 0;
	v_duck.z = 0;

	UTIL_MakeVectors(v_duck);


	Vector v_source = pEdict->v.origin + Vector(0, 0, -36 + 37);
	Vector v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * 16 + Vector(0, 0, -36 + 37);
	v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * -16 + Vector(0, 0, -36 + 37);
	v_dest = v_source + gpGlobals->v_forward * 24;

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
		return false;


	v_source = pEdict->v.origin + gpGlobals->v_forward * 24;
	v_source.z = v_source.z - 35;

	v_dest = v_source + Vector(0, 0, 72);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction >= 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * 16 + gpGlobals->v_forward * 24;
	v_source.z = v_source.z - 35;
	v_dest = v_source + Vector(0, 0, 72);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction >= 1.0f)
		return false;

	v_source = pEdict->v.origin + gpGlobals->v_right * -16 + gpGlobals->v_forward * 24;
	v_source.z = v_source.z - 35;
	v_dest = v_source + Vector(0, 0, 72);

	UTIL_TraceLine(v_source, v_dest, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction >= 1.0f)
		return false;

	return true;
}

bool BotCheckWallOnLeft(CBot* pBot)
{
	const edict_t* pEdict = pBot->m_pEdict;
	TraceResult tr;

	UTIL_MakeVectors(pEdict->v.v_angle);


	const Vector v_src = pEdict->v.origin;
	const Vector v_left = v_src + gpGlobals->v_right * -40;

	UTIL_TraceLine(v_src, v_left, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
	{
		if (pBot->m_fWallAtLeftTime < 1.0f)
			pBot->m_fWallAtLeftTime = gpGlobals->time;

		return true;
	}

	return false;
}

bool BotCheckWallOnRight(CBot* pBot)
{
	const edict_t* pEdict = pBot->m_pEdict;
	TraceResult tr;

	UTIL_MakeVectors(pEdict->v.v_angle);


	const Vector v_src = pEdict->v.origin;
	const Vector v_right = v_src + gpGlobals->v_right * 40;

	UTIL_TraceLine(v_src, v_right, dont_ignore_monsters,
		pEdict->v.pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
	{
		if (pBot->m_fWallAtRightTime < 1.0f)
			pBot->m_fWallAtRightTime = gpGlobals->time;

		return true;
	}

	return false;
}

int BotNavigate_FindNextWaypoint(CBot* pBot)
{
	extern CWaypointLocations WaypointLocations;

	if (pBot->m_iWaypointGoalIndex != -1 )
	{
		if (!pBot->m_stBotPaths.IsEmpty())
		{
			int iIndex = pBot->m_stBotPaths.Pop();

			if (iIndex != pBot->m_iCurrentWaypointIndex)
			{
				if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
					DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "%s missed out a waypoint in path", pBot->m_szBotName);


				while (!pBot->m_stBotPaths.IsEmpty())
				{
					iIndex = *pBot->m_stBotPaths.GetHeadInfoPointer();

					if (iIndex == pBot->m_iCurrentWaypointIndex)
						break;

					pBot->m_stBotPaths.Pop();
				}

				if (!pBot->m_stBotPaths.IsEmpty())
					return iIndex;

				if (pBot->m_iPrevWaypointIndex != -1)
				{
					PATH* pPath = BotNavigate_FindPathFromTo(pBot->m_iPrevWaypointIndex, pBot->m_iCurrentWaypointIndex, pBot->m_iTeam);

					if (pPath)
						pBot->m_stFailedPaths.AddFailedPath(pPath);
				}
			}
			else if (!pBot->m_stBotPaths.IsEmpty())
			{

				iIndex = *pBot->m_stBotPaths.GetHeadInfoPointer();

				return iIndex;
			}
			else
			{


				if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
					DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "%s reached goal waypoint", pBot->m_szBotName);
			}
		}
	}

	pBot->m_stBotPaths.Destroy();

	if (pBot->m_iWaypointGoalIndex == -1)
	{
		pBot->m_iWaypointGoalIndex = WaypointFindRandomGoal(pBot->m_pEdict, pBot->m_iTeam, &pBot->m_FailedGoals);
	}

	if (pBot->m_iCurrentWaypointIndex == -1)
		pBot->m_iCurrentWaypointIndex = NavCurrentPoint(pBot, WaypointLocations.NearestWaypoint(pBot->pev->origin, REACHABLE_RANGE, pBot->m_iLastFailedWaypoint, true, false, true));

	if (pBot->m_iCurrentWaypointIndex == -1)
	{
		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "BotFindNextWaypoint() %s has no current waypoint", pBot->m_szBotName);

		return 0;
	}

	return -1;
}

bool BotNavigate_UpdateWaypoint(CBot* pBot)
{
	float fDistance;

	WAYPOINT* wCurWpt;

	Vector vBotOrigin = pBot->pev->origin;
	Vector vWptOrigin;
	Vector vMoveVector;

	int iCurrWpt;
	int iWptFlags;

	bool bTouchedWpt = false;

	iCurrWpt = pBot->m_iCurrentWaypointIndex;

	if (pBot->m_iWaypointGoalIndex == -1)
	{
		if (pBot->m_pLastEnemy && EntityIsAlive(pBot->m_pLastEnemy))
			pBot->m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
		else
			pBot->m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

		if (pBot->m_iCurrentWaypointIndex == -1)
		{
			if (pBot->m_bNotFollowingWaypoint)
			{
				pBot->m_iCurrentWaypointIndex = NavCurrentPoint(pBot, WaypointLocations.NearestWaypoint(vBotOrigin, 200.0f, -1, false));
			}

			if (pBot->m_iCurrentWaypointIndex == -1)
			{
				bool getNew = !pBot->m_bMoveToIsValid;

				if (!getNew)
				{
					getNew = pBot->DistanceFrom(pBot->m_vMoveToVector, true) < BOT_WAYPOINT_TOUCH_DIST;
				}

				if (getNew)
				{
					pBot->SetMoveVector(BotNavigate_ScanFOV(pBot));

					pBot->m_bNotFollowingWaypoint = true;
				}
			}
		}
	}

	if (iCurrWpt != -1)
	{
		if (!pBot->HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			float fMaxWaypointSeeTime = 2.0f;

			if (gBotGlobals.IsNS() && pBot->IsSkulk() && pBot->m_iCurrentWaypointFlags & W_FL_WALL_STICK)
				fMaxWaypointSeeTime = 10.0f;
			if (pBot->m_fLastSeeWaypoint != 0.0f && pBot->m_fLastSeeWaypoint + fMaxWaypointSeeTime <= gpGlobals->time)
			{

				if (PATH* pFailed = BotNavigate_FindPathFromTo(pBot->m_iPrevWaypointIndex, pBot->m_iCurrentWaypointIndex, pBot->m_iTeam))
					pBot->m_stFailedPaths.AddFailedPath(pFailed);

				pBot->m_iCurrentWaypointIndex = NavCurrentPoint(pBot, WaypointLocations.NearestWaypoint(vBotOrigin, REACHABLE_RANGE, pBot->m_iLastFailedWaypoint, true, false, true));
				iCurrWpt = pBot->m_iCurrentWaypointIndex;

				if (CBotTask* pCurrentTask = pBot->m_Tasks.CurrentTask())
				{
					pCurrentTask->SetPathInfo(false);
				}

				if (pBot->m_iCurrentWaypointIndex != -1)
					pBot->m_fPrevWaypointDist = WaypointDistance(pBot->pev->origin, pBot->m_iCurrentWaypointIndex);

				pBot->m_fLastSeeWaypoint = 0.0f;
			}
			else if (pBot->m_fLastSeeWaypoint == 0.0f)
				pBot->m_fLastSeeWaypoint = gpGlobals->time;
		}
	}

	if (iCurrWpt == -1)
	{
		pBot->m_iCurrentWaypointIndex = NavCurrentPoint(pBot, WaypointLocations.NearestWaypoint(vBotOrigin, REACHABLE_RANGE, pBot->m_iLastFailedWaypoint, true, false, true));

		if (pBot->m_iCurrentWaypointIndex == -1)
		{
			if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
				DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "UpdateWaypoint() %s can't find a current waypoint", pBot->m_szBotName);

			return false;
		}
		else
			pBot->m_fPrevWaypointDist = WaypointDistance(pBot->pev->origin, pBot->m_iCurrentWaypointIndex);

		iCurrWpt = pBot->m_iCurrentWaypointIndex;
	}

	pBot->m_bNotFollowingWaypoint = false;

	wCurWpt = &waypoints[iCurrWpt];

	vWptOrigin = wCurWpt->origin;
	iWptFlags = wCurWpt->flags;

	fDistance = 0;

	vMoveVector = vWptOrigin;

	if (pBot->GetClimbType() != BOT_CLIMB_NONE)
		fDistance = (vWptOrigin - vBotOrigin).Length();
	else
	{
		float fzComp = vWptOrigin.z - pBot->pev->origin.z;

		if (fzComp < 0)
		{
			fzComp = -fzComp;
		}

		if (fzComp < 72)
			fDistance = (vWptOrigin - vBotOrigin).Length2D();
		else
			fDistance = (vWptOrigin - vBotOrigin).Length();
	}

	if (WaypointFlagsOnLadderOrFly(iWptFlags) || pBot->GetClimbType() == BOT_CLIMB_CLIMBING)
	{
		int iNextWaypoint = pBot->GetNextWaypoint();

		if (iNextWaypoint == iCurrWpt)
		{
			bTouchedWpt = true;
		}
		else if (pBot->m_iCurrentWaypointFlags & W_FL_FLY)
		{
			if (!pBot->CanFly())
				bTouchedWpt = true;
			else
				bTouchedWpt = vWptOrigin.z < pBot->pev->absmin.z && (vWptOrigin - vBotOrigin).Length2D() < 96;
		}
		else if (iNextWaypoint != -1 && WaypointFlagsOnLadderOrFly(waypoints[iNextWaypoint].flags))
		{
			int iLadderDir = pBot->GetLadderDir();
			int iNextLadderDir = pBot->GetLadderDir(true);
			bool bTouchingLadder = gBotGlobals.IsNS() && pBot->IsLerk() || (vWptOrigin - vBotOrigin).Length2D() <= pBot->pev->size.Length2D() / 2;

			bTouchedWpt = bTouchingLadder;

			if (!bTouchingLadder)
				bTouchedWpt = false;
			else
			{
				switch (iLadderDir)
				{
				case 0:
					bTouchedWpt = true;
					break;
				case -1:
					switch (iNextLadderDir)
					{
					case 0:
						bTouchedWpt = true;
						break;
					case -1:
						bTouchedWpt = vWptOrigin.z >= vBotOrigin.z;
						break;
					case 1:
						bTouchedWpt = true;
						break;
					}
					break;
				case 1:
					switch (iNextLadderDir)
					{
					case 0:
						bTouchedWpt = true;
						break;
					case -1:
						bTouchedWpt = true;
						break;
					case 1:
						bTouchedWpt = vWptOrigin.z <= vBotOrigin.z;
						break;
					}
					break;
				}
			}
		}
		else
		{
			if (pBot->IsOnLadder() && !(pBot->m_iCurrentWaypointFlags & W_FL_LADDER) && iNextWaypoint != -1 && pBot->m_iPrevWaypointIndex != -1)
			{
				if (WaypointOrigin(pBot->m_iCurrentWaypointIndex).z <= WaypointOrigin(pBot->m_iPrevWaypointIndex).z && (vBotOrigin - WaypointOrigin(iNextWaypoint)).Length2D() > 100.0f)
				{
					if (RANDOM_LONG(0, 1))
						pBot->Jump();
				}
			}
			if (pBot->IsLerk() || (vWptOrigin - vBotOrigin).Length2D() <= pBot->pev->size.Length2D() / 2)
			{
				float fzComp = vWptOrigin.z - pBot->pev->origin.z;

				if (fzComp < 0)
				{
					fzComp = -fzComp;
				}

				bTouchedWpt = fzComp <= pBot->pev->size.z / 2;
			}
			else
				bTouchedWpt = false;
		}
	}
	else if (iWptFlags & W_FL_HUMAN_TOWER)
	{
		edict_t* pPlayer = nullptr;

		while ((pPlayer = UTIL_FindEntityInSphere(pPlayer, vWptOrigin, 24.0f)) != nullptr)
		{
			if (pPlayer->v.flags & FL_CLIENT)
			{
				if (!*STRING(pPlayer->v.netname))
					continue;
				if (pPlayer->v.flags & FL_DUCKING || pPlayer->v.button & IN_DUCK)
				{
					break;
				}
			}
		}

		if (pBot->pev->origin.z < vWptOrigin.z - 16.0f)
			bTouchedWpt = false;
		else if (pPlayer)
		{
			bTouchedWpt = fDistance <= 100.0f;
		}
		else
			bTouchedWpt = fDistance <= 24.0f;
	}







































#ifdef RCBOT_EMBED
	else if (iWptFlags & W_FL_CROUCH)
	{
		bTouchedWpt = fDistance <= 8.0f && std::fabs(vWptOrigin.z - vBotOrigin.z) <= 24.0f;
	}
#endif
	else if (iWptFlags & W_FL_STAY_NEAR || iWptFlags & W_FL_CROUCH)
	{
		if (fDistance <= 24.0f)
			bTouchedWpt = true;
		else if (fDistance <= 64.0f)
		{
			bTouchedWpt = PlayerNearVector(vWptOrigin, 24.0f) != nullptr;
		}
	}
	else if (gBotGlobals.IsMod(MOD_TS) && iWptFlags & W_FL_STUNT || (iWptFlags & W_FL_JUMP || iWptFlags &
		W_FL_CROUCHJUMP))
	{
		if (fDistance < 32.0f)
			bTouchedWpt = true;
	}
	else if (pBot->DistanceFrom(vWptOrigin, true) < BOT_WAYPOINT_TOUCH_DIST && std::fabs(vWptOrigin.z - vBotOrigin.z) <= pBot->pev->size.z)
	{
		bTouchedWpt = true;
	}
	else if (pBot->pev->waterlevel > 1)
	{
		bTouchedWpt = fDistance < BOT_WAYPOINT_TOUCH_DIST * 2;
	}
	else if (pBot->m_pEnemy == nullptr)
	{
		bTouchedWpt = fDistance - 1 > pBot->m_fPrevWaypointDist;
	}

	if (bTouchedWpt)
	{
		CBotTask* currentTask = pBot->m_Tasks.CurrentTask();

		pBot->touchedWpt();

		if (currentTask)
		{
			if (currentTask->Task() == BOT_TASK_FIND_PATH)
			{
				currentTask->SetTimeToComplete(RANDOM_FLOAT(20.0f, 30.0f));
			}
		}

		pBot->m_fPrevWaypointDist = 9999.0f;

		if (pBot->m_iCurrentWaypointIndex == pBot->m_iWaypointGoalIndex)
		{
			if (!pBot->m_FailedGoals.IsMember(pBot->m_iCurrentWaypointIndex))
			{
				pBot->m_FailedGoals.Push(pBot->m_iCurrentWaypointIndex);
				pBot->m_fNextClearFailedGoals = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);
			}
			else
				pBot->m_FailedGoals.Remove(pBot->m_iCurrentWaypointIndex);
		}

		pBot->UnSetLadderAngleAndMovement();
		pBot->m_iPrevWaypointIndex = pBot->m_iCurrentWaypointIndex;

		pBot->m_iCurrentWaypointFlags = WaypointFlags(pBot->m_iCurrentWaypointIndex);

		if (pBot->m_iCurrentWaypointFlags & W_FL_JUMP)
			pBot->JumpAndDuck();
		else if (pBot->m_iCurrentWaypointFlags & W_FL_CROUCHJUMP)
			pBot->DuckAndJump();
		if (gBotGlobals.IsMod(MOD_TS) && pBot->m_iCurrentWaypointFlags & W_FL_STUNT)
		{
			bool kungfu = !pBot->m_pCurrentWeapon || pBot->m_pCurrentWeapon->GetID() == 36;

			if (kungfu && !pBot->m_pEnemy || !kungfu)
				pBot->AltButton();
		}

		if (pBot->m_iCurrentWaypointFlags & W_FL_PUSHABLE)
		{

			char* szEntity[1] = { "func_pushable" };

			if (!pBot->m_Tasks.HasTask(BOT_TASK_PUSH_PUSHABLE))
			{

				if (edict_t* pPushable = UTIL_FindNearestEntity(szEntity, 1, vWptOrigin, 512, false))
				{
					if (!UTIL_AcceptablePushableVector(pPushable, vWptOrigin))
					{
						int iSchedId = pBot->m_Tasks.GetNewScheduleId();

						pBot->AddPriorityTask(CBotTask(BOT_TASK_PUSH_PUSHABLE, iSchedId, pPushable, 0, 0, vWptOrigin));
						Vector vPush = UTIL_GetDesiredPushableVector(vWptOrigin, pPushable);
						pBot->AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iSchedId, nullptr, 0, 0, vPush));
					}
				}
			}
		}

		if (pBot->m_iWaypointGoalIndex == pBot->m_iCurrentWaypointIndex)
		{
			if (CBotTask* m_CurrentTask = pBot->m_Tasks.CurrentTask())
			{
				if (m_CurrentTask->Task() == BOT_TASK_FIND_PATH)
				{
					Vector vMoveTo = m_CurrentTask->TaskVector();
					edict_t* pMoveTo = m_CurrentTask->TaskEdict();
					if (m_CurrentTask->TaskFloat() < 0)
						pBot->m_Tasks.FinishedCurrentTask();
					else
					{
						pBot->m_Tasks.FinishedCurrentTask();

						if (vMoveTo.z - pBot->pev->origin.z <= MAX_JUMP_HEIGHT && pBot->DistanceFrom(vMoveTo) > BOT_WAYPOINT_TOUCH_DIST)
							pBot->AddPriorityTask(CBotTask(BOT_TASK_MOVE_TO_VECTOR, pBot->m_Tasks.GetNewScheduleId(), pMoveTo, 0, 0, vMoveTo));
					}
				}
			}

			pBot->StopMoving();

			pBot->m_iWaypointGoalIndex = -1;

			return false;
		}

		int iPrevFlags = pBot->m_iCurrentWaypointFlags;

		pBot->m_iPrevWaypointIndex = pBot->m_iCurrentWaypointIndex;
		pBot->m_iCurrentWaypointIndex = BotNavigate_FindNextWaypoint(pBot);

		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BOTS_WAIT_FOR_BOTS) && pBot->m_iCurrentWaypointIndex != -1)
		{
			CBot* pOtherBot;

			if ((pOtherBot = gBotGlobals.otherBotAtWaypoint(pBot, pBot->m_iCurrentWaypointIndex)) != nullptr)
				pBot->AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_BOT_AT_WPT, 0, pOtherBot->m_pEdict, pBot->m_iCurrentWaypointIndex));
		}

		if (pBot->m_iCurrentWaypointIndex == -1)
		{
			pBot->m_iCurrentWaypointFlags = 0;

			if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
				DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "UpdateWaypoint() %s has no current waypoint", pBot->m_szBotName);

			return false;
		}
		else
		{
			vWptOrigin = WaypointOrigin(pBot->m_iCurrentWaypointIndex);
			pBot->m_iCurrentWaypointFlags = WaypointFlags(pBot->m_iCurrentWaypointIndex);

			if ( (pBot->HasWeapon(VALVE_WEAPON_HANDGRENADE) && pBot->m_iCurrentWaypointFlags & W_FL_GREN_THROW))
			{
				pBot->AddPriorityTask(CBotTask(BOT_TASK_THROW_GRENADE, 0, nullptr, 0, 0, vWptOrigin));
			}
			else if (pBot->pev->flags & FL_ONGROUND && pBot->pev->waterlevel < 3 && (pBot->m_iCurrentWaypointFlags &
				W_FL_JUMP && iPrevFlags & W_FL_CROUCH || pBot->m_iCurrentWaypointFlags & W_FL_JUMP && pBot->
				m_iCurrentWaypointFlags & W_FL_STAY_NEAR))
			{
				pBot->AddPriorityTask(CBotTask(BOT_TASK_WAIT_AND_FACE_VECTOR, 0, nullptr, 0, 0.75f, vWptOrigin));
			}






			int iNextwpt = pBot->GetNextWaypoint();

			if (pBot->m_iCurrentWaypointFlags & W_FL_WAIT_FOR_LIFT)
				pBot->AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_LIFT, 0, nullptr, 0, 0, vWptOrigin));
			else if (pBot->m_iCurrentWaypointFlags & (W_FL_JUMP | W_FL_CROUCHJUMP) && (iNextwpt != -1 && WaypointFlags(iNextwpt) & W_FL_WAIT_FOR_LIFT))
				pBot->AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_LIFT, 0, nullptr, 0, 0, WaypointOrigin(iNextwpt)));
			else if (!pBot->m_Tasks.HasSchedule(BOT_SCHED_USE_LIFT))
			{
				bool bCheckNext = iNextwpt != -1 && pBot->m_iCurrentWaypointFlags & W_FL_CHECK_LIFT;

				if (bCheckNext && CheckLift(pBot, WaypointOrigin(pBot->m_iCurrentWaypointIndex), WaypointOrigin(iNextwpt)))
				{
				}
				else if (CheckLift(pBot, WaypointOrigin(pBot->m_iPrevWaypointIndex), WaypointOrigin(pBot->m_iCurrentWaypointIndex)))
				{
				}
			}
		}

		bool bOnLadder = pBot->IsOnLadder();
		bool bWptOnLadder = (pBot->m_iCurrentWaypointFlags & W_FL_LADDER) == W_FL_LADDER;

		if (!bOnLadder && bWptOnLadder)
		{
			if (vWptOrigin.z - 16 > pBot->pev->origin.z)
			{
				pBot->Jump();
			}
		}
		else if (gBotGlobals.IsNS() && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BLINKING) && pBot->IsFade() && pBot->hasBlink() && pBot->m_iCurrentWaypointFlags & (W_FL_WALL_STICK | W_FL_FLY))
		{
			pBot->AddPriorityTask(CBotTask(BOT_TASK_BLINK));
		}
		else if (bOnLadder && !bWptOnLadder)
		{
			pBot->m_fStartDuckTime = gpGlobals->time;
			pBot->m_fEndDuckTime = gpGlobals->time + 1.0f;
		}
		else if (pBot->m_iCurrentWaypointFlags & W_FL_HUMAN_TOWER)
		{
			pBot->AddPriorityTask(CBotTask(BOT_TASK_HUMAN_TOWER, 0, nullptr, 0, 0, vWptOrigin));
		}
















	}
	else
	{
		pBot->m_fPrevWaypointDist = fDistance;
	}

	if (pBot->m_iCurrentWaypointIndex == -1)
	{
		pBot->m_iCurrentWaypointFlags = 0;

		if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
			DebugMessage(BOT_DEBUG_NAV_LEVEL, nullptr, 0, "UpdateWaypoint() %s has no current waypoint", pBot->m_szBotName);

		return false;
	}

	pBot->m_iCurrentWaypointFlags = WaypointFlags(pBot->m_iCurrentWaypointIndex);

	if (gBotGlobals.IsNS() && (pBot->IsSkulk() && pBot->m_iCurrentWaypointFlags & (W_FL_WALL_STICK | W_FL_LADDER) && pBot->m_iPrevWaypointIndex != -1))
	{
		vWptOrigin = WaypointOrigin(pBot->m_iCurrentWaypointIndex);
		Vector vTemp = WaypointOrigin(pBot->m_iPrevWaypointIndex);

		vTemp.z = vWptOrigin.z;

		Vector vComp = (vWptOrigin - vTemp).Normalize();

		pBot->SetMoveVector(vWptOrigin + vComp * gBotGlobals.m_fWallStickTol);

		pBot->m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
	}
	else
		pBot->SetMoveVector(WaypointOrigin(pBot->m_iCurrentWaypointIndex));

	return true;
}

PATH* BotNavigate_FindPathFromTo(int iFrom, const int iTo, const int iTeam)
{
	PATH* pPath = nullptr;
	int iPathIndex = 0;
	int iIndex;

	while ((iIndex = WaypointFindPath(&pPath, &iPathIndex, iFrom, iTeam)) != -1)
	{
		if (iIndex == iTo)
		{
			return pPath;
		}
		iFrom = iIndex;
	}

	return nullptr;
}











































































Vector BotNavigate_ScanFOV(CBot* pBot)

{
	constexpr float fFov = 105.0f;
	int iStep;

	const entvars_t* pev = &pBot->m_pEdict->v;

	float fStartAngle = pev->angles.y - fFov;

	constexpr int iMinStep = -60;
	constexpr int iMaxStep = 60;

	float fMaxDistance = BOT_WAYPOINT_TOUCH_DIST * 2;
	float fDistance;

	dataUnconstArray<Vector> vPositions;

	const Vector vStart = pBot->GetGunPosition();
	Vector vEnd;
	Vector vAngles;

	TraceResult tr;

	UTIL_FixFloatAngle(&fStartAngle);

	float fAngle;

	for (iStep = iMinStep; iStep <= iMaxStep; iStep += 10)
	{
		fAngle = static_cast<float>(iStep);

		vAngles = pBot->m_pEdict->v.angles;

		vAngles.y = vAngles.y + (fAngle - static_cast<float>(iMaxStep) / 2);

		UTIL_FixFloatAngle(&vAngles.y);

		UTIL_MakeVectors(vAngles);

		vEnd = vStart + gpGlobals->v_forward * REACHABLE_RANGE;

		UTIL_TraceLine(vStart, vEnd, ignore_monsters, ignore_glass, pBot->m_pEdict, &tr);

		vEnd = tr.vecEndPos;

		fDistance = pBot->DistanceFrom(vEnd);

		if (fDistance > fMaxDistance)
		{
			vPositions.Clear();

			fMaxDistance = fDistance;

			vPositions.Add(vEnd);
		}
		else if (!vPositions.IsEmpty() && std::abs(fDistance - fMaxDistance) < std::numeric_limits<float>::epsilon())
		{
			vPositions.Add(vEnd);
		}
	}

	float fHighDistance = 0.0f;

	UTIL_FixFloatAngle(&fStartAngle);

	fAngle = fStartAngle;

	for (iStep = iMinStep; iStep <= iMaxStep; iStep += 15)
	{
		fAngle = static_cast<float>(iStep);

		vAngles = UTIL_VecToAngles(pBot->m_pEdict->v.velocity);

		vAngles.y = vAngles.y + (fAngle - static_cast<float>(iMaxStep) / 2);

		UTIL_FixFloatAngle(&vAngles.y);

		UTIL_MakeVectors(vAngles);

		vEnd = vStart + gpGlobals->v_forward * REACHABLE_RANGE;

		UTIL_TraceLine(vStart, vEnd, ignore_monsters, ignore_glass, pBot->m_pEdict, &tr);

		vEnd = tr.vecEndPos;

		fDistance = pBot->DistanceFrom(vEnd) * 2;

		if (iStep == 30)
			fHighDistance = fDistance;

		if (fDistance > fMaxDistance)
		{
			vPositions.Clear();

			fMaxDistance = fDistance;

			vPositions.Add(vEnd);
		}
		else if (!vPositions.IsEmpty() && std::abs(fDistance - fMaxDistance) < std::numeric_limits<float>::epsilon())
		{
			vPositions.Add(vEnd);
		}
	}

	Vector vLow = pBot->pev->origin;
	vLow.z -= pBot->pev->size.z / 3;

	UTIL_TraceLine(vLow, vLow + pBot->pev->velocity * 2, ignore_monsters, ignore_glass, pBot->m_pEdict, &tr);

	vEnd = tr.vecEndPos;

	const float fLowDistance = pBot->DistanceFrom(vEnd);

	if (fLowDistance < 64 && fLowDistance < fHighDistance)
		pBot->Jump();

	if (vPositions.IsEmpty())
	{

		pBot->m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

		UTIL_MakeVectors(Vector(0, pev->angles.y, 0));

		UTIL_TraceLine(vStart, vStart + -gpGlobals->v_forward * REACHABLE_RANGE, ignore_monsters, ignore_glass, pev->pContainingEntity, &tr);

		return tr.vecEndPos;
	}

	Vector vPosition = vPositions.Random();

	vPositions.Clear();

	return vPosition;
}

bool CheckLift(CBot* pBot, Vector vCheckOrigin, const Vector& vCheckToOrigin)
{
	TraceResult tr;

	edict_t* pHit = nullptr;


	const Vector vComp = (vCheckToOrigin - vCheckOrigin).Normalize();

	(*g_engfuncs.pfnTraceHull)(vCheckOrigin, vCheckOrigin + vComp * 4096.0f, ignore_monsters, point_hull, pBot->m_pEdict, &tr);

	if (tr.flFraction < 1.0f)
		pHit = tr.pHit;

	if (pHit)
	{
		if (pHit->v.targetname)
		{
			if (std::strcmp("func_seethroughdoor", STRING(pHit->v.classname)) == 0 ||
				std::strncmp("func_door", STRING(pHit->v.classname), 9) == 0 ||
				std::strncmp("func_plat", STRING(pHit->v.classname), 9) == 0 ||
				std::strncmp("func_train", STRING(pHit->v.classname), 9) == 0)
			{
				const char* szTargetname = const_cast<char*>(STRING(pHit->v.targetname));

				const bool bIsLift = (pHit->v.movedir.z != 0.0f) &&
					(pHit->v.size.x > pBot->pev->size.z &&
						pHit->v.size.y > pBot->pev->size.z);

				if (BotFunc_EntityIsMoving(&pHit->v))
				{
				}
				else if (*szTargetname)
				{

					Vector vButtonOrigin;

					edict_t* pButton = BotFunc_FindNearestButton(pBot->pev->origin + pBot->pev->view_ofs, &pHit->v, &vButtonOrigin);

					const int iNewScheduleId = pBot->m_Tasks.GetNewScheduleId();


					if (pButton)
					{
						bool bNormalDoor = true;

						pBot->m_Tasks.FlushTasks();

						pBot->m_stFailedPaths.ClearFailedPaths();






						if (bIsLift)
						{
							int iWaitForLiftWpt = WaypointFindNearestGoal(pBot->GetGunPosition(), pBot->m_pEdict, REACHABLE_RANGE,
							                                              pBot->m_iTeam, W_FL_LIFT, &pBot->m_FailedGoals);

							if (iWaitForLiftWpt == -1)
								iWaitForLiftWpt = pBot->m_iPrevWaypointIndex;

							if (iWaitForLiftWpt != -1)
							{
								edict_t* pOtherButton = BotFunc_FindNearestButton(WaypointOrigin(iWaitForLiftWpt), &pHit->v);

								if (pOtherButton)
								{
									pBot->AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pOtherButton, 0, -1.0f));
									pBot->AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pOtherButton, 0, 1.0f));
								}
								else
								{
									pBot->AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, 0, 0.0f, vButtonOrigin));
									pBot->AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pButton, 0, 1.0f));
								}

								pBot->AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWaitForLiftWpt, -1.0f));
								pBot->AddTask(CBotTask(BOT_TASK_WAIT_FOR_ENTITY, iNewScheduleId, pHit));

								pBot->m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(10, 20));

								bNormalDoor = false;
							}
						}

						if (bNormalDoor)
						{
							if (gBotGlobals.m_iCurrentMod == MOD_DMC && pButton->v.health > 0)
							{
								pBot->AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pButton, -1, 1.0f));
							}
							else
							{

								pBot->AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, 0, 0.0f, vButtonOrigin));
								pBot->AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pButton, 0, 1.0f));
							}


						}

						pBot->AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, 0, 0, pBot->m_vGoalOrigin.GetVector()));
					}
					else
					{

						if (!pBot->m_Tasks.HasSchedule(BOT_SCHED_USE_LIFT))
						{
							const float fRange = pHit->v.size.Length2D();

							const int iWpt = WaypointFindNearestGoal(pBot->GetGunPosition(), pBot->m_pEdict, fRange, -1, W_FL_LIFT, &pBot->m_FailedGoals);

							if (iWpt != -1)
							{
								char* szClassnames[3] = { "func_button","button_target","func_rot_button" };

								edict_t* button = UTIL_FindNearestEntity(szClassnames, 3, WaypointOrigin(iWpt), fRange, true);

								if (button)
								{

									const int iScheduleId = pBot->m_Tasks.GetNewScheduleId();

									pBot->AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_ENTITY, iScheduleId, pHit));
									pBot->AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, nullptr, iWpt, -1));
									pBot->AddPriorityTask(CBotTask(BOT_TASK_USE, iScheduleId, button));
									pBot->AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, button));

									pBot->m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_USE_LIFT);

								}
							}
						}














					}
				}
			}
		}
	}

	return pBot->m_Tasks.HasSchedule(BOT_SCHED_USE_LIFT);
}