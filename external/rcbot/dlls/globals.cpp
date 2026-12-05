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
#include "cbase.h"
#else
#include "h_export_meta.h"
#include "meta_api.h"
#endif

#include "bot_const.h"
#include "bot.h"
#include "waypoint.h"
#include "bot_weapons.h"
#include "bot_commands.h"
#include "bot_client.h"
#include "bot_menu.h"
#include "dir.h"

#ifdef _WIN32
#define strcmpi _strcmpi
#endif

#include <string>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <filesystem>

extern CWaypointVisibilityTable WaypointVisibility;
extern CWaypointLocations WaypointLocations;

extern int debug_engine;

bot_research_t g_Researched[2][NUM_RESEARCH_OPTIONS] = {};
int g_iResearchGoal[2] = { 0, 0 };

extern std::FILE* fpMapConfig;
static std::FILE* fp;















void CBotGlobals::ReadBotFolder()
{
	char filename[256];

	BotMessage(nullptr, 0, "Reading Bot Folder");

	snprintf(filename, sizeof(filename), "%s/rcbot_folder.ini", m_szModFolder);

	std::ifstream file(filename);
	if (file.is_open())
	{
		std::string folder;
		if (file >> folder)
		{
			std::strncpy(m_szBotFolder, folder.c_str(), sizeof(m_szBotFolder) - 1);
			m_szBotFolder[sizeof(m_szBotFolder) - 1] = '\0';
		}
		BotMessage(nullptr, 0, "Found Bot Folder file : %s", m_szBotFolder);
	}
	else
	{
		std::strcpy(m_szBotFolder, "rcbot");
		BotMessage(nullptr, 0, "Bot Folder File not found! using default (half-life/rcbot)");
	}
}












bool CBotGlobals::NetMessageStarted(const int msg_dest, const int msg_type, const float* pOrigin, edict_t* ed)
{
	if (m_bNetMessageStarted)
	{
		assert(!m_bNetMessageStarted);
		return false;
	}

	m_bNetMessageStarted = true;

	if (gpGlobals->deathmatch)
	{
		if (debug_engine)
		{
			std::ofstream log_file("bot.txt", std::ios_base::app);
			if (log_file.is_open())
			{
				log_file << "pfnMessageBegin: edict=" << ed
					<< " dest=" << msg_dest << " type=" << msg_type << "\n";
			}
		}

		m_CurrentMessage = nullptr;
		m_iCurrentMessageState = 0;
		m_iCurrentMessageState2 = 0;
		m_iBotMsgIndex = -1;

		if (ed)
		{
			const int index = UTIL_GetBotIndex(ed);

			m_CurrentMessage = m_NetEntityMessages.GetMessage(msg_type, nullptr);

			if (m_CurrentMessage &&  IsDebugLevelOn(BOT_DEBUG_MESSAGE_LEVEL))
			{
				m_pDebugMessage = m_CurrentMessage;

				ALERT(at_console, "------ MESSAGE_BEGIN(\"%s\") : \"%s\" -------\n", m_CurrentMessage->getMessageName(), STRING(ed->v.netname));
			}

			if (IsNS())
			{
				if (m_CurrentMessage)
				{
					if (m_CurrentMessage->IsMessageName("AlienInfo"))
					{
						m_fAutoBuildTime = gpGlobals->time + 0.1f;
					}
				}
			}






















			if (m_CurrentMessage)
			{
				m_pMessageEntity = ed;

				if (m_CurrentMessage->isStateMsg())
				{
					static_cast<CBotStatedNetMessage*>(m_CurrentMessage)->init(index);
				}
				if (m_CurrentMessage->humansAllowed() || index != -1)
				{
					m_iBotMsgIndex = static_cast<short>(index);
				}
				else if (!IsDebugLevelOn(BOT_DEBUG_MESSAGE_LEVEL))
				{
					m_CurrentMessage = nullptr;
				}
			}
		}
		else if (msg_dest == MSG_ALL)
		{
			m_CurrentMessage = m_NetAllMessages.GetMessage(msg_type, nullptr);

			if (m_CurrentMessage &&  IsDebugLevelOn(BOT_DEBUG_MESSAGE_LEVEL))
			{
				m_pDebugMessage = m_CurrentMessage;
				ALERT(at_console, "------ MESSAGE_BEGIN(\"%s\") : (MSG_ALL message) -------\n", m_CurrentMessage->getMessageName());
			}
		}
	}

	return true;
}

