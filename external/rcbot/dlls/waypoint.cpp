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

#ifndef __linux__
#include <io.h>
#endif
#include <fcntl.h>

#include <sys/stat.h>

#include <algorithm>

#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#include "cbase.h"
#include "enginecallback.h"
#else
#include "h_export_meta.h"
#include "dllapi.h"
#include "meta_api.h"
#endif

#include "bot.h"
#include "waypoint.h"
#include "navbot.h"
#include "rc_compress.h"

extern DLL_FUNCTIONS gFunctionTable;

CWaypointLocations WaypointLocations;
CWaypointVisibilityTable WaypointVisibility;

WAYPOINTS waypoints;


int num_waypoints;

PATH* paths[MAX_WAYPOINTS];

static unsigned char g_iFailedWaypoints[MAX_WAYPOINTS];

extern CBotGlobals gBotGlobals;

void CWaypointLocations::getMaxMins(const Vector& vOrigin, int& mini, int& minj, int& mink, int& maxi, int& maxj, int& maxk)
{
	const int iLoc = std::abs(static_cast<int>(vOrigin.x + 4096.0f) / 256);
	const int jLoc = std::abs(static_cast<int>(vOrigin.y + 4096.0f) / 256);
	const int kLoc = std::abs(static_cast<int>(vOrigin.z + 4096.0f) / 256);

	mini = iLoc - 1;
	maxi = iLoc + 1;

	minj = jLoc - 1;
	maxj = jLoc + 1;

	mink = kLoc - 1;
	maxk = kLoc + 1;

	constexpr int iMaxLoc = MAX_WPT_LOCATIONS - 1;

	mini = std::max(mini, 0);
	minj = std::max(minj, 0);
	mink = std::max(mink, 0);
	maxi = std::min(maxi, iMaxLoc);
	maxj = std::min(maxj, iMaxLoc);
	maxk = std::min(maxk, iMaxLoc);
}

#define FOR_EACH_WPT_LOC_BUCKET(origin)\
	int i,j,k;\
	int iMinLoci,iMinLocj,iMinLock,iMaxLoci,iMaxLocj,iMaxLock;\