void CBotGlobals::StartFrame_NS(int& iIndex, CBot*& pBot)
{
	int iNumHivesUp = 0;
	int iNumUpgrades = 0;

	m_bHasDefTech = false;
	m_bHasMovTech = false;
	m_bHasSensTech = false;

	SetCommander(UTIL_GetCommander());

	if (!IsCombatMap() && IsConfigSettingOn(BOT_CONFIG_MARINE_AUTO_BUILD) && (!m_bAutoBuilt && (m_fAutoBuildTime != 0.0f && m_fAutoBuildTime < gpGlobals->time)))
	{
		edict_t* pEntity = nullptr;


		pEntity = UTIL_FindEntityByClassname(pEntity, "team_command");

		if (pEntity)
		{
			Vector vOrigin = pEntity->v.origin;

			int iWpt = WaypointLocations.NearestWaypoint(vOrigin, REACHABLE_RANGE, -1, false);

			if (iWpt == -1)
				BotMessage(nullptr, 0, "No waypoints for auto-build!!!");
			else
			{
				iWpt = WaypointLocations.NearestWaypoint(WaypointOrigin(iWpt), REACHABLE_RANGE, iWpt, false);

				if (iWpt == -1)
					BotMessage(nullptr, 0, "No waypoints for auto-build!!!");
				else
				{
					TraceResult tr;

					vOrigin = WaypointOrigin(iWpt);

					UTIL_TraceLine(vOrigin, vOrigin - Vector(0, 0, 100), ignore_monsters, pEntity, &tr);

					vOrigin = tr.vecEndPos + Vector(0, 0, 8);


					BotFunc_NS_MarineBuild(AVH_USER3_INFANTRYPORTAL, "team_infportal", vOrigin);
				}
			}
		}
		else
			BotMessage(nullptr, 0, "No marine spawn found for auto-build!!!");

		m_bAutoBuilt = true;
	}

	for (iIndex = 0; iIndex < BOT_MAX_HIVES; iIndex++)
	{
		const hive_info_t* pHiveInfo = &m_Hives[iIndex];


		if (IsConfigSettingOn(BOT_CONFIG_NOT_NS3_FINAL))
		{
			if (pHiveInfo->pHive && (pHiveInfo->pHive->v.fuser1 > 0))
			{
				iNumHivesUp++;
			}
		}
		else
		{
			if (pHiveInfo->pHive && (pHiveInfo->pHive->v.fuser2 > 0))
			{
				iNumHivesUp++;
			}
		}
	}


	if (m_bCanUpgradeDef)
		iNumUpgrades++;
	if (m_bCanUpgradeMov)
		iNumUpgrades++;
	if (m_bCanUpgradeSens)
		iNumUpgrades++;

	if (UTIL_GetNumHives() == iNumUpgrades)
	{
		m_bHasDefTech = m_bCanUpgradeDef;
		m_bHasMovTech = m_bCanUpgradeMov;
		m_bHasSensTech = m_bCanUpgradeSens;
	}
	else
	{
		m_bHasDefTech = true;
		m_bHasMovTech = true;
		m_bHasSensTech = true;
	}

	if (IsCombatMap() && m_pMarineStart)
	{
		if (m_CommConsole.IsUnderAttack())
		{
			CBotTask m_NewSchedule[3] = { CBotTask(BOT_TASK_FIND_PATH,0, nullptr,-1,0,m_pMarineStart->v.origin),
				CBotTask(BOT_TASK_SEARCH_FOR_ENEMY),
				CBotTask(BOT_TASK_SENSE_ENEMY) };

			for (CBot& m_Bot : m_Bots)
			{
				pBot = &m_Bot;

				if (pBot->IsUsed())
				{
					if (!pBot->m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_STRUCTURE))
					{
						if (pBot->IsMarine())
						{
							pBot->m_Tasks.FlushTasks();
							pBot->m_Tasks.AddNewSchedule(BOT_SCHED_NS_CHECK_STRUCTURE, m_NewSchedule, 3);
						}
					}
				}
			}
		}
		else
			m_CommConsole.Update();
	}
	int iBuildingPriority = 0;

	if (const edict_t* pBuildingUnderAttack = m_HiveMind.Tick(&iBuildingPriority))
	{
		CBotTask m_NewSchedule[3] = { CBotTask(BOT_TASK_FIND_PATH,0, nullptr,-1,0,pBuildingUnderAttack->v.origin),
									 CBotTask(BOT_TASK_SEARCH_FOR_ENEMY),
									 CBotTask(BOT_TASK_SENSE_ENEMY) };

		for (CBot& m_Bot : m_Bots)
		{
			pBot = &m_Bot;

			if (pBot->IsUsed())
			{
				const int iGotoChance = static_cast<int>(static_cast<float>(iBuildingPriority) / 6 * 100);

				if (pBuildingUnderAttack->v.iuser3 == AVH_USER3_HIVE)
				{
					if (!pBot->m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_HIVE))
					{
						if (pBot->IsAlien() && !pBot->IsGorge() && RANDOM_LONG(0, 100) < iGotoChance)
						{
							pBot->m_Tasks.FlushTasks();
							pBot->m_Tasks.AddNewSchedule(BOT_SCHED_NS_CHECK_HIVE, m_NewSchedule, 3);
						}
					}
				}
				else if (!pBot->m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_STRUCTURE))
				{
					if (pBot->IsAlien() && !pBot->IsGorge() && RANDOM_LONG(0, 100) < iGotoChance)
					{
						pBot->m_Tasks.FlushTasks();
						pBot->m_Tasks.AddNewSchedule(BOT_SCHED_NS_CHECK_STRUCTURE, m_NewSchedule, 3);
					}
				}
			}
		}
	}
}

void CBotGlobals::StartFrame()
{
	static int iIndex = 0;
	static CBot* pBot = nullptr;
	static float fPreviousTime = -1.0f;
	static int iNumClients = 0;
	static bool bUpdateClientData;
	static bool bCheckedTeamplay = false;

	if (bCheckedTeamplay && m_iCurrentMod)
	{
		if (m_bTeamPlay == (CVAR_GET_FLOAT("mp_teamplay") > 0.0f))
			m_bTeamPlay = true;
		else if (m_bTeamPlay == (CVAR_GET_FLOAT("mp_teamplay") <= 0.0f))
			m_bTeamPlay = false;

	}

	if (gpGlobals->time + 0.1f < fPreviousTime)
	{
		bCheckedTeamplay = false;
	}
	else
	{
		if (m_iMaxPathRevs == 0)
			m_iMaxPathRevs = 150;

		if (fpMapConfig != nullptr && m_fMapInitTime + 10.0f < gpGlobals->time && m_fReadConfigTime < gpGlobals->time)
			ReadMapConfig();

		bUpdateClientData = !IsMod(MOD_DMC) && !IsMod(MOD_TS) && m_fClientUpdateTime <= gpGlobals->time;

		if (bUpdateClientData)
		{
			m_fClientUpdateTime = gpGlobals->time + 1.0f;
		}

		if (m_bBotCanRejoin == false)
		{
			if (m_fMapInitTime + 10.0f < gpGlobals->time)
			{
				if (m_fBotRejoinTime < gpGlobals->time)
				{
					m_bBotCanRejoin = true;
				}
			}
		}

		CClient* pClient;
		edict_t* pPlayer;

		if (m_iCurrentMod == MOD_NS)
		{
			StartFrame_NS(iIndex, pBot);
		}

		m_iNumBots = 0;











		iNumClients = UTIL_GetNumClients() + GetNumJoiningClients();

		for (iIndex = 0; iIndex < MAX_PLAYERS; iIndex++)
		{
			pBot = &m_Bots[iIndex];

			if (pBot->IsUsed())
			{
				m_iNumBots++;
			}

			if ((pClient = m_Clients.GetClientByIndex(iIndex)) == nullptr)
				continue;

			if (!pClient->IsUsed())
				continue;

			if ((pPlayer = pClient->GetPlayer()) == nullptr)
				continue;

			if (!*STRING(pPlayer->v.netname))
				CClients::ClientDisconnected(pClient);
			else
			{
				pClient->Think();
			}
		}

		bool bBotJoin = false;

		if (IsConfigSettingOn(BOT_CONFIG_BOTS_LEAVE_AND_JOIN))
		{
			const int iClientsInGame = iNumClients;
			const float val = static_cast<float>(iClientsInGame) / static_cast<float>(gpGlobals->maxClients) * RANDOM_FLOAT(4.9f, 6.3f);

			bBotJoin = val < 0.75f;
		}

		const bool bServerFull = iNumClients >= gpGlobals->maxClients;

		for (iIndex = 0; iIndex < MAX_PLAYERS; iIndex++)
		{
			pBot = &m_Bots[iIndex];

			if (pBot->m_iRespawnState != RESPAWN_IDLE)
			{
				if (!bServerFull && m_bBotCanRejoin)
				{
					bool bAddBot = false;

					if (m_iMaxBots == -1 &&
						m_iMinBots == -1)
					{
						if (pBot->m_iRespawnState == RESPAWN_NEED_TO_REJOIN)
							bAddBot = true;
						else
						{
							bAddBot = bBotJoin;
						}
					}

					if (m_iMaxBots != -1)
					{
						if (iNumClients < m_iMaxBots)
							bAddBot = true;
					}

					if (m_iMinBots != -1)
					{
						if (m_iNumBots < m_iMinBots)
							bAddBot = true;
					}

					if (bAddBot)
					{
						BotFunc_AddBot(nullptr, nullptr, nullptr, nullptr, nullptr);

						m_bBotCanRejoin = false;
						m_fBotRejoinTime = gpGlobals->time + 5.0f;

					}
				}

				continue;
			}

			if (pBot->IsUsed())
			{
				if (pBot->HasCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME))
				{
					if (pBot->m_fLeaveTime == 0.0f)
					{
						pBot->m_fLeaveTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 8.0f);

						pBot->BotEvent(BOT_EVENT_LEAVING);
					}
					else if (pBot->m_fLeaveTime < gpGlobals->time)
					{
						pBot->m_bKick = true;
						pBot->m_fLeaveTime = 0.0f;
						pBot->RemoveCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME);
					}
				}

				if (pBot->m_bKick)
				{
					char cmd[80];



					snprintf(cmd, sizeof(cmd), "kick \"%s\"\n", pBot->m_szBotName);

					SERVER_COMMAND(cmd);

					pBot->m_bKick = false;
				}
				else if (pBot->IsAlive() && pBot->m_bKill)
				{
#ifdef RCBOT_META_BUILD
					MDLL_ClientKill(pBot->m_pEdict);
#else
					ClientKill(pBot->m_pEdict);
#endif
					pBot->m_bKill = false;
				}
				else
				{

if (bUpdateClientData)
						{

							if (pBot->m_iBotWeapons != pBot->pev->weapons)
							{
								int j;


								if (IsNS() && !IsConfigSettingOn(BOT_CONFIG_NOT_NS3_FINAL))
								{



									for (j = 1; j < MAX_WEAPONS; j++)
									{
										const bool bHasWeapon = pBot->HasWeapon(j);

										if (static_cast<size_t>(j) < sizeof(int) * CHAR_BIT && pBot->pev->weapons & (1 << j) && !bHasWeapon)
										{
											CBotWeapon* pWeapon = pBot->m_Weapons.GetWeapon(j);

											bool bWeaponStatus = true;

											if (pWeapon)
												bWeaponStatus = pWeapon->HasWeapon(pBot->m_pEdict);

											pBot->m_Weapons.AddWeapon(j);

											pWeapon = pBot->m_Weapons.GetWeapon(j);

											if (pWeapon)
												pWeapon->setHasWeapon(bWeaponStatus);

											pBot->m_iBotWeapons |= 1 << j;
										}
										else if (!(pBot->pev->weapons & 1 << j) && bHasWeapon)
										{
											if (CBotWeapon* pWeapon = pBot->m_Weapons.GetWeapon(j))
												pWeapon->setHasWeapon(false);

											pBot->m_Weapons.RemoveWeapon(j);
											pBot->m_iBotWeapons &= ~(1 << j);
										}
									}
								}
								else if (IsMod(MOD_TS))
									pBot->m_Weapons.AddWeapon(36);
								else
								{
									pBot->m_iBotWeapons = pBot->pev->weapons;

									pBot->m_Weapons.RemoveWeapons();

									pBot->m_iBotWeapons = 0;

									for (j = 1; j < std::fmin(MAX_WEAPONS, sizeof(int) * CHAR_BIT); j++)
									{
										if (pBot->pev->weapons & 1 << j)
										{
											pBot->m_Weapons.AddWeapon(j);
										}
									}

									pBot->m_iBotWeapons = pBot->pev->weapons;
								}
							}
						}

						pBot->Think();

						pBot->RunPlayerMove();
				}
			}
		}

		m_Squads.UpdateAngles();


		if (m_BotCam.IsWorking())
			m_BotCam.Think();
		else
			m_BotCam.Spawn();
	}

	iIndex = 0;

	fPreviousTime = gpGlobals->time;
}









































































































































