\
	getMaxMins(origin,iMinLoci,iMinLocj,iMinLock,iMaxLoci,iMaxLocj,iMaxLock);\
	for ( i = iMinLoci; i <= iMaxLoci; i++ )\
	{\
		for ( j = iMinLocj; j <= iMaxLocj; j++ )\
		{\
			for ( k = iMinLock; k <= iMaxLock; k++ )\
			{\

#define END_EACH_WPT_LOC_BUCKET }\
}\
}\

int CWaypointLocations::GetCoverWaypoint(const Vector& vPlayerOrigin, const Vector& vCoverFrom, dataStack<int>* iIgnoreWpts) const
{
	const int iWaypoint = this->NearestWaypoint(vCoverFrom, REACHABLE_RANGE, -1, false, true);

	if (iWaypoint == -1)
		return -1;

	float fNearestDist = 4096.0f;

	int iNearestIndex = -1;

	FOR_EACH_WPT_LOC_BUCKET(vPlayerOrigin)

		FindNearestCoverWaypointInBucket(i, j, k, vPlayerOrigin, &fNearestDist, &iNearestIndex, iIgnoreWpts, iWaypoint);

	END_EACH_WPT_LOC_BUCKET





















		return iNearestIndex;
}

void CWaypointLocations::AddWptLocation(const int iIndex, const float* fOrigin)
{
	const int i = std::abs(static_cast<int>(fOrigin[0] + 4096.0f) / 256);
	const int j = std::abs(static_cast<int>(fOrigin[1] + 4096.0f) / 256);
	const int k = std::abs(static_cast<int>(fOrigin[2] + 4096.0f) / 256);

	m_iLocations[i][j][k].Push(iIndex);
}

void CWaypointLocations::DeleteWptLocation(const int iIndex, const float* fOrigin)
{
	const int i = std::abs(static_cast<int>(fOrigin[0] + 4096.0f) / 256);
	const int j = std::abs(static_cast<int>(fOrigin[1] + 4096.0f) / 256);
	const int k = std::abs(static_cast<int>(fOrigin[2] + 4096.0f) / 256);

	m_iLocations[i][j][k].Remove(iIndex);
}

void CWaypointLocations::FindNearestCoverWaypointInBucket(const int i, const int j, const int k, const Vector& vOrigin,
	float* pfMinDist, int* piIndex, const dataStack<int>* iIgnoreWpts, const int iCoverFromWpt) const
{
	dataStack <int> tempStack = m_iLocations[i][j][k];

	float fDist;

	std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

	if (iIgnoreWpts)
	{
		dataStack<int> ignoreWptStack = *iIgnoreWpts;
		int iWpt;

		while (!ignoreWptStack.IsEmpty())
		{
			if ((iWpt = ignoreWptStack.ChooseFromStack()) != -1)
				g_iFailedWaypoints[iWpt] = 1;
		}
	}

	while (!tempStack.IsEmpty())
	{
		const int iSelectedIndex = tempStack.ChooseFromStack();

		if (iCoverFromWpt == iSelectedIndex)
			continue;
		if (g_iFailedWaypoints[iSelectedIndex])
			continue;

		const WAYPOINT* curr_wpt = &waypoints[iSelectedIndex];

		if (curr_wpt->flags & W_FL_DELETED)
			continue;
		if (curr_wpt->flags & W_FL_UNREACHABLE)
			continue;
		if (WaypointVisibility.GetVisibilityFromTo(iCoverFromWpt, iSelectedIndex) > 0)
			continue;

		if ((fDist = (curr_wpt->origin - vOrigin).Length()) < *pfMinDist)
		{
			*piIndex = iSelectedIndex;
			*pfMinDist = fDist;
		}
	}
}

void CWaypointLocations::FindNearestInBucket(const int i, const int j, const int k, const Vector& vOrigin,
	float* pfMinDist, int* piIndex, const int iIgnoreWpt,
	const bool bGetVisible, const bool bGetUnReachable, const bool bIsBot,
	const dataStack<int>* iFailedWpts, const bool bNearestAimingOnly) const
{
	dataStack <int> tempStack1 = m_iLocations[i][j][k];

	float fDist;

	TraceResult tr;

	if (!bNearestAimingOnly)
	{
		std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

		if (iFailedWpts)
		{
			dataStack<int> tempStack2 = *iFailedWpts;
			int iWpt;

			while (!tempStack2.IsEmpty())
			{
				if ((iWpt = tempStack2.ChooseFromStack()) != -1)
					g_iFailedWaypoints[iWpt] = 1;
			}
		}
	}

	while (!tempStack1.IsEmpty())
	{
		const int iSelectedIndex = tempStack1.ChooseFromStack();

		if (iSelectedIndex == iIgnoreWpt)
			continue;
		if (g_iFailedWaypoints[iSelectedIndex] == 1)
			continue;

		const WAYPOINT* curr_wpt = &waypoints[iSelectedIndex];

		const int iWptFlags = curr_wpt->flags;

		if (!bGetUnReachable && iWptFlags & W_FL_UNREACHABLE)
			continue;

		if (iWptFlags & W_FL_DELETED)
			continue;

		if (bNearestAimingOnly)
		{
			if (!(iWptFlags & W_FL_AIMING))
				continue;
		}
		else
		{
			if (bIsBot)
			{
				if (iWptFlags & W_FL_JUMP)
					continue;
				if (iWptFlags & W_FL_CROUCHJUMP)
					continue;
				if (iWptFlags & W_FL_FLY)
					continue;
				if (!gBotGlobals.IsMod(MOD_TS) && iWptFlags & W_FL_WALL_STICK)
					continue;
			}
		}

		if ((fDist = (curr_wpt->origin - vOrigin).Length()) < *pfMinDist)
		{
			bool bAdd;

			if (bGetVisible == false)
				bAdd = true;
			else
			{
				UTIL_TraceLine(vOrigin, curr_wpt->origin, ignore_monsters, dont_ignore_glass, nullptr, &tr);
				bAdd = tr.flFraction >= 1.0f;
			}

			if (bAdd)
			{
				*piIndex = iSelectedIndex;
				*pfMinDist = fDist;
			}
		}
	}
}

void CWaypointLocations::FillWaypointsInBucket(const int i, const int j, const int k, const Vector& vOrigin,
	dataStack<int>* iWaypoints, dataStack<int>* iFailedWpts) const
{
	dataStack <int> tempStack = m_iLocations[i][j][k];

	while (!tempStack.IsEmpty())
	{
		int iWpt = tempStack.ChooseFromStack();

		if (WaypointFlags(iWpt) & W_FL_UNREACHABLE)
			continue;

		iWaypoints->Push(iWpt);
	}
}

void CWaypointLocations::FillNearbyWaypoints(const Vector& vOrigin, dataStack<int>* iWaypoints, dataStack<int>* iFailedWpts) const
{
	FOR_EACH_WPT_LOC_BUCKET(vOrigin)

		FillWaypointsInBucket(i, j, k, vOrigin, iWaypoints, iFailedWpts);

	END_EACH_WPT_LOC_BUCKET
}

int CWaypointLocations::NearestWaypoint(const Vector& vOrigin, float fNearestDist, const int iIgnoreWpt,
	const bool bGetVisible, const bool bGetUnReachable, const bool bIsBot,
	const dataStack<int>* iFailedWpts, const bool bNearestAimingOnly) const
{
	int iNearestIndex = -1;


	FOR_EACH_WPT_LOC_BUCKET(vOrigin)

		FindNearestInBucket(i, j, k, vOrigin, &fNearestDist, &iNearestIndex, iIgnoreWpt, bGetVisible, bGetUnReachable, bIsBot, iFailedWpts, bNearestAimingOnly);

	END_EACH_WPT_LOC_BUCKET

		return iNearestIndex;
}

void CWaypointLocations::DrawWaypoints(edict_t* pEntity, const Vector& vOrigin, float fDist) const
{
	unsigned char* pvs;
	unsigned char* pas;

	Vector vWpt;

	pvs = nullptr;
	pas = nullptr;

	(*gFunctionTable.pfnSetupVisibility)(nullptr, pEntity, &pvs, &pas);

	FOR_EACH_WPT_LOC_BUCKET(vOrigin)

		dataStack<int> tempStack = m_iLocations[i][j][k];

	while (!tempStack.IsEmpty())
	{

		const int iIndex = tempStack.ChooseFromStack();

		vWpt = WaypointOrigin(iIndex);

		if (std::fabs(vWpt.z - vOrigin.z) <= 256.0f)
		{
			pvs = ENGINE_SET_PVS(reinterpret_cast<float*>(&vWpt));

			if (!ENGINE_CHECK_VISIBILITY(pEntity, pvs))
				continue;

			WaypointDrawIndex(pEntity, iIndex);
		}
	}

	END_EACH_WPT_LOC_BUCKET
}

constexpr int WPT_CONVERT_FROM_HPBBOT = 1;
constexpr int WPT_CONVERT_FROM_WHICHBOT = 2;
constexpr int WPT_CONVERT_FROM_GRAVEBOT = 3;

typedef struct {
	int    flags;
	Vector origin;
	char   item[19];
} GRAVEBOT_WAYPOINT;

static int ConvertGraveBotFlags(const int iGraveFlags)
{
	int iRCFlags = 0;

	iRCFlags |= (iGraveFlags & 0x3FF);


	if (iGraveFlags & (1 << 11))
		iRCFlags |= W_FL_IMPORTANT;

	if (iGraveFlags & (1 << 12))
		iRCFlags |= W_FL_RESCUE;


	if (iGraveFlags & (1 << 14))
		iRCFlags |= W_FL_AIMING;

	if (iGraveFlags & (1 << 17))
		iRCFlags |= W_FL_WEAPON;

	if (iGraveFlags & (1 << 18))
		iRCFlags |= W_FL_JUMP;


	if (iGraveFlags & (1 << 20))
		iRCFlags |= W_FL_CROUCHJUMP;

	if (iGraveFlags & (1 << 21))
		iRCFlags |= W_FL_DEFEND_ZONE;

	if (iGraveFlags & (1 << 31))
		iRCFlags |= W_FL_DELETED;

	return iRCFlags;
}

bool WaypointLoad(edict_t* pEntity)
{
	char filename[512];
	char file[256];

	WAYPOINT_HDR header;
	char msg[80];
	short num;
	short path_index;

	int iConvertFrom = 0;

	num_waypoints = 0;

#ifdef __linux__
	snprintf(file, sizeof(file), "waypoints/%s/%s.rcw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#else
	snprintf(file, sizeof(file), "waypoints\\%s\\%s.rcw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#endif
	UTIL_BuildFileName(filename, file);

	if (IS_DEDICATED_SERVER())
		std::printf("loading waypoint file: %s\n", filename);

	std::FILE* bfp = std::fopen(filename, "rb");

	if (bfp == nullptr)
	{
		const size_t iLen = std::strlen(filename);

		if (iLen >= 3)
		{
			filename[iLen - 1] = 't';
			filename[iLen - 2] = 'p';
			filename[iLen - 3] = 'w';
		}
		else
		{
			snprintf(msg, sizeof(msg), "%s is not a RCBot compatible waypoint file!\n", filename);
			if (pEntity)
				ClientPrint(pEntity, HUD_PRINTNOTIFY, msg);
		}

		bfp = std::fopen(filename, "rb");

		if (bfp != nullptr)
		{
			if (gBotGlobals.IsMod(MOD_NS))
				iConvertFrom = WPT_CONVERT_FROM_WHICHBOT;
			else
				iConvertFrom = WPT_CONVERT_FROM_HPBBOT;
		}
	}

	if (bfp == nullptr)
	{
#ifdef __linux__
		snprintf(filename, sizeof(filename), "%s/maps/%s.gbw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#else
		snprintf(filename, sizeof(filename), "%s\\maps\\%s.gbw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#endif

		bfp = std::fopen(filename, "rb");

		if (bfp != nullptr)
			iConvertFrom = WPT_CONVERT_FROM_GRAVEBOT;
	}

	if (bfp != nullptr)
	{
		std::fread(&header, sizeof header, 1, bfp);

		header.filetype[7] = 0;

		bool bWorkOutVisibility = (header.waypoint_file_flags & W_FILE_FL_READ_VISIBILITY) == W_FILE_FL_READ_VISIBILITY;

		const bool bIsGraveBot = (std::strcmp(header.filetype, "[Grave]") == 0 || std::strcmp(header.filetype, "Crabbed") == 0);

		if (std::strcmp(header.filetype, "RCBot") == 0 || std::strcmp(header.filetype, "HPB_bot") == 0 || bIsGraveBot)
		{
			if (header.waypoint_file_version != WAYPOINT_VERSION)
			{
				if (pEntity)
					ClientPrint(pEntity, HUD_PRINTNOTIFY, "Incompatible waypoint file version!\nWaypoints not loaded!\n");

				std::fclose(bfp);
				return false;
			}

			header.mapname[31] = 0;

			char oldName[64];
			snprintf(oldName, sizeof(oldName), "new_%s", STRING(gpGlobals->mapname));
			if (std::strcmp(header.mapname, STRING(gpGlobals->mapname)) == 0 || std::strcmp(header.mapname, oldName) == 0)
			{
				int i;
				WaypointInit();

				if (bIsGraveBot)
				{
					BotMessage(pEntity, 0, "Converting GraveBot waypoints to RCBot format...");

					for (i = 0; i < header.number_of_waypoints; i++)
					{
						GRAVEBOT_WAYPOINT gbwpt;
						std::fread(&gbwpt, sizeof(GRAVEBOT_WAYPOINT), 1, bfp);

						waypoints[i].origin = gbwpt.origin;
						waypoints[i].flags = ConvertGraveBotFlags(gbwpt.flags);

						const Vector& waypoint_origin = waypoints[i].origin;

						if (waypoint_origin.x > 4096.0f || waypoint_origin.y > 4096.0f || waypoint_origin.z > 4096.0f)
						{
							BotMessage(pEntity, 0, "ERROR!!! Invalid waypoint (id: %d) origin outside map !!!", i);
							waypoints[i].flags |= W_FL_DELETED;
							waypoints[i].origin = Vector(0, 0, 0);
							continue;
						}

						WaypointLocations.AddWptLocation(i, waypoints[i].origin);
						num_waypoints++;
					}
				}
				else
				{
					for (i = 0; i < header.number_of_waypoints; i++)
					{
						std::fread(&waypoints[i], sizeof waypoints[0], 1, bfp);

						const Vector& waypoint_origin = waypoints[i].origin;

						if (waypoint_origin.x > 4096.0f || waypoint_origin.y > 4096.0f || waypoint_origin.z > 4096.0f)
						{
							BotMessage(pEntity, 0, "ERROR!!! Invalid waypoint (id: %d) origin outside map !!!", i);
							waypoints[i].flags |= W_FL_DELETED;
							waypoints[i].origin = Vector(0, 0, 0);
							continue;
						}

						WaypointLocations.AddWptLocation(i, waypoints[i].origin);

						if (iConvertFrom == WPT_CONVERT_FROM_HPBBOT)
						{
						}

						num_waypoints++;
					}
				}

				for (int index = 0; index < num_waypoints; index++)
				{
					std::fread(&num, sizeof num, 1, bfp);

					for (i = 0; i < num; i++)
					{
						std::fread(&path_index, sizeof path_index, 1, bfp);

						WaypointAddPath(static_cast<short>(index), path_index);
					}
				}

				gBotGlobals.m_bWaypointsHavePaths = true;

				if (bIsGraveBot)
					BotMessage(pEntity, 0, "GraveBot waypoints converted and loaded successfully (%d waypoints)", num_waypoints);
			}
			else
			{
				{
					snprintf(msg, sizeof(msg), "%s waypoints are not for this map!\n", filename);
					if (pEntity)
						ClientPrint(pEntity, HUD_PRINTNOTIFY, msg);
					else
						BotMessage(nullptr, 0, "%s", msg);
				}

				std::fclose(bfp);
				return false;
			}
		}
		else
		{
			if (pEntity)
			{
				snprintf(msg, sizeof(msg), "%s is not a RCBot compatible waypoint file!\n", filename);
				ClientPrint(pEntity, HUD_PRINTNOTIFY, msg);
			}

			std::fclose(bfp);
			return false;
		}

		std::fclose(bfp);

		if (!bWorkOutVisibility)
		{
			bWorkOutVisibility = !WaypointVisibility.ReadFromFile();

			if (!bWorkOutVisibility)
				BotMessage(nullptr, 0, "Read Waypoint Visibility File Successfully");
			else
				BotMessage(nullptr, 0, "No Waypoint Visibility File found");
		}

		if (bWorkOutVisibility)
		{
			BotMessage(nullptr, 0, "Waypoint Visibility File out of date");

			BotMessage(nullptr, 0, "Working Out Waypoint Visibility Table, this may take a while... Please wait");

			WaypointVisibility.WorkOutVisibilityTable(num_waypoints);

			BotMessage(nullptr, 0, "Done! Saving To File...");

			if (WaypointVisibility.SaveToFile())
				WaypointSave(true);
		}
	}
	else
	{
		if (!IS_DEDICATED_SERVER() && gBotGlobals.m_pListenServerEdict)
		{
			BotMessage(gBotGlobals.m_pListenServerEdict, 0, "Waypoint file %s does not exist!\n", filename);
		}
		else
		{
			BotMessage(pEntity, 0, "Waypoint file %s does not exist!\n", filename);
		}

		NavLoadBot();
		return false;
	}

	NavLoadBot();

	return true;
}










































std::FILE* CWaypointConversion::openWaypoint() const
{
	char szFilename[512];

#ifndef __linux__
	snprintf(szFilename, sizeof(szFilename), "%s\\%s\\%s.%s", gBotGlobals.m_szModFolder, getFolder(), STRING(gpGlobals->mapname), getExtension());
#else
	snprintf(szFilename, sizeof(szFilename), "%s/%s/%s.%s", gBotGlobals.m_szModFolder, getFolder(), STRING(gpGlobals->mapname), getExtension());
#endif
	szFilename[sizeof(szFilename) - 1] = '\0';
	return std::fopen(szFilename, "wb");
}

bool WaypointSave(const bool bVisibilityMade, const CWaypointConversion* theConverter)
{
	WAYPOINT_HDR header;
	int index, i;
	short num;

	if (theConverter != nullptr)
	{
		std::strcpy(header.filetype, theConverter->getHeader());
		header.waypoint_file_version = theConverter->getVersion();
	}
	else
	{
		std::strcpy(header.filetype, "RCBot");

		header.waypoint_file_version = WAYPOINT_VERSION;

		if (!bVisibilityMade)
			header.waypoint_file_flags = W_FILE_FL_READ_VISIBILITY;
		else
			header.waypoint_file_flags = 0;
	}

	header.number_of_waypoints = theConverter != nullptr ? num_waypoints : NavHumanCount();

	std::memset(header.mapname, 0, sizeof header.mapname);
	std::strncpy(header.mapname, STRING(gpGlobals->mapname), 31);
	header.mapname[31] = 0;

	std::FILE* bfp;

	if (theConverter != nullptr)
	{
		bfp = theConverter->openWaypoint();
	}
	else
	{
		char filename[512];
		char file[256];
#ifdef __linux__
		snprintf(file, sizeof(file), "waypoints/%s/%s.rcw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#else
		snprintf(file, sizeof(file), "waypoints\\%s\\%s.rcw", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#endif
		UTIL_BuildFileName(filename, file);

		bfp = std::fopen(filename, "wb");
	}

	if (bfp == nullptr)
	{
		/*	   char folder[512];

			   std::sprintf(folder,"rcbot/waypoints/%s",gBotGlobals.m_szModFolder);

			   if ( !mkdir(folder) )
			   {
				   std::sprintf(folder,"rcbot/waypoints");

				   if ( !mkdir(folder) )
				   {
					   std::sprintf(folder,"rcbot",gBotGlobals.m_szModFolder);

					   if ( !mkdir(folder) )
					   {
						   BotMessage(pEntity,0,"ERROR: RCBot NOT installed to correct directory and CANNOT save waypoint");
					   }
					   else
						   BotMessage(pEntity,0,"WARNING: RCBot not installed to correct directory (<HL>/rcbot), rcbot was made to save waypoint");
				   }
			   }
			   else
			   {
					BotMessage(pEntity,0,"ERROR: Cannot open waypoint file \"%s\" for writing, NOT SAVED (check permissions)",filename);
			   }
		*/
		return false;
	}







	std::fwrite(&header, sizeof header, 1, bfp);

	if (theConverter != nullptr)
	{
		WAYPOINT convertedWpt;

		for (index = 0; index < num_waypoints; index++)
		{
			convertedWpt = theConverter->convert(&waypoints[index]);

			std::fwrite(&convertedWpt, sizeof waypoints[0], 1, bfp);
		}
	}
	else
	{
		for (index = 0; index < num_waypoints; index++)
		{
			if (!NavIsBotPoint(index))
				std::fwrite(&waypoints[index], sizeof waypoints[0], 1, bfp);
		}
	}

	for (index = 0; index < num_waypoints; index++)
	{

		if (theConverter == nullptr && NavIsBotPoint(index))
			continue;

		const PATH* p = paths[index];
		num = 0;

		while (p != nullptr)
		{
			i = 0;

			while (i < MAX_PATH_INDEX)
			{
				if (p->index[i] != -1 && (theConverter != nullptr || NavIsHumanLink(index, p->index[i])))
					num++;

				i++;
			}

			p = p->next;
		}

		std::fwrite(&num, sizeof num, 1, bfp);


		p = paths[index];

		while (p != nullptr)
		{
			i = 0;

			while (i < MAX_PATH_INDEX)
			{
				if (p->index[i] != -1 && (theConverter != nullptr || NavIsHumanLink(index, p->index[i])))
				{
					const short to = theConverter != nullptr ? p->index[i] : static_cast<short>(NavHumanIndex(p->index[i]));
					std::fwrite(&to, sizeof to, 1, bfp);
				}

				i++;
			}

			p = p->next;
		}
	}

	std::fclose(bfp);

	if (theConverter == nullptr)
	{
		NavSaveBot();
		return WaypointVisibility.SaveToFile();
	}

	return true;
}


void WaypointDebug()
{
	auto fileDeleter = [](FILE* fp) {
		if (fp) {
			std::fclose(fp);
		}
	};

	const std::unique_ptr<FILE, decltype(fileDeleter)> fp(std::fopen("bot.txt", "a"), fileDeleter);
	if (!fp) {
		std::fprintf(stderr, "Failed to open file: bot.txt\n");
		return;
	}

	std::fprintf(fp.get(), "WaypointDebug: LINKED LIST ERROR!!!\n");
}

void WaypointFree()
{
#ifdef _DEBUG
	int count = 0;
#endif
	for (PATH*& i : paths)
	{
		if (i)
		{
			const PATH* p = i;

			while (p)
			{
				const PATH* p_next = p->next;
				delete p;
				p = p_next;
#ifdef _DEBUG
				count++;
				if (count > 100) WaypointDebug();
#endif
			}
			i = nullptr;
		}
	}
}

void WaypointInit()
{
	if (gBotGlobals.m_bWaypointsHavePaths)
		WaypointFree();

	for (int i = 0; i < MAX_WAYPOINTS; i++)
	{
		waypoints[i].flags = 0;
		waypoints[i].origin = Vector(0, 0, 0);

		paths[i] = nullptr;
	}

	num_waypoints = 0;

	WaypointLocations.Clear();
	WaypointLocations.Init();

	WaypointVisibility.ClearVisibilityTable();

	NavReset();
}

void WaypointAddPath(const short add_index, const short path_index)
{
	PATH* p = paths[add_index];
	PATH* prev = nullptr;

#ifdef _DEBUG
	int count = 0;
#endif

	while (p != nullptr)
	{
		int i = 0;

		while (i < MAX_PATH_INDEX)
		{
			if (p->index[i] == -1)
			{
				p->index[i] = path_index;

				return;
			}

			i++;
		}

		prev = p;
		p = p->next;

#ifdef _DEBUG
		count++;
		if (count > 100) WaypointDebug();
#endif
	}

	p = new (std::nothrow) PATH{};

	if (p == nullptr)
	{
		ALERT(at_error, "HPB_bot - Error allocating memory for path!");
		return;
	}

	p->index[0] = path_index;
	p->index[1] = -1;
	p->index[2] = -1;
	p->index[3] = -1;
	p->next = nullptr;

	if (prev != nullptr)
		prev->next = p;

	if (paths[add_index] == nullptr)
		paths[add_index] = p;
}

void WaypointDeletePath(const short del_index)
{
	for (int index = 0; index < num_waypoints; index++)
	{
		PATH* p = paths[index];

#ifdef _DEBUG
		int count = 0;
#endif

		while (p != nullptr)
		{
			int i = 0;

			while (i < MAX_PATH_INDEX)
			{
				if (p->index[i] == del_index)
				{
					p->index[i] = -1;
				}

				i++;
			}

			p = p->next;

#ifdef _DEBUG
			count++;
			if (count > 100) WaypointDebug();
#endif
		}
	}
}

void WaypointDeletePath(const short path_index, const short del_index)
{
	PATH* p = paths[path_index];

#ifdef _DEBUG
	int count = 0;
#endif

	while (p != nullptr)
	{
		int i = 0;

		while (i < MAX_PATH_INDEX)
		{
			if (p->index[i] == del_index)
			{
				p->index[i] = -1;
			}

			i++;
		}

		p = p->next;

#ifdef _DEBUG
		count++;
		if (count > 100) WaypointDebug();
#endif
	}
}

int WaypointFindPath(PATH** pPath, int* path_index, const int waypoint_index, const int team)
{
	if (pPath == nullptr || path_index == nullptr)
	{
		return -1;
	}

	if (*pPath == nullptr)
	{
		if (waypoint_index >= 0 && static_cast<size_t>(waypoint_index) < std::size(paths))
		{
			*pPath = paths[waypoint_index];
			*path_index = 0;
		}
		else
		{
			return -1;
		}
	}

#ifdef _DEBUG
	int count = 0;
#endif

	while (*pPath != nullptr)
	{
		while (*path_index >= 0 && *path_index < MAX_PATH_INDEX)
		{
			if ((*pPath)->index[*path_index] != -1 && (*pPath)->index[*path_index] < num_waypoints)
			{
				if (const int index = (*pPath)->index[*path_index]; index >= 0 && index < MAX_WAYPOINTS)
				{
					if (team != -1 && (waypoints[index].flags & W_FL_TEAM_SPECIFIC) &&
						(waypoints[index].flags & W_FL_TEAM) != team)
					{
						(*path_index)++;
						continue;
					}

					(*path_index)++;

					return index;
				}
				return -1;
			}

			(*path_index)++;
		}

		*path_index = 0;

		if (*pPath)
		{
			if ((*pPath)->next != nullptr)
			{
				*pPath = (*pPath)->next;
			}
			else
			{
				break;
			}
#ifdef _DEBUG
			count++;
			if (count > 100)
				WaypointDebug();
#endif
		}
	}

	return -1;
}

int WaypointFindNearest(const edict_t* pEntity, const float range, const int team)
{
	TraceResult tr;

	if (num_waypoints < 1)
		return -1;


	int min_index = -1;
	float min_distance = 9999.0f;

	for (int i = 0; i < num_waypoints; i++)
	{
		if (waypoints[i].flags & W_FL_DELETED)
			continue;

		if (waypoints[i].flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoints[i].flags & W_FL_TEAM_SPECIFIC &&
			(waypoints[i].flags & W_FL_TEAM) != team)
			continue;

		const float distance = (waypoints[i].origin - pEntity->v.origin).Length();

		if (distance < min_distance && distance < range)
		{
			UTIL_TraceLine(pEntity->v.origin + pEntity->v.view_ofs, waypoints[i].origin,
				ignore_monsters, pEntity->v.pContainingEntity, &tr);

			if (tr.flFraction >= 1.0f)
			{
				min_index = i;
				min_distance = distance;
			}
		}
	}

	return min_index;
}

int WaypointFindNearest(const Vector& v_src, const edict_t* pEntity, const float range, const int team)
{
	TraceResult tr;

	if (num_waypoints < 1)
		return -1;


	int min_index = -1;
	float min_distance = 9999.0f;

	for (int index = 0; index < num_waypoints; index++)
	{
		if (waypoints[index].flags & W_FL_DELETED)
			continue;

		if (waypoints[index].flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoints[index].flags & W_FL_TEAM_SPECIFIC &&
			(waypoints[index].flags & W_FL_TEAM) != team)
			continue;

		const float distance = (waypoints[index].origin - v_src).Length();

		if (distance < min_distance && distance < range)
		{
			UTIL_TraceLine(v_src, waypoints[index].origin, ignore_monsters,
				pEntity->v.pContainingEntity, &tr);

			if (tr.flFraction >= 1.0f)
			{
				min_index = index;
				min_distance = distance;
			}
		}
	}

	return min_index;
}

int WaypointFindNearestGoal(const Vector& v_src, edict_t* pEntity, const float range, const int team, const int flags,
	const dataStack<int>* iIgnoreWpts)
{

	if (num_waypoints < 1)
		return -1;


	int min_index = -1;
	float min_distance = 99999.0f;

	std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

	if (iIgnoreWpts)
	{
		dataStack<int> tempStack = *iIgnoreWpts;
		int iWpt;

		while (!tempStack.IsEmpty())
		{
			if ((iWpt = tempStack.ChooseFromStack()) != -1)
				g_iFailedWaypoints[iWpt] = 1;
		}
	}

	for (int index = 0; index < num_waypoints; index++)
	{
		if (g_iFailedWaypoints[index])
			continue;

		const WAYPOINT* waypoint = &waypoints[index];

		const int wpt_flags = waypoint->flags;

		if (wpt_flags & W_FL_DELETED)
			continue;

		if (wpt_flags & W_FL_AIMING)
			continue;

		if (team != -1 && wpt_flags & W_FL_TEAM_SPECIFIC &&
			(wpt_flags & W_FL_TEAM) != team)
			continue;

		if ((wpt_flags & flags) != flags)
			continue;

		const float distance = (waypoint->origin - v_src).Length();

		if (distance < range && distance < min_distance)
		{

			min_index = index;
			min_distance = distance;
		}
	}

	return min_index;
}

int WaypointFindRandomGoal(edict_t* pEntity, const int team, const int flags, const dataStack<int>* iIgnoreWpts)
{
	int index;
	int chosen = -1;
	int count = 0;

	if (num_waypoints < 1)
		return -1;

	std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

	if (iIgnoreWpts)
	{
		dataStack<int> tempStack = *iIgnoreWpts;
		int iWpt;

		while (!tempStack.IsEmpty())
		{
			if ((iWpt = tempStack.ChooseFromStack()) != -1)
				g_iFailedWaypoints[iWpt] = 1;
		}
	}


	for (index = 0; index < num_waypoints; index++)
	{
		if (g_iFailedWaypoints[index])
			continue;

		const WAYPOINT* waypoint = &waypoints[index];

		if (waypoint->flags & W_FL_DELETED)
			continue;

		if (waypoint->flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoint->flags & W_FL_TEAM_SPECIFIC &&
			(waypoint->flags & W_FL_TEAM) != team)
			continue;

		if ((waypoint->flags & flags) != flags)
			continue;

		count++;
		if (RANDOM_LONG(1, count) == 1)
			chosen = index;
	}

	if (count == 0)
		return -1;

	return chosen;
}

int WaypointFindRandomGoal(edict_t* pEntity, const int team, const dataStack<int>* iIgnoreWpts)
{
	int index;
	int chosen = -1;
	int count = 0;

	if (num_waypoints < 1)
		return -1;

	std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

	if (iIgnoreWpts)
	{
		dataStack<int> tempStack = *iIgnoreWpts;
		int iWpt;

		while (!tempStack.IsEmpty())
		{
			if ((iWpt = tempStack.ChooseFromStack()) != -1)
				g_iFailedWaypoints[iWpt] = 1;
		}
	}


	for (index = 0; index < num_waypoints; index++)
	{
		if (g_iFailedWaypoints[index])
			continue;
		const WAYPOINT* waypoint = &waypoints[index];

		if (waypoint->flags & W_FL_DELETED)
			continue;

		if (waypoint->flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoint->flags & W_FL_TEAM_SPECIFIC &&
			(waypoint->flags & W_FL_TEAM) != team)
			continue;

		int weight = 1;
		if (waypoint->flags & (W_FL_WEAPON | W_FL_AMMO | W_FL_ARMOR | W_FL_HEALTH))
			weight = 6;
		if ((waypoint->flags & W_FL_HEALTH) && pEntity && pEntity->v.health < 70.0f)
			weight = 40;
		weight = weight * NavStale10(waypoint->origin) / 10;

		count += weight;
		if (RANDOM_LONG(1, count) <= weight)
			chosen = index;
	}

	if (count == 0)
		return -1;

	return chosen;
}

int WaypointFindRandomGoal(const Vector& v_src, edict_t* pEntity, const float range, const int team, const int flags,
	const dataStack<int>* iIgnoreWpts)
{
	int index;
	int indexes[50];
	int count = 0;

	if (num_waypoints < 1)
		return -1;


	std::memset(g_iFailedWaypoints, 0, sizeof(unsigned char) * MAX_WAYPOINTS);

	if (iIgnoreWpts)
	{
		dataStack<int> tempStack = *iIgnoreWpts;
		int iWpt;

		while (!tempStack.IsEmpty())
		{
			if ((iWpt = tempStack.ChooseFromStack()) != -1)
				g_iFailedWaypoints[iWpt] = 1;
		}
	}

	for (index = 0; index < num_waypoints; index++)
	{
		if (g_iFailedWaypoints[index])
			continue;

		const WAYPOINT* waypoint = &waypoints[index];

		if (waypoint->flags & W_FL_DELETED)
			continue;

		if (waypoint->flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoint->flags & W_FL_TEAM_SPECIFIC &&
			(waypoint->flags & W_FL_TEAM) != team)
			continue;

		if ((waypoint->flags & flags) != flags)
			continue;

		const float distance = (waypoint->origin - v_src).Length();

		if (distance < range && count < 50)
		{
			indexes[count] = index;

			count++;
		}
	}

	if (count == 0)
		return -1;

	index = RANDOM_LONG(0, count - 1);

	return indexes[index];
}

int WaypointFindNearestAiming(const Vector& v_origin)
{
	int min_index = -1;
	float min_distance = 9999.0f;

	if (num_waypoints < 1)
		return -1;

	for (int index = 0; index < num_waypoints; index++)
	{
		if (waypoints[index].flags & W_FL_DELETED)
			continue;

		if ((waypoints[index].flags & W_FL_AIMING) == 0)
			continue;

		if (const float distance = (v_origin - waypoints[index].origin).Length(); distance < min_distance && distance < 40)
		{
			min_index = index;
			min_distance = distance;
		}
	}

	return min_index;
}

void WaypointDrawBeam(edict_t* pEntity, const Vector& start, const Vector& end, const int width,
	const int noise, const int red, const int green, const int blue, const int brightness, const int speed)
{
	MESSAGE_BEGIN(MSG_ONE_UNRELIABLE, SVC_TEMPENTITY, nullptr, pEntity);
	WRITE_BYTE(TE_BEAMPOINTS);
	WRITE_COORD(start.x);
	WRITE_COORD(start.y);
	WRITE_COORD(start.z);
	WRITE_COORD(end.x);
	WRITE_COORD(end.y);
	WRITE_COORD(end.z);
	WRITE_SHORT(gBotGlobals.m_iWaypointTexture);
	WRITE_BYTE(1);
	WRITE_BYTE(10);
	WRITE_BYTE(10);
	WRITE_BYTE(width);
	WRITE_BYTE(noise);

	WRITE_BYTE(red);
	WRITE_BYTE(green);
	WRITE_BYTE(blue);

	WRITE_BYTE(brightness);
	WRITE_BYTE(speed);
	MESSAGE_END();
}

int WaypointAddOrigin(const Vector& vOrigin, const int iFlags, edict_t* pEntity,
	const bool bDraw, const bool bSound, const bool bAutoSetFlagsForPlayer)
{
	TraceResult tr;

	int index = 0;

	while (index < num_waypoints)
	{
		if (waypoints[index].flags & W_FL_DELETED)
			break;

		index++;
	}

	if (index >= MAX_WAYPOINTS)
	{
		if (pEntity)
			BotMessage(pEntity, 0, "Can't add waypoint, max waypoints already added");
		return -1;
	}

	WAYPOINT* new_waypoint = &waypoints[index];

	NavOnPointAdded(index);

	new_waypoint->flags = iFlags;
	new_waypoint->origin = vOrigin;

	if (pEntity && bAutoSetFlagsForPlayer)
	{
		if (pEntity->v.flags & FL_DUCKING)
			new_waypoint->flags |= W_FL_CROUCH;

		if (pEntity->v.movetype == MOVETYPE_FLY)
			new_waypoint->flags |= W_FL_LADDER;
	}

	edict_t* pEnt = nullptr;

	while ((pEnt = UTIL_FindEntityInSphere(pEnt, vOrigin, 72.0f)) != nullptr)
	{
		if (pEnt->v.owner != nullptr)
			continue;

		const Vector vEntOrigin = EntityOrigin(pEnt);

		UTIL_TraceLine(vOrigin, vEntOrigin, ignore_monsters, pEntity, &tr);

		if (tr.flFraction < 1.0f && tr.pHit != pEnt)
			continue;

		const char* szClassname = STRING(pEnt->v.classname);

		if (!szClassname || !szClassname[0])
			continue;

		if (std::strncmp(szClassname, "ammo_", 5) == 0)
			new_waypoint->flags |= W_FL_AMMO;
		else if (std::strncmp(szClassname, "weapon_", 7) == 0)
			new_waypoint->flags |= W_FL_WEAPON;
		else if (std::strncmp(szClassname, "item_health", 11) == 0 ||
			std::strncmp(szClassname, "item_healthkit", 14) == 0 ||
			std::strncmp(szClassname, "func_healthcharger", 18) == 0)
			new_waypoint->flags |= W_FL_HEALTH;
		else if (std::strncmp(szClassname, "item_armor", 10) == 0 ||
			std::strncmp(szClassname, "item_battery", 12) == 0 ||
			std::strncmp(szClassname, "func_recharge", 13) == 0)
			new_waypoint->flags |= W_FL_ARMOR;
	}

	if (index == num_waypoints)
		num_waypoints++;

	if (pEntity && bSound)
		UTIL_PlaySound(pEntity, "weapons/xbow_hit1.wav");

	if (gBotGlobals.m_bAutoPathWaypoint)
	{
		for (int i = 0; i < num_waypoints; i++)
		{
			if (i == index)
				continue;

			const WAYPOINT* temp_waypoint = &waypoints[i];

			if (temp_waypoint->flags & W_FL_AIMING)
				continue;

			UTIL_TraceLine(vOrigin, temp_waypoint->origin, ignore_monsters, ignore_glass, nullptr, &tr);

			const bool bVisible = tr.flFraction >= 1.0f;
			WaypointVisibility.SetVisibilityFromTo(index, i, bVisible);
			WaypointVisibility.SetVisibilityFromTo(i, index, bVisible);

			if (WaypointReachable(vOrigin, temp_waypoint->origin))
				WaypointAddPath(static_cast<short>(index), static_cast<short>(i));

			if (WaypointReachable(temp_waypoint->origin, vOrigin))
				WaypointAddPath(static_cast<short>(i), static_cast<short>(index));
		}
	}

	if (pEntity && bDraw)
		WaypointDrawIndex(pEntity, index);

	WaypointLocations.AddWptLocation(index, vOrigin);

	return index;
}

void WaypointAdd(const CClient* pClient)
{
	edict_t* pEntity = nullptr;

	if (pClient)
		pEntity = pClient->GetPlayer();

	if (pEntity)
	{
		WaypointAddOrigin(pEntity->v.origin, 0, pEntity);
	}

	return;
}

void WaypointAddAiming(edict_t* pEntity)
{

	if (num_waypoints >= MAX_WAYPOINTS)
		return;

	int index = 0;

	while (index < num_waypoints)
	{
		if (waypoints[index].flags & W_FL_DELETED)
			break;

		index++;
	}

	waypoints[index].flags = W_FL_AIMING;

	Vector v_angle = pEntity->v.v_angle;

	v_angle.x = 0;
	v_angle.z = 0;

	UTIL_MakeVectors(v_angle);

	waypoints[index].origin = pEntity->v.origin + gpGlobals->v_forward * 25;

	WaypointDrawIndex(pEntity, index);

	if (index == num_waypoints)
		num_waypoints++;
}

void WaypointDelete(CClient* pClient)
{
	if (num_waypoints < 1)
		return;

	edict_t* pEntity = pClient->GetPlayer();

	pClient->m_iCurrentWaypoint = WaypointLocations.NearestWaypoint(pEntity->v.origin, 50.0f, -1, false, true);

	const int index = pClient->m_iCurrentWaypoint;

	if (index == -1)
	{
		UTIL_PlaySound(pEntity, "weapons/wpn_denyselect.wav");

		return;
	}
































	WaypointDeletePath(static_cast<short>(index));


	if (paths[index] != nullptr)
	{
		const PATH* p = paths[index];

#ifdef _DEBUG
		int count = 0;
#endif

		while (p)
		{
			PATH* p_next = p->next;
			delete p;
			p = p_next;

#ifdef _DEBUG
			count++;
			if (count > 100) WaypointDebug();
#endif
		}

		paths[index] = nullptr;
	}

	waypoints[index].flags = W_FL_DELETED;
	waypoints[index].origin = Vector(0, 0, 0);

	WaypointLocations.DeleteWptLocation(index, reinterpret_cast<float*>(&waypoints[index].origin));

	UTIL_PlaySound(pEntity, "weapons/mine_activate.wav");
}

void WaypointCreatePath(CClient* pClient, const int cmd)
{
	if (pClient == nullptr)
		return;

	edict_t* pEdict = pClient->GetPlayer();

	if (pEdict == nullptr)
		return;

	if (cmd == 1)
	{
		pClient->m_iPathWaypointCreateIndex = WaypointLocations.NearestWaypoint(pEdict->v.origin, 50.0f, -1);

		if (pClient->m_iPathWaypointCreateIndex == -1)
		{
			UTIL_PlaySound(pEdict, "common/wpn_moveselect.wav");

			return;
		}

		UTIL_PlaySound(pEdict, "common/wpn_hudoff.wav");

		return;
	}

	if (cmd == 2)
	{
		const int waypoint1 = pClient->m_iPathWaypointCreateIndex;
		const int waypoint2 = WaypointLocations.NearestWaypoint(pEdict->v.origin, 50.0f, -1);

		bool bError = false;

		if (waypoint1 == waypoint2)
		{
			BotMessage(pEdict, 0, "Error: Waypoint is the same waypoint");
			bError = true;
		}
		else if (waypoint1 == -1 || waypoint2 == -1)
		{
			BotMessage(pEdict, 0, "Error: Waypoint invalid");
			bError = true;
		}
		else if (BotNavigate_FindPathFromTo(waypoint1, waypoint2, -1) != nullptr)
		{
			BotMessage(pEdict, 0, "Error: Waypoint already has a path to this waypoint");
			bError = true;
		}

		if (bError)
		{
			UTIL_PlaySound(pEdict, "common/wpn_denyselect.wav");

			return;
		}

		WaypointAddPath(static_cast<short>(pClient->m_iPathWaypointCreateIndex), static_cast<short>(waypoint2));

		UTIL_PlaySound(pEdict, "common/wpn_hudon.wav");
	}
}

void WaypointRemovePath(CClient* pClient, const int cmd)
{
	if (pClient == nullptr)
		return;

	edict_t* pEdict = pClient->GetPlayer();

	if (pEdict == nullptr)
		return;

	if (cmd == 1)
	{
		pClient->m_iPathWaypointRemoveIndex = WaypointLocations.NearestWaypoint(pEdict->v.origin, 50.0f, -1);

		if (pClient->m_iPathWaypointRemoveIndex == -1)
		{
			UTIL_PlaySound(pEdict, "common/wpn_moveselect.wav");

			return;
		}

		UTIL_PlaySound(pEdict, "common/wpn_hudoff.wav");

		return;
	}

	if (cmd == 2)
	{
		const int waypoint2 = WaypointLocations.NearestWaypoint(pEdict->v.origin, 50.0f, -1);

		if (pClient->m_iPathWaypointRemoveIndex == -1 || waypoint2 == -1)
		{
			UTIL_PlaySound(pEdict, "common/wpn_denyselect.wav");

			return;
		}

		WaypointDeletePath(static_cast<short>(pClient->m_iPathWaypointRemoveIndex), static_cast<short>(waypoint2));

		UTIL_PlaySound(pEdict, "common/wpn_hudon.wav");
	}
}

bool WaypointReachable(Vector v_src, Vector v_dest, const bool bDistCheck)
{
	TraceResult tr;

	float distance = (v_dest - v_src).Length();

	if (!bDistCheck || distance < REACHABLE_RANGE)
	{

		UTIL_TraceLine(v_src, v_dest, ignore_monsters,
			nullptr, &tr);

		if (tr.flFraction >= 1.0f)
		{
			if (POINT_CONTENTS(v_src) == CONTENTS_WATER &&
				POINT_CONTENTS(v_dest) == CONTENTS_WATER)
			{
				return true;
			}


			if (v_dest.z > v_src.z + MAX_JUMP_HEIGHT)
			{
				const Vector& v_new_src = v_dest;
				Vector v_new_dest = v_dest;

				v_new_dest.z = v_new_dest.z - 50;

				UTIL_TraceLine(v_new_src, v_new_dest, dont_ignore_monsters,
					nullptr, &tr);

				if (tr.flFraction >= 1.0f)
				{
					return false;
				}
			}


			const Vector v_direction = (v_dest - v_src).Normalize();
			Vector v_check = v_src;
			Vector v_down = v_src;

			v_down.z = v_down.z - 1000.0f;

			UTIL_TraceLine(v_check, v_down, ignore_monsters,
				nullptr, &tr);

			float last_height = tr.flFraction * 1000.0f;

			distance = (v_dest - v_check).Length();

			while (distance > 10.0f)
			{
				v_check = v_check + v_direction * 10.0f;

				v_down = v_check;
				v_down.z = v_down.z - 1000.0f;

				UTIL_TraceLine(v_check, v_down, ignore_monsters,
					nullptr, &tr);

				const float curr_height = tr.flFraction * 1000.0f;

				if (last_height - curr_height > MAX_JUMP_HEIGHT)
				{
					return false;
				}

				last_height = curr_height;

				distance = (v_dest - v_check).Length();
			}

			return true;
		}
	}

	return false;
}

int WaypointFindReachable(const edict_t* pEntity, const float range, const int team)
{
	int min_index = -1;
	TraceResult tr;


	float min_distance = 9999.0f;

	for (int i = 0; i < num_waypoints; i++)
	{
		if (waypoints[i].flags & W_FL_DELETED)
			continue;

		if (waypoints[i].flags & W_FL_AIMING)
			continue;

		if (team != -1 && waypoints[i].flags & W_FL_TEAM_SPECIFIC &&
			(waypoints[i].flags & W_FL_TEAM) != team)
			continue;

		const float distance = (waypoints[i].origin - pEntity->v.origin).Length();

		if (distance < min_distance)
		{
			UTIL_TraceLine(pEntity->v.origin + pEntity->v.view_ofs, waypoints[i].origin,
				ignore_monsters, pEntity->v.pContainingEntity, &tr);

			if (tr.flFraction >= 1.0f)
			{
				if (WaypointReachable(pEntity->v.origin, waypoints[i].origin))
				{
					min_index = i;
					min_distance = distance;
				}
			}
		}
	}

	if (min_distance > range)
		return -1;

	return min_index;
}

void WaypointPrintInfo(edict_t* pEntity)
{
	char msg[80];

	const int index = WaypointLocations.NearestWaypoint(pEntity->v.origin, 50.0f, -1, false, true, false, nullptr);


	if (index == -1)
		return;

	snprintf(msg, sizeof(msg), "Waypoint %d of %d total\n", index, num_waypoints);
	ClientPrint(pEntity, HUD_PRINTNOTIFY, msg);

	const int flags = waypoints[index].flags;

	if (flags & W_FL_TEAM_SPECIFIC)
	{
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a team only waypoint\n");

		for (int i = 0; i < MAX_TEAMS; i++)
		{
			if ((flags & W_FL_TEAM) == i)
				BotMessage(pEntity, 0, "This is for TEAM %d", i);
		}
	}
	if (flags & W_FL_LIFT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will use a lift button here and wait for a lift\n");
	if (flags & W_FL_LADDER)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is on a ladder\n");
	if (flags & W_FL_DOOR)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a door waypoint\n");
	if (flags & W_FL_HEALTH)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is health near this waypoint\n");
	if (flags & W_FL_ARMOR)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is armor near this waypoint\n");
	if (flags & W_FL_AMMO)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is ammo near this waypoint\n");
	if (flags & W_FL_CHECK_LIFT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will CHECK for a lift here\n");
	if (flags & W_FL_HUMAN_TOWER)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bots will tower-up here\n");
	if (flags & W_FL_WEAPON)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is a weapon near this waypoint\n");
	if (flags & W_FL_IMPORTANT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is an important waypoint\n");
	if (flags & W_FL_UNREACHABLE)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is UNREACHABLE!\n");
	if (flags & W_FL_DEFEND_ZONE)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is at a DEFEND point\n");
	if (flags & W_FL_SCIENTIST_POINT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is at a SCIENTIST goto point\n");
	if (flags & W_FL_BARNEY_POINT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is at a BARNEY goto point\n");
	if (flags & W_FL_RESCUE)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is near the RESCUE area\n");
	if (flags & W_FL_PUSHABLE)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will put a PUSHABLE object here\n");





















	if (flags & W_FL_CROUCHJUMP)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will do a LONG JUMP/CROUCH JUMP here\n");
	if (flags & W_FL_WAIT_FOR_LIFT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will WAIT for a lift before going to this waypoint\n");
	if (flags & W_FL_PAIN)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is a pain/death trigger nearby\n");
	if (flags & W_FL_WALL_STICK)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a wall stick waypoint\n");
	if (flags & W_FL_JUMP)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a jump waypoint\n");
	if (flags & W_FL_TELEPORT)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a teleport waypoint\n");
	if (flags & W_FL_TANK)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a tank waypoint\n");
	if (flags & W_FL_FLY)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This is a fly waypoint\n");
	if (flags & W_FL_STAY_NEAR)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "Bot will stay close to this waypoint\n");
	if (flags & W_FL_ENDLEVEL)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "There is a map objective/end of level here\n");
	if (flags & W_FL_OPENS_LATER)
		ClientPrint(pEntity, HUD_PRINTNOTIFY, "This waypoint is at an area which opens up later in the map\n");
}

void WaypointDrawIndex(edict_t* pEntity, int index)
{
	Vector colour;
	Vector start;
	Vector end;

	int waypoint_flags;

	WAYPOINT* waypoint;

	waypoint = &waypoints[index];

	colour = Vector(0.0f, 0.0f, 255.0f);
	start = waypoint->origin - Vector(0, 0, 34);
	end = start + Vector(0, 0, 68);

	waypoint_flags = waypoint->flags;

	if (waypoint_flags & W_FL_CROUCH)
	{
		start = waypoint->origin - Vector(0, 0, 17);
		end = start + Vector(0, 0, 34);
	}

	if (waypoint_flags & W_FL_AIMING)
	{
		start = waypoint->origin - Vector(0, 0, 10);
		end = start + Vector(0, 0, 14);
	}
	else if (waypoint_flags & W_FL_JUMP)
		colour = Vector(0.0f, 255.0f, 255.0f);
	else if (waypoint_flags & W_FL_LADDER)
	{

		PATH* pPath = nullptr;
		int pathindex = 0;

		int inextwpt;

		Vector vnextwpt;

		while ((inextwpt = WaypointFindPath(&pPath, &pathindex, index, -1)) != -1)
		{
			if (WaypointFlags(inextwpt) & W_FL_LADDER && (vnextwpt = WaypointOrigin(inextwpt)).z > waypoint->origin.z)
				break;
		}

		if (inextwpt != -1)
		{
			Vector vComp = vnextwpt - waypoint->origin;

			vComp = vComp.Normalize();

			WaypointDrawBeam(pEntity, waypoint->origin, waypoint->origin + vComp * 128, 32, 2, 0, 0, 255, 200, 1);
		}

		colour = Vector(255.0f, 255.0f, 0.0f);
	}
	else if (waypoint_flags & W_FL_DOOR)
		colour = Vector(0.0f, 0.0f, 255.0f);
	else if (waypoint_flags & W_FL_WALL_STICK)
		colour = Vector(200.0f, 150.0f, 0.0f);
	else if (waypoint_flags & W_FL_LIFT)
		colour = Vector(200.0f, 0.0f, 0.0f);
	else if (waypoint_flags & W_FL_GREN_THROW)
		colour = Vector(10.0f, 127.0f, 10.0f);
	else if (waypoint_flags & W_FL_CROUCH)
		colour = Vector(200.0f, 100.0f, 100.0f);
	else if (waypoint_flags & W_FL_CROUCHJUMP)
		colour = Vector(150.0f, 100.0f, 50.0f);
	else if (waypoint_flags & W_FL_TELEPORT)
		colour = Vector(150.0f, 150.0f, 150.0f);
	else if (waypoint_flags & W_FL_TANK)
		colour = Vector(200.0f, 100.0f, 0.0f);
	else if (waypoint_flags & W_FL_FLY)
		colour = Vector(0.0f, 50.0f, 150.0f);
	else if (waypoint_flags & W_FL_WAIT_FOR_LIFT)
		colour = Vector(100.0f, 150.0f, 100.0f);
	else if (waypoint_flags & W_FL_ENDLEVEL)
		colour = Vector(0.0f, 20.0f, 150.0f);
	else if (waypoint_flags & W_FL_HUMAN_TOWER)
		colour = Vector(200.0f, 100.0f, 200.0f);
	else if (waypoint_flags & W_FL_OPENS_LATER)
		colour = Vector(100.0f, 100.0f, 100.0f);
	else if (waypoint_flags & W_FL_UNREACHABLE)
		colour = Vector(255.0f, 255.0f, 255.0f);
	else if (waypoint_flags & W_FL_IMPORTANT)
		colour = Vector(0.0f, 255.0f, 0.0f);
	else if (waypoint_flags & W_FL_PUSHABLE)
		colour = Vector(255.0f, 127.0f, 0.0f);
	else if (waypoint_flags & W_FL_SCIENTIST_POINT)
		colour = Vector(127.0f, 127.0f, 127.0f);
	else if (waypoint_flags & W_FL_BARNEY_POINT)
		colour = Vector(0.0f, 0.0f, 127.0f);
	else if (waypoint_flags & W_FL_HEALTH)
		colour = Vector(200.0f, 200.0f, 180.0f);
	else if (waypoint_flags & W_FL_ARMOR)
		colour = Vector(220.0f, 180.0f, 180.0f);
	else if (waypoint_flags & W_FL_CHECK_LIFT)
		colour = Vector(213.0f, 234.0f, 129.0f);

	WaypointDrawBeam(pEntity, start, end, 16, 2, static_cast<int>(colour.x), static_cast<int>(colour.y), static_cast<int>(colour.z), 200, 10);
}










































































float WaypointDistance(const Vector& vOrigin, const int iWaypointIndex)
{
	assert(iWaypointIndex >= 0);

	if (iWaypointIndex < 0)
	{
		BotMessage(nullptr, 0, "Caution: WaypointDistance() received invalid waypoint index!");
		return 0;
	}

	return (waypoints[iWaypointIndex].origin - vOrigin).Length();
}

Vector WaypointOrigin(const int iWaypointIndex)
{
	assert(iWaypointIndex != -1);

	if (iWaypointIndex < 0)
	{
		BotMessage(nullptr, 0, "Caution: WaypointOrigin() received invalid waypoint index!");
		return { 0, 0, 0 };
	}

	return waypoints[iWaypointIndex].origin;
}

int WaypointFlags(const int iWaypointIndex)
{
	if (iWaypointIndex < 0 || iWaypointIndex >= MAX_WAYPOINTS)
	{
		return 0;
	}

	return waypoints[iWaypointIndex].flags;
}

int NearestWaypointToEdict(const edict_t* pEdict, const int iIgnoreWpt, const dataStack<int>* iFailedWpts)
{
	return WaypointLocations.NearestWaypoint(EntityOrigin(pEdict), REACHABLE_RANGE, iIgnoreWpt, true, false, false, iFailedWpts);
}

int NearestWaypointToOrigin(const Vector& vOrigin, const int iIgnoreWpt, dataStack<int>* iFailedWpts)
{
	return WaypointLocations.NearestWaypoint(vOrigin, REACHABLE_RANGE, iIgnoreWpt, true, false, false, iFailedWpts);
}

WAYPOINT& WAYPOINTS :: operator [] (const int index)
{
	if (index >= 0 && index < MAX_WAYPOINTS)
		return m_Waypoints[index];
	else
	{
		BugMessage(nullptr, "Waypoint Error : Index Value Doesn't Exist");
		return m_Waypoints[0];
	}
}

void CWaypointVisibilityTable::WorkOutVisibilityTable(const int iNumWaypoints) const
{
	TraceResult tr;

	ClearVisibilityTable();

	for (int i = 0; i < iNumWaypoints; i++)
	{
		const WAYPOINT* Waypoint1 = &waypoints[i];

		if (Waypoint1->flags & W_FL_DELETED)
			continue;

		for (int j = 0; j < iNumWaypoints; j++)
		{
			if (i == j)
			{
				SetVisibilityFromTo(i, j, true);
				continue;
			}

			const WAYPOINT* Waypoint2 = &waypoints[j];

			if (Waypoint2->flags & W_FL_DELETED)
				continue;

			UTIL_TraceLine(Waypoint1->origin, Waypoint2->origin + Vector(0, 0, 16.0f), ignore_monsters, ignore_glass, nullptr, &tr);

			SetVisibilityFromTo(i, j, tr.flFraction >= 1.0f);
		}
	}
}

bool CWaypointVisibilityTable::SaveToFile() const
{
	char filename[512];
	char file[256];

#ifdef __linux__
	snprintf(file, sizeof(file), "visibility/%s/%s.rcv", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#else
	snprintf(file, sizeof(file), "visibility\\%s\\%s.rcv", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#endif
	UTIL_BuildFileName(filename, file);

	if (IS_DEDICATED_SERVER())
		std::printf("saving visibility table file: %s\n", filename);

	const uint32_t dataSize = static_cast<uint32_t>(Ceiling(static_cast<float>(num_waypoints) * MAX_WAYPOINTS / 8));

	if (RCZ_CompressToFile(filename, m_VisTable, dataSize))
	{
		if (IS_DEDICATED_SERVER())
			std::printf("Saved compressed visibility table (%u bytes)\n", dataSize);
		return true;
	}

	BotMessage(nullptr, 0, "Can't save compressed Waypoint Visibility table!");
	return false;
}

bool CWaypointVisibilityTable::ReadFromFile() const
{
	char filename[512];
	char file[256];

#ifdef __linux__
	snprintf(file, sizeof(file), "visibility/%s/%s.rcv", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#else
	snprintf(file, sizeof(file), "visibility\\%s\\%s.rcv", gBotGlobals.m_szModFolder, STRING(gpGlobals->mapname));
#endif
	UTIL_BuildFileName(filename, file);

	if (IS_DEDICATED_SERVER())
		std::printf("loading visibility table file: %s\n", filename);

	const int iDesiredSize = Ceiling(static_cast<float>(num_waypoints) * MAX_WAYPOINTS / 8);

	std::memset(m_VisTable, 0, g_iMaxVisibilityByte);

	if (RCZ_IsCompressedFile(filename))
	{
		if (RCZ_DecompressFromFile(filename, m_VisTable, static_cast<uint32_t>(iDesiredSize)))
		{
			if (IS_DEDICATED_SERVER())
				std::printf("Read compressed Waypoint Visibility File Successfully\n");
			return true;
		}

		BotMessage(nullptr, 0, "Compressed visibility file found but failed to decompress");
		return false;
	}

	std::FILE* bfp = std::fopen(filename, "rb");

	if (bfp == nullptr)
	{
		BotMessage(nullptr, 0, "Can't open Waypoint Visibility table for reading!");
		return false;
	}

	std::fseek(bfp, 0, SEEK_END);
	const int iSize = std::ftell(bfp);

	if (iSize != iDesiredSize)
	{
		std::fclose(bfp);
		return false;
	}

	std::fseek(bfp, 0, SEEK_SET);

	std::fread(m_VisTable, sizeof(unsigned char), iDesiredSize, bfp);

	std::fclose(bfp);

	return true;
}

bool WaypointFlagsOnLadderOrFly(const int iWaypointFlags)
{
	return (iWaypointFlags & (W_FL_FLY | W_FL_LADDER)) > 0;
}

edict_t* PlayerNearVector(const Vector& vOrigin, float fRange)
{
	edict_t* pNearest = nullptr;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;

		if (!*STRING(pPlayer->v.netname))
			continue;

		if (!EntityIsAlive(pPlayer))
			continue;

		const float fDist = (EntityOrigin(pPlayer) - vOrigin).Length();

		if (fDist <= fRange)
		{
			fRange = fDist;

			pNearest = pPlayer;
		}
	}

	return pNearest;
}
extern "C" int rcbot_roam_point(const float* pos, int current, int previous, float* out, int* flags)
{
	int chosen = -1;
	if (current >= 0 && current < num_waypoints && !(waypoints[current].flags & W_FL_DELETED))
	{
		PATH* path = nullptr;
		int cursor = 0, count = 0, next;
		bool canReturn = false;
		while ((next = WaypointFindPath(&path, &cursor, current, -1)) != -1)
		{
			if (next == previous) { canReturn = true; continue; }
			if (waypoints[next].flags & (W_FL_DELETED | W_FL_AIMING | W_FL_UNREACHABLE))
				continue;
			if (RANDOM_LONG(0, count++) == 0)
				chosen = next;
		}
		if (chosen < 0 && canReturn && previous >= 0 && previous < num_waypoints)
			chosen = previous;
	}
	else
	{
		float best = 600.0f;
		const Vector from(pos[0], pos[1], pos[2] + 18.0f);
		for (int i = 0; i < num_waypoints; ++i)
		{
			if (i == previous)
				continue;
			if (waypoints[i].flags & (W_FL_DELETED | W_FL_AIMING | W_FL_UNREACHABLE))
				continue;
			const float dist = (waypoints[i].origin - from).Length();
			if (dist >= best)
				continue;
			TraceResult tr;
			UTIL_TraceLine(from, waypoints[i].origin, ignore_monsters, nullptr, &tr);
			if (tr.fStartSolid || tr.flFraction < 1.0f)
				continue;
			chosen = i;
			best = dist;
		}
	}
	if (chosen < 0)
		return -1;
	out[0] = waypoints[chosen].origin.x;
	out[1] = waypoints[chosen].origin.y;
	out[2] = waypoints[chosen].origin.z;
	*flags = waypoints[chosen].flags;
	return chosen;
}