void CBotGlobals::KeyValue(edict_t* pentKeyvalue, const KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "master"))
	{
		m_Masters.AddMaster(pentKeyvalue, pkvd->szValue);
	}































































































































































}

void CBotGlobals::MapInit()
{
	int i;
	char szTemp[256];

	for (i = 0; i < MAX_PLAYERS; i++)
	{
		m_Bots[i].FreeLocalMemory();
	}

	std::memset(&m_Squads, 0, sizeof(CBotSquads));
	std::memset(m_iJoiningClients, 0, sizeof(int) * MAX_PLAYERS);
	std::memset(m_iTeamScores, 0, sizeof(int) * MAX_TEAMS);
	m_pDebugMessage = nullptr;
	m_pMarineStart = nullptr;
	m_bAutoPathWaypoint = true;
	m_bWaypointsHavePaths = false;
	m_iBotMsgIndex = -1;
	m_iCurrentMessageState = 0;
	m_iCurrentMessageState2 = 0;
	m_bIsFakeClientCommand = false;
	m_CurrentMessage = nullptr;
	m_fAutoBuildTime = 0.0f;
	m_bAutoBuilt = false;
	m_bNetMessageStarted = false;
	m_CurrentHandledCvar = nullptr;
	m_fMapInitTime = 0.0f;
	m_fBotRejoinTime = 5.0f;
	m_pCommander.Set(nullptr);

	m_bHasDefTech = false;
	m_bHasSensTech = false;
	m_bHasMovTech = false;

	m_bCanUpgradeDef = false;
	m_bCanUpgradeSens = false;
	m_bCanUpgradeMov = false;

	std::memset(m_Hives, 0, sizeof(hive_info_t) * BOT_MAX_HIVES);

	m_fClientUpdateTime = 0.0f;
	m_bBotCanRejoin = false;

	m_fNextJoinTeam = 0.0f;
	m_iNumBots = 0;

	m_bTeamPlay = false;

	m_currCapPoint = nullptr;
	m_currFlag = nullptr;

	prevBackPackInvalid = false;
	prevCapturePointInvalid = false;
	prevFlagInvalid = false;

	const char* mapname = STRING(gpGlobals->mapname);






































if (IsMod(MOD_TS))
	{
		if (std::strncmp(mapname, "tm_", 3) == 0)
		{
			setMapType(NON_TS_TEAMPLAY);
			m_bTeamPlay = true;
		}
	}
	else if (IsMod(MOD_GEARBOX))
	{
		if (std::strncmp(mapname, "op4ctf_", 7) == 0 ||
			std::strncmp(mapname, "op4cp_", 6) == 0)
		{
			setMapType(NON_TS_TEAMPLAY);
			m_bTeamPlay = true;
		}
	}
	else if (IsMod(MOD_WW))
	{
		m_bTeamPlay = true;
	}
	else if (IsMod(MOD_SI))
	{
		m_bTeamPlay = true;

		std::memset(g_Researched, 0, sizeof(g_Researched));
		g_iResearchGoal[0] = 0;
		g_iResearchGoal[1] = 0;
	}

	PRECACHE_MODEL("models/mechgibs.mdl");

	m_sModelIndexFireball = PRECACHE_MODEL("sprites/zerogxplode.spr");

	m_pMarineStart = nullptr;

	prevFlagInvalid = false;
	prevBackPackInvalid = false;
	prevCapturePointInvalid = false;
	m_currCapPoint = nullptr;
	m_currFlag = nullptr;

	m_fAutoBuildTime = 0.0f;
	m_bAutoBuilt = false;

	std::memset(m_Hives, 0, sizeof(hive_info_t) * BOT_MAX_HIVES);

	m_iWaypointTexture = PRECACHE_MODEL("sprites/lgtning.spr");
	m_bGameRules = true;

	m_fMapInitTime = gpGlobals->time;
	m_fBotRejoinTime = gpGlobals->time;

	SetCommander(nullptr);

	m_bCanUpgradeDef = false;
	m_bCanUpgradeSens = false;
	m_bCanUpgradeMov = false;

	m_bCombatMap = std::strncmp("co_", STRING(gpGlobals->mapname), 3) == 0;

#ifdef __linux__
	snprintf(szTemp, sizeof(szTemp), "map_configs/%s/%s.cfg", m_szModFolder, STRING(gpGlobals->mapname));
#else
	snprintf(szTemp, sizeof(szTemp), "map_configs\\%s\\%s.cfg", m_szModFolder, STRING(gpGlobals->mapname));
#endif
	char filename[512];

	UTIL_BuildFileName(filename, szTemp);

	fpMapConfig = std::fopen(filename, "r");

	if (fpMapConfig == nullptr)
		BotMessage(nullptr, 0, "No map specific config file found (%s)", filename);
	else
	{
		BotMessage(nullptr, 0, "map specific config file found...");


		for (i = 0; i < MAX_PLAYERS; i++)
		{
			m_Bots[i].Init();
			m_Bots[i].m_iRespawnState = RESPAWN_NONE;
		}
	}
}

const char* CBotGlobals::GetModInfo()
{
	char game_dir[256];

	GET_GAME_DIR(game_dir);

	size_t pos = 0;

	if (std::strchr(game_dir, '/') != nullptr)
	{
		pos = std::strlen(game_dir) - 1;

		while (pos && game_dir[pos] != '/')
			pos--;

		if (pos == 0)
		{

			BotMessage(nullptr, 1, "Error determining MOD directory name!");
		}

		pos++;
	}

	m_szModFolder = m_Strings.GetString(&game_dir[pos]);

	CModInfo* pModInfo = m_Mods.GetModInfo(m_szModFolder);

	if (pModInfo != nullptr)
	{
		m_iCurrentMod = pModInfo->GetModId();

		m_bIsNS = m_iCurrentMod == MOD_NS;

		GameInit();

#ifndef RCBOT_META_BUILD
		return pModInfo->GetDllFileName(m_szModFolder);
#endif
	}
	GameInit();

	return nullptr;
}

void CBotGlobals::LoadBotModels()
{
	char path[MAX_PATH];
	char search_path[MAX_PATH];
	char dirname[MAX_PATH];
	char filename[MAX_PATH];
	struct stat stat_str;
#ifndef __linux__
	HANDLE directory = nullptr;
#else
	DIR* directory = nullptr;
#endif

	m_uaBotModels.Init();

	for (int iAttempt = 0; iAttempt < 2; iAttempt++)
	{
		if (iAttempt == 0)
		{
			std::strcpy(path, m_szModFolder);

#ifdef __linux__
			std::strcat(path, "/models/player");
#else
			std::strcat(path, "\\models\\player");
#endif

			if (stat(path, &stat_str) != 0 || !HasSubDirectories(path))
				continue;
		}
		else
		{
#ifdef __linux__
			std::strcpy(path, "valve/models/player");
#else
			std::strcpy(path, "valve\\models\\player");
#endif
		}

		std::strcpy(search_path, path);

#ifndef __linux__
		std::strcat(search_path, "/*");
#endif

		int iModelsAdded = 0;
		directory = nullptr;


		while ((directory = FindDirectory(directory, dirname, search_path)) != nullptr)
		{
			if (std::strcmp(dirname, ".") == 0 || std::strcmp(dirname, "..") == 0)
				continue;

			std::strcpy(filename, path);
#ifdef __linux__
			std::strcat(filename, "/");
#else
			std::strcat(filename, "\\");
#endif
			std::strcat(filename, dirname);
			std::strcat(filename, "/");
			std::strcat(filename, dirname);
			std::strcat(filename, ".mdl");

			if (stat(filename, &stat_str) == 0)
			{
				m_uaBotModels.Add(m_Strings.GetString(dirname));
				iModelsAdded++;
			}
		}

		if (iModelsAdded > 0)
			break;
	}
}

void CBotGlobals::ReadConfig()
{
	char filename[256];

	UTIL_BuildFileName(filename, "bot_config.ini", nullptr);

	if (std::FILE* fp = std::fopen(filename, "r"))
	{
		char cmd_line[64];
		char arg1[64];
		char arg2[64];
		char arg3[64];
		char arg4[64];
		char buffer[256];

		while (std::fgets(buffer, 127, fp) != nullptr)
		{
			unsigned i = 0;

			size_t length = std::strlen(buffer);

			if (buffer[0] == '#')
				continue;

			if (length > 0 && buffer[length - 1] == '\n')
			{
				buffer[length - 1] = 0;
				length--;
			}

			if (length == 0)
				continue;

			while (i < length && buffer[i] == ' ')
				i++;

			int j = 0;

			while (i < length && buffer[i] != ' ')
				cmd_line[j++] = buffer[i++];
			cmd_line[j] = 0;
			while (i < length && buffer[i] == ' ')
				i++;

			j = 0;

			while (i < length && buffer[i] != ' ')
				arg1[j++] = buffer[i++];
			arg1[j] = 0;
			while (i < length && buffer[i] == ' ')
				i++;

			j = 0;

			while (i < length && buffer[i] != ' ')
				arg2[j++] = buffer[i++];
			arg2[j] = 0;
			while (i < length && buffer[i] == ' ')
				i++;

			j = 0;

			while (i < length && buffer[i] != ' ')
				arg3[j++] = buffer[i++];
			arg3[j] = 0;
			while (i < length && buffer[i] == ' ')
				i++;

			j = 0;

			while (i < length && buffer[i] != ' ')
				arg4[j++] = buffer[i++];
			arg4[j] = 0;

			m_CurrentHandledCvar = m_BotCvars.GetCvar(cmd_line);

			if (m_CurrentHandledCvar)
				m_CurrentHandledCvar->action(nullptr, arg1, arg2, arg3, arg4);
			else
				BotMessage(nullptr, 0, "Error with config, unknown command : %s", cmd_line);
		}

		std::fclose(fp);
	}
	else
		BotMessage(nullptr, 0, "Error: could not find bot config file (%s)", filename);
}

void CBotGlobals::saveLearnedData() const
{
	char szFilename[256];
	char tmpFilename[64];

	for (int i = 0; i < MAX_TEAMS; i++)
	{
		CLearnedHeader header = CLearnedHeader(i);

		snprintf(tmpFilename, sizeof(tmpFilename), "team%d.rld", i);
		UTIL_BuildFileName(szFilename, tmpFilename);

		std::FILE* bfp = std::fopen(szFilename, "wb");

		if (bfp)
		{
			std::fwrite(&header, sizeof(CLearnedHeader), 1, bfp);
			this->m_enemyCostGAsForTeam[i].save(bfp);
			std::fclose(bfp);
		}

	}

	snprintf(tmpFilename, sizeof(tmpFilename), "tsweaps.rld");
	UTIL_BuildFileName(szFilename, tmpFilename);

	std::FILE* bfp = std::fopen(szFilename, "wb");

	if (bfp)
	{
		this->m_TSWeaponChoices.save(bfp);
		std::fclose(bfp);
	}


	if (IsNS() && IsCombatMap())
	{
		snprintf(tmpFilename, sizeof(tmpFilename), "combat0.rld");
		UTIL_BuildFileName(szFilename, tmpFilename);

		bfp = std::fopen(szFilename, "wb");

		if (bfp)
		{
			this->m_pCombatGA[0].save(bfp);
			std::fclose(bfp);
		}

		snprintf(tmpFilename, sizeof(tmpFilename), "combat1.rld");
		UTIL_BuildFileName(szFilename, tmpFilename);

		bfp = std::fopen(szFilename, "wb");

		if (bfp)
		{
			this->m_pCombatGA[1].save(bfp);
			std::fclose(bfp);
		}

	}
}

void CBotGlobals::loadLearnedData()
{
	char szFilename[256];
	char tmpFilename[64];

	for (int i = 0; i < MAX_TEAMS; i++)
	{
		CLearnedHeader header = CLearnedHeader(i);
		const CLearnedHeader checkheader = CLearnedHeader(i);

		snprintf(tmpFilename, sizeof(tmpFilename), "team%d.rld", i);
		UTIL_BuildFileName(szFilename, tmpFilename);

		std::FILE* bfp = std::fopen(szFilename, "rb");

		if (bfp)
		{
			std::fread(&header, sizeof(CLearnedHeader), 1, bfp);

			if (header == checkheader)
				this->m_enemyCostGAsForTeam[i].load(bfp, 16);
			else
				BotMessage(nullptr, 0, "Team's learned data for %s header mismatch", tmpFilename);

			std::fclose(bfp);
		}
	}

	snprintf(tmpFilename, sizeof(tmpFilename), "tsweaps.rld");
	UTIL_BuildFileName(szFilename, tmpFilename);

	std::FILE* bfp = std::fopen(szFilename, "rb");

	if (bfp)
	{
		this->m_TSWeaponChoices.load(bfp, 16);
		std::fclose(bfp);
	}

	if (IsNS())
	{
		snprintf(tmpFilename, sizeof(tmpFilename), "combat0.rld");
		UTIL_BuildFileName(szFilename, tmpFilename);
		bfp = std::fopen(szFilename, "rb");

		if (bfp)
		{
			this->m_pCombatGA[0].setPopType(TYPE_INTGAVALS);
			this->m_pCombatGA[0].load(bfp, 16);
			std::fclose(bfp);
		}

		snprintf(tmpFilename, sizeof(tmpFilename), "combat1.rld");
		UTIL_BuildFileName(szFilename, tmpFilename);
		bfp = std::fopen(szFilename, "rb");

		if (bfp)
		{
			this->m_pCombatGA[1].setPopType(TYPE_INTGAVALS);
			this->m_pCombatGA[1].load(bfp, 16);
			std::fclose(bfp);
		}
	}
}

void CBotGlobals::GameInit()
{
	ReadBotFolder();

	m_iForceTeam = -1;

	switch (m_iCurrentMod)
	{
	case MOD_NS:
		m_ThingsToBuild = new CThingsToBuild();
		ReadThingsToBuild();
		break;
	default:
		break;
	}

	LoadBotModels();
	ReadBotUsersConfig();
	SetupNetMessages();
	SetupCommands();
	SetupBotChat();

	ReadConfig();
	m_Weapons.Init();
	m_WeaponPresets.ReadPresets();

	loadLearnedData();

	BotMessage(nullptr, 0, "RCBOT BUILD %s-%s", __DATE__, __TIME__);
}

void CBotGlobals::FreeLocalMemory()
{
	int i;

	WaypointInit();

	m_pDebugMessage = nullptr;

	this->m_BotCam.Clear();

	this->m_HiveMind.FreeLocalMemory();
	this->m_Masters.FreeLocalMemory();
	this->m_Squads.FreeMemory();
	this->m_CurrentHandledCvar = nullptr;
	this->m_CurrentMessage = nullptr;
	this->m_iBotMsgIndex = -1;
	this->m_iCurrentMessageState = 0;
	this->m_iCurrentMessageState2 = 0;
	this->m_iFakeArgCount = 0.0f;
	this->m_bIsFakeClientCommand = false;


	this->m_bWaypointsHavePaths = false;
	this->m_bBotCanRejoin = false;
	this->m_bCanUpgradeDef = false;
	this->m_bCanUpgradeMov = false;
	this->m_bCanUpgradeSens = false;
	this->m_bHasDefTech = false;
	this->m_bHasSensTech = false;
	this->m_bHasMovTech = false;

	for (i = 0; i < MAX_PLAYERS; i++)
	{
		this->m_Bots[i].m_Weapons.RemoveWeapons();
	}










	for (i = 0; i < MAX_TEAMS; i++)
		this->m_TeamTechs[i].freeMemory();
}

void CBotGlobals::ReadThingsToBuild() const
{
	char filename[512];

	UTIL_BuildFileName(filename, "things_to_build.ini", nullptr);

	std::FILE* fp = std::fopen(filename, "r");

	int iNum;
	int iPriority;

	if (fp)
	{
		char szbuffer[256];
		char szline[256];
		int iBuilding = 0;

		m_ThingsToBuild->Clear();

		while (std::fgets(szbuffer, 255, fp) != nullptr)
		{
			szbuffer[255] = 0;

			if (szbuffer[0] == '#')
				continue;

			size_t iLen = std::strlen(szbuffer);

			if (iLen == 0)
				continue;

			if (szbuffer[iLen - 1] == '\n')
				szbuffer[--iLen] = 0;

			if (iLen == 0)
				continue;

			if (szbuffer[0] == '[')
			{
				unsigned i = 1;
				int j = 0;

				while (i < iLen && szbuffer[i] != ']')
					szline[j++] = szbuffer[i++];
				szline[j] = 0;

				if (std::strcmp(szline, "hive") == 0)
					iBuilding = AVH_USER3_HIVE;
				else if (std::strcmp(szline, "alienrestower") == 0)
					iBuilding = AVH_USER3_ALIENRESTOWER;
				else if (std::strcmp(szline, "off") == 0)
					iBuilding = AVH_USER3_OFFENSE_CHAMBER;
				else if (std::strcmp(szline, "def") == 0)
					iBuilding = AVH_USER3_DEFENSE_CHAMBER;
				else if (std::strcmp(szline, "mov") == 0)
					iBuilding = AVH_USER3_MOVEMENT_CHAMBER;
				else if (std::strcmp(szline, "sen") == 0)
					iBuilding = AVH_USER3_SENSORY_CHAMBER;

				continue;
			}
			if (iBuilding)
			{
				CThingToBuild* theThingsToBuild = nullptr;

				switch (iBuilding)
				{
				case AVH_USER3_HIVE:
					theThingsToBuild = &m_ThingsToBuild->m_forHive;
					break;
				case AVH_USER3_ALIENRESTOWER:
					theThingsToBuild = &m_ThingsToBuild->m_forResTower;
					break;
				case AVH_USER3_OFFENSE_CHAMBER:
					theThingsToBuild = &m_ThingsToBuild->m_forOffenseChamber;
					break;
				case AVH_USER3_DEFENSE_CHAMBER:
					theThingsToBuild = &m_ThingsToBuild->m_forDefenseChamber;
					break;
				case AVH_USER3_MOVEMENT_CHAMBER:
					theThingsToBuild = &m_ThingsToBuild->m_forMovementChamber;
					break;
				case AVH_USER3_SENSORY_CHAMBER:
					theThingsToBuild = &m_ThingsToBuild->m_forSensoryChamber;
					break;
				}

				if (theThingsToBuild)
				{
					if (std::sscanf(szbuffer, "offs=%d,priority=%d", &iNum, &iPriority) == 2)
						theThingsToBuild->m_iOffs = CStructToBuild(iNum, iPriority);
					else if (std::sscanf(szbuffer, "defs=%d,priority=%d", &iNum, &iPriority) == 2)
						theThingsToBuild->m_iDefs = CStructToBuild(iNum, iPriority);
					else if (std::sscanf(szbuffer, "movs=%d,priority=%d", &iNum, &iPriority) == 2)
						theThingsToBuild->m_iMovs = CStructToBuild(iNum, iPriority);
					else if (std::sscanf(szbuffer, "sens=%d,priority=%d", &iNum, &iPriority) == 2)
						theThingsToBuild->m_iSens = CStructToBuild(iNum, iPriority);
				}
			}
		}

		std::fclose(fp);
	}
	else
		BotMessage(nullptr, 0, "Error: could not find NS aliens build file (%s)", filename);
}

void CBotGlobals::FreeGlobalMemory()
{
	this->FreeLocalMemory();

	int i;

	for (i = 0; i < BOT_MENU_MAX_ITEMS; i++)
		m_Menus[i].DestroyMenu();

	if (this->m_ThingsToBuild)
	{
		delete this->m_ThingsToBuild;
		this->m_ThingsToBuild = nullptr;
	}

	WaypointVisibility.FreeVisibilityTable();

	for (i = 0; i < MAX_PLAYERS; i++)
	{
		this->m_Bots[i].FreeGlobalMemory();
	}

	this->m_BotCvars.Destroy();
	this->m_BotUsers.Destroy();
	this->m_Mods.DestroyInfo();
	this->m_NetAllMessages.Destroy();
	this->m_NetEntityMessages.Destroy();
	this->m_Strings.FreeStrings();
	this->m_WeaponPresets.Destroy();

	this->m_BotChat.m_Greetings[0].Clear();
	this->m_BotChat.m_Greetings[1].Clear();
	this->m_BotChat.m_Greetings[2].Clear();
	this->m_BotChat.m_Help.Clear();
	this->m_BotChat.m_Idle.Clear();
	this->m_BotChat.m_Killed[0].Clear();
	this->m_BotChat.m_Killed[1].Clear();
	this->m_BotChat.m_Killed[2].Clear();
	this->m_BotChat.m_Kills[0].Clear();
	this->m_BotChat.m_Kills[1].Clear();
	this->m_BotChat.m_Kills[2].Clear();
	this->m_BotChat.m_Laugh[0].Clear();
	this->m_BotChat.m_Laugh[1].Clear();
	this->m_BotChat.m_Laugh[2].Clear();
	this->m_BotChat.m_Thanks[0].Clear();
	this->m_BotChat.m_Thanks[1].Clear();
	this->m_BotChat.m_Thanks[2].Clear();
	this->m_BotChat.m_LeaveGame[0].Clear();
	this->m_BotChat.m_LeaveGame[1].Clear();
	this->m_BotChat.m_LeaveGame[2].Clear();

	this->m_BotUsers.Destroy();

	this->m_NetAllMessages.Destroy();
	this->m_NetEntityMessages.Destroy();

	this->m_WeaponPresets.Destroy();
	this->m_uaBotModels.Clear();

	this->m_Clients.FreeGlobalMemory();
	this->m_Strings.FreeStrings();

	this->m_enemyCostGAsForTeam[0].freeLocalMemory();
	this->m_enemyCostGAsForTeam[1].freeLocalMemory();
	this->m_enemyCostGAsForTeam[2].freeLocalMemory();
	this->m_enemyCostGAsForTeam[3].freeLocalMemory();
	this->m_TSWeaponChoices.freeLocalMemory();
	this->m_pCombatGA[0].freeLocalMemory();
	this->m_pCombatGA[1].freeLocalMemory();

	std::memset(this, 0, sizeof(CBotGlobals));
}

void CBotGlobals::SetupBotChat()
{
	char filename[512];

	UTIL_BuildFileName(filename, BOT_CHAT_FILE, nullptr);

	std::FILE* fp = std::fopen(filename, "r");

	if (fp == nullptr)
	{
		BotMessage(nullptr, 0, "Warning : Could not find bot chat file! (%s)", filename);
		return;
	}

	char buffer[256];

	dataUnconstArray<char*>* chatStack = nullptr;

	m_BotChat.m_Thanks[2].Init();
	m_BotChat.m_Thanks[1].Init();
	m_BotChat.m_Thanks[0].Init();

	m_BotChat.m_Greetings[2].Init();
	m_BotChat.m_Greetings[1].Init();
	m_BotChat.m_Greetings[0].Init();

	m_BotChat.m_Kills[2].Init();
	m_BotChat.m_Kills[1].Init();
	m_BotChat.m_Kills[0].Init();

	m_BotChat.m_Killed[2].Init();
	m_BotChat.m_Killed[1].Init();
	m_BotChat.m_Killed[0].Init();

	m_BotChat.m_Laugh[2].Init();
	m_BotChat.m_Laugh[1].Init();
	m_BotChat.m_Laugh[0].Init();

	m_BotChat.m_LeaveGame[0].Init();
	m_BotChat.m_LeaveGame[1].Init();
	m_BotChat.m_LeaveGame[2].Init();

	m_BotChat.m_Idle.Init();

	m_BotChat.m_Help.Init();

	while (std::fgets(buffer, 255, fp) != nullptr)
	{
		if (buffer[0] == '#')
			continue;

		size_t iLength = std::strlen(buffer);

		if (iLength > 0 && buffer[iLength - 1] == '\n')
		{
			buffer[--iLength] = 0;
		}

		if (iLength <= 0)
			continue;

		if (buffer[0] == '[')
		{
			if (FStrEq(buffer, "[thanks-friendly]"))
				chatStack = &m_BotChat.m_Thanks[2];
			else if (FStrEq(buffer, "[thanks-neutral]"))
				chatStack = &m_BotChat.m_Thanks[1];
			else if (FStrEq(buffer, "[thanks-unfriendly]"))
				chatStack = &m_BotChat.m_Thanks[0];
			else if (FStrEq(buffer, "[greetings-friendly]"))
				chatStack = &m_BotChat.m_Greetings[2];
			else if (FStrEq(buffer, "[greetings-neutral]"))
				chatStack = &m_BotChat.m_Greetings[1];
			else if (FStrEq(buffer, "[greetings-unfriendly]"))
				chatStack = &m_BotChat.m_Greetings[0];
			else if (FStrEq(buffer, "[kills-friendly]"))
				chatStack = &m_BotChat.m_Kills[2];
			else if (FStrEq(buffer, "[kills-neutral]"))
				chatStack = &m_BotChat.m_Kills[1];
			else if (FStrEq(buffer, "[kills-unfriendly]"))
				chatStack = &m_BotChat.m_Kills[0];
			else if (FStrEq(buffer, "[killed-friendly]"))
				chatStack = &m_BotChat.m_Killed[2];
			else if (FStrEq(buffer, "[killed-neutral]"))
				chatStack = &m_BotChat.m_Killed[1];
			else if (FStrEq(buffer, "[killed-unfriendly]"))
				chatStack = &m_BotChat.m_Killed[0];
			else if (FStrEq(buffer, "[laugh-friendly]"))
				chatStack = &m_BotChat.m_Laugh[2];
			else if (FStrEq(buffer, "[laugh-neutral]"))
				chatStack = &m_BotChat.m_Laugh[1];
			else if (FStrEq(buffer, "[laugh-unfriendly]"))
				chatStack = &m_BotChat.m_Laugh[0];
			else if (FStrEq(buffer, "[leave-friendly]"))
				chatStack = &m_BotChat.m_LeaveGame[2];
			else if (FStrEq(buffer, "[leave-neutral]"))
				chatStack = &m_BotChat.m_LeaveGame[1];
			else if (FStrEq(buffer, "[leave-unfriendly]"))
				chatStack = &m_BotChat.m_LeaveGame[0];
			else if (FStrEq(buffer, "[idle]"))
				chatStack = &m_BotChat.m_Idle;
			else if (FStrEq(buffer, "[help]"))
				chatStack = &m_BotChat.m_Help;
		}
		else if (chatStack != nullptr)
		{
			chatStack->Add(m_Strings.GetString(buffer));
		}
	}

	std::fclose(fp);
}