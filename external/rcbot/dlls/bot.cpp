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
#include "h_export_meta.h"
#include "meta_api.h"
#endif
#include "cbase.h"
#include "bot_const.h"
#include "bot.h"
bool RcrServant(edict_t* pEdict);
#include "bot_ns.h"
#include "waypoint.h"
#include "navbot.h"
#include "fight.h"
#include "attack.h"
#include "bot_weapons.h"
#include "perceptron.h"
#include "bot_visibles.h"
#include "actionutility.h"
#include "rc_compress.h"

#include "usercmd.h"

#include <sys/types.h>
#include <sys/stat.h>

#include <algorithm>
#include <ctime>


extern DLL_FUNCTIONS gFunctionTable;

extern CWaypointLocations WaypointLocations;

extern CBotGlobals gBotGlobals;

extern cvar_t bot_eagle_laser_cvar;

extern WAYPOINTS waypoints;

extern bot_research_t g_Researched[2][NUM_RESEARCH_OPTIONS];

void safefree(void** p)
{
	if (!p)
		return;
	if (!*p)
		return;
	std::free(*p);

	*p = nullptr;
}


void CBot::SetEdict(edict_t* pSetEdict)
{
	if (pSetEdict == nullptr)
	{
		m_pEdict = nullptr;
		pev = nullptr;

		m_iRespawnState = RESPAWN_NEED_TO_RESPAWN;
	}
	else
	{
		m_pEdict = pSetEdict;
		pev = &m_pEdict->v;
		pev->flags |= FL_FAKECLIENT;
	}
}

void CBot::BotCommand()
{






















	pev->impulse = 0;
	pev->button = 0;

	m_CurrentTask = m_Tasks.CurrentTask();

	if (m_fHoldAttackTime > gpGlobals->time)
		PrimaryAttack();

	if (m_CurrentTask)
	{
		int iScheduleId;
		switch (m_CurrentTask->Task())
		{
		case BOT_COMMAND_TASK_MOVE_TO_VECTOR:
		{
			Vector vMoveTo = m_CurrentTask->TaskVector();

			SET_ORIGIN(m_pEdict, vMoveTo);


			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_COMMAND_TASK_SELECT_POINT:
		{
			PrimaryAttack();

			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_COMMAND_TASK_SELECT_AREA:
		{
			const float fRange = m_CurrentTask->TaskFloat();

			Vector vOrigin = m_CurrentTask->TaskVector();
			vOrigin.z = pev->origin.z;

			Vector vMinOrigin = vOrigin;
			vMinOrigin.x -= fRange;
			vMinOrigin.y -= fRange;

			Vector vMaxOrigin = vOrigin;
			vMaxOrigin.x += fRange;
			vMaxOrigin.y += fRange;

			iScheduleId = m_CurrentTask->GetScheduleId();

			m_Tasks.FinishedCurrentTask();

			m_fHoldAttackTime = gpGlobals->time + 1.0f;

			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, vMinOrigin));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_SELECT_POINT, iScheduleId));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, vMaxOrigin));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_SELECT_POINT, iScheduleId));
		}
		break;
		case BOT_COMMAND_TASK_BUILD_OBJECT:
		{
			Impulse(m_CurrentTask->TaskInt());

			iScheduleId = m_CurrentTask->GetScheduleId();

			m_Tasks.FinishedCurrentTask();

			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_MOVE_TO_VECTOR, iScheduleId, nullptr, 0, 0, m_CurrentTask->TaskVector()));
			AddPriorityTask(CBotTask(BOT_COMMAND_TASK_ISSUE_COMMAND, iScheduleId, nullptr, 0, 0, m_CurrentTask->TaskVector()));
		}
		break;
		case BOT_COMMAND_TASK_ISSUE_COMMAND:
		{
			SecondaryAttack();

			m_Tasks.FinishedCurrentTask();
		}
		break;
		case BOT_TASK_WAIT:
		{
			pev->button = 0;
			pev->impulse = 0;
			m_Tasks.FinishedCurrentTask();
		}
		break;
		default:
			break;
		}
	}
	else
	{
		static CStructures pBases;

		if (m_bCommInit)
		{
			pBases.FreeLocalMemory();

			m_bCommInit = false;
		}
		else
		{
			int iUnderAttackPriority;


			pBases.Tick(&iUnderAttackPriority);
		}


	}
}

bool CBot::FacingIdeal() const
{
	return std::fabs(UTIL_AngleDiff(pev->ideal_yaw, pev->v_angle.y)) < 2.0f &&
		std::fabs(UTIL_AngleDiff(pev->idealpitch, pev->v_angle.x)) < 2.0f;
}

void CBot::ProcessLaserToggle()
{
	if (!m_bNeedToToggleLaser || m_fToggleLaserTime >= gpGlobals->time)
		return;

	if (!m_pCurrentWeapon ||
		m_pCurrentWeapon->GetID() != static_cast<int>(GearboxWeapon::EAGLE))
	{
		m_bNeedToToggleLaser = false;
		m_fLaserPressTime = 0.0f;
		return;
	}

	if (m_fLaserPressTime > 0.0f && m_fLastCallRunPlayerMove >= m_fLaserPressTime)
	{
		m_bNeedToToggleLaser = false;
		m_fLaserPressTime = 0.0f;
		return;
	}

	pev->button |= IN_ATTACK2;

	if (m_fLaserPressTime <= 0.0f)
		m_fLaserPressTime = gpGlobals->time;
}

void CBot::UseWeaponLaser()
{
	if (bot_eagle_laser_cvar.value <= 0.0f)
		return;

	m_bNeedToToggleLaser = true;
	m_fToggleLaserTime = gpGlobals->time + 1.0f;
}

float BotFunc_DistanceBetweenEdicts(const edict_t* pEdict1, const edict_t* pEdict2)
{
	if (pEdict1 == nullptr || pEdict2 == nullptr)
	{
		return -1.0f;
	}
	return (pEdict1->v.origin - pEdict2->v.origin).Length();
}

bool CBot::IsInVisibleList(edict_t* pEntity) const
{
	return m_pVisibles->isVisible(ENTINDEX(pEntity));
}

void CBot::BotEvent_Leaving()
{
	BotChat(BOT_CHAT_LEAVEGAME, nullptr, true);
}

void CBot::BotEvent_TaskFail() const
{
	if (m_CurrentTask && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_THINK_LEVEL))
	{
		DebugMessage(BOT_DEBUG_THINK_LEVEL, gBotGlobals.m_pListenServerEdict, 0,
			R"(%s failed task "%s" part of schedule "%s")", m_szBotName,
			m_CurrentTask->getTaskDescription(), m_CurrentTask->getScheduleDescription());
	}
}

void CBot::BotEvent_TaskComplete() const
{
	if (m_CurrentTask && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_THINK_LEVEL))
	{
		DebugMessage(BOT_DEBUG_THINK_LEVEL, gBotGlobals.m_pListenServerEdict, 0,
			R"(%s finished task "%s" part of schedule "%s")", m_szBotName,
			m_CurrentTask->getTaskDescription(), m_CurrentTask->getScheduleDescription());
	}
}

void CBot::BotEvent_HearTeammateDie(edict_t* pInfo)
{
	if (!m_pEnemy)
		AddPriorityTask(CBotTask(BOT_TASK_FACE_EDICT, 0, pInfo, 0, 1.0f));
}

void CBot::BotEvent_SeeTeammateDie(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);

	if (IsInVisibleList(pExtInfo))
	{
		if (IsEnemy(pExtInfo))
		{
			m_pEnemy = pExtInfo;
			AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), pExtInfo));
		}
		else
		{
			if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
			{
				const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

				if (BotFunc_DecreaseRep(iRep))
				{
					m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
				}
			}
		}
	}
	else
	{
		RememberPosition(EntityOrigin(pExtInfo), pExtInfo, BOT_REMEMBER_LOST_ENEMY);
	}
}

void CBot::BotEvent_KillSelf()
{
	if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
	{
		if (m_Profile.m_Rep.AverageRepOnServer() >= BOT_MID_REP)
		{
			BotChat(BOT_CHAT_LAUGH);
			havingFun();
		}
		else
		{
			BotChat(BOT_CHAT_KILLED);
			gettingBored();
		}
	}
}

void CBot::BotEvent_SeePlayerDie(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);

	if (!pClient || !pExtClient)
		return;

	const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

	if (m_Profile.m_Rep.GetClientRep(pClient) < BOT_MID_REP)
	{
		if (BotFunc_IncreaseRep(iRep, BotFunc_DistanceBetweenEdicts(pInfo, pExtInfo), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.IncreaseRep(pExtClient->GetPlayerRepId());
			BotChat(BOT_CHAT_LAUGH, pInfo);
			havingFun();
		}
	}
	else if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
	{
		if (BotFunc_DecreaseRep(iRep, BotFunc_DistanceBetweenEdicts(pInfo, pExtInfo), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
			BotChat(BOT_CHAT_LAUGH, pInfo);
			havingFun();
		}
	}
}

void CBot::BotEvent_SeeEnemyKill(edict_t* pInfo, edict_t* pExtInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);
	const CClient* pExtClient = gBotGlobals.m_Clients.GetClientByEdict(pExtInfo);


	if (IsEnemy(pInfo))
	{
		m_pEnemy = pInfo;
		AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), pInfo));
	}

	if (!pClient || !pExtClient)
		return;

	const int iRep = m_Profile.m_Rep.GetClientRep(pExtClient);

	if (m_Profile.m_Rep.GetClientRep(pClient) > BOT_MID_REP)
	{
		if (BotFunc_DecreaseRep(iRep))
		{
			m_Profile.m_Rep.DecreaseRep(pExtClient->GetPlayerRepId());
			gettingBored();
		}
	}
}

void CBot::BotEvent_Kill(edict_t* pInfo)
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pInfo);

	m_pKilledEdict = pInfo;

	if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
	{
		BotChat(BOT_CHAT_KILLS, pInfo);

		havingFun();
	}
	else
	{
		if (m_fNextUseSayMessage < gpGlobals->time)
		{
			m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(10, 20);

			switch (gBotGlobals.m_iCurrentMod)
			{
			case MOD_BUMPERCARS:
				pev->impulse = 108;
				break;
			case MOD_NS:
				if (IsAlien())
					pev->impulse = SAYING_1;
				else if (IsMarine())
					pev->impulse = SAYING_3;
				break;
			}
		}
	}

	if (m_pKilledEdict && pClient && m_Profile.m_Rep.GetClientRep(pClient) < BOT_MID_REP)
	{
		const int iRep = m_Profile.m_Rep.GetClientRep(pClient);

		if (BotFunc_IncreaseRep(iRep, DistanceFromEdict(m_pKilledEdict), static_cast<float>(m_Profile.m_iSkill)))
		{
			m_Profile.m_Rep.IncreaseRep(pClient->GetPlayerRepId());
		}
	}
}

void CBot::BotEvent_Died(edict_t* pInfo)
{
	m_pKillerEdict = pInfo;
	gettingBored();

	if (gBotGlobals.IsNS() && IsGorge())
	{
		if (m_iCurrentWaypointIndex != -1 && m_iPrevWaypointIndex != -1)
		{
			PATH* pPath = BotNavigate_FindPathFromTo(m_iPrevWaypointIndex, m_iCurrentWaypointIndex, GetTeam());

			if (pPath)
				m_stFailedPaths.AddFailedPath(pPath);
		}
	}

	if (gBotGlobals.IsMod(MOD_GEARBOX))
	{
		if (m_bHasFlag && m_pFlag)
		{
			RememberPosition(m_pFlag->v.origin, nullptr);
			m_seenFlagPos.SetVector(m_pFlag->v.origin);
		}
	}

	if (m_pKillerEdict)
	{
		if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
			BotChat(BOT_CHAT_KILLED, pInfo);

		const CClient* pKillerClient = gBotGlobals.m_Clients.GetClientByEdict(m_pKillerEdict);

		if (pKillerClient)
		{
			if (m_pKillerEdict->v.team != 0 && m_pKillerEdict->v.team == pev->team)
			{
				m_Profile.m_Rep.DecreaseRep(pKillerClient->GetPlayerRepId());
			}
			else
			{
				if (m_pKillerEdict != m_pEdict)
				{
					const int iRep = m_Profile.m_Rep.GetClientRep(pKillerClient);
					if (BotFunc_DecreaseRep(iRep, DistanceFromEdict(m_pKillerEdict), static_cast<float>(m_Profile.m_iSkill)))
					{
						m_Profile.m_Rep.DecreaseRep(pKillerClient->GetPlayerRepId());
					}
				}
			}
		}
	}
}

void CBot::BotEvent(const eBotEvent iEvent, edict_t* pInfo, edict_t* pExtInfo, float* pFloatInfo)
{
	switch (iEvent)
	{
	case BOT_EVENT_LEAVING:
		BotEvent_Leaving();
		break;
	case BOT_EVENT_FAIL_TASK:
		BotEvent_TaskFail();
		break;
	case BOT_EVENT_COMPLETE_TASK:
		BotEvent_TaskComplete();
		break;
	case BOT_EVENT_HEAR_TEAMMATE_DIE:
		BotEvent_HearTeammateDie(pInfo);
		break;
	case BOT_EVENT_SEE_TEAMMATE_DIE:
		BotEvent_SeeTeammateDie(pInfo, pExtInfo);
		break;
	case BOT_EVENT_KILL_SELF:
		BotEvent_KillSelf();
		break;
	case BOT_EVENT_SEE_PLAYER_DIE:
	case BOT_EVENT_SEE_ENEMY_DIE:
		BotEvent_SeePlayerDie(pInfo, pExtInfo);
		break;
	case BOT_EVENT_SEE_TEAMMATE_KILL:
		break;
	case BOT_EVENT_SEE_ENEMY_KILL:
		BotEvent_SeeEnemyKill(pInfo, pExtInfo);
		break;
	case BOT_EVENT_KILL:
		BotEvent_Kill(pInfo);
		break;
	case BOT_EVENT_DIED:
		BotEvent_Died(pInfo);
		break;
	case BOT_EVENT_HURT:
		m_pHurtEdict = pInfo;

		if (pFloatInfo != nullptr)
		{
			m_vHurtOrigin = Vector(pFloatInfo[0], pFloatInfo[1], pFloatInfo[2]);
			m_fHurtTime = gpGlobals->time;

			if (m_pEnemy == nullptr &&
				(m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT ||
				 m_CurrentLookTask == BOT_LOOK_TASK_LOOK_AROUND ||
				 m_CurrentLookTask == BOT_LOOK_TASK_NONE))
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_HURT_ORIGIN;
		}
		break;
	default:
		break;
	}
}

bool BotFunc_IncreaseRep(const int iRep, const float fInfo, const float fSkill)
{
	if (iRep == -1)
		return false;

	return !BotFunc_DecreaseRep(iRep, fInfo, fSkill);
}

bool BotFunc_DecreaseRep(const int iRep, float fInfo, const float fSkill)
{
	if (iRep == -1)
		return false;

	if (fInfo >= 0)
	{
		const float iSkill = fSkill / MAX_BOT_SKILL;

		fInfo /= 800.0f;

		fInfo = std::min(fInfo, 1.0f);

		if (fInfo >= iSkill)
			return RANDOM_LONG(0, 100) >= iRep * 10;
	}
	else
		return RANDOM_LONG(0, 100) >= iRep * 10;

	return false;
}

void CBot::EnemyDown(edict_t* pEnemy)
{

	m_vRememberedPositions.removePosition(pEnemy);
}

void CBot::EnemyFound(edict_t* pEnemy)
{
	UpdateCondition(BOT_CONDITION_SEE_ENEMY);

	m_fStrafeSpeed = 1;
	m_fStrafeTime = RANDOM_FLOAT(2.0f, 6.0f);

	m_pEnemy = pEnemy;

	if (pEnemy == nullptr)
		return;

	m_fFirstSeeEnemyTime = gpGlobals->time;











	if (IsSquadLeader())
	{
		m_stSquad->ChangeFormation(SQUAD_FORM_WEDGE);
		m_stSquad->SetCombatType(COMBAT_COMBAT);
	}

	RememberPosition(EntityOrigin(pEnemy), pEnemy, BOT_REMEMBER_1ST_SEE_ENEMY);

	m_fInvestigateSoundTime = gpGlobals->time + 2.0f;


	if (!gBotGlobals.m_BotCam.BotHasEnemy())
	{
		gBotGlobals.m_BotCam.SetCurrentBot(this);
	}












	if (m_fNextUseSayMessage > gpGlobals->time)
		return;

	m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(4.0f, 8.0f);

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_BUMPERCARS:
		Impulse(109);
		break;
	case MOD_NS:
		if (IsMarine() && EntityIsAlien(pEnemy))
			Impulse(SAYING_7);
		else if (IsAlien() && EntityIsMarine(pEnemy))
			Impulse(SAYING_4);
		break;
	case MOD_TS:
		FakeClientCommand(m_pEdict, "usepowerup");

		if (m_pCurrentWeapon && m_pCurrentWeapon->GetID() != static_cast<int>(TSWeapon::KungFu) && DistanceFrom(pEnemy->v.origin) > 200 && RANDOM_LONG(0, 100) < m_Profile.m_iSkill)
		{
			pev->button |= IN_ALT1;
		}

		break;
	}
}

bool CBot::HasSeenEnemy(const edict_t* pEnemy) const
{
	return m_pLastEnemy == pEnemy;
}

void CBot::ReplyToMessage(char* szMessage, edict_t* pSender, const int iTeamOnly)
{
	char m_TempMessage[BOT_CHAT_MESSAGE_LENGTH];

	if (m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
	{
		return;
	}

	m_TempMessage[0] = 0;

	BotChatReply(this, szMessage, pSender, m_TempMessage);

	if (m_TempMessage[0])
	{
		std::strncpy(m_szChatString, m_TempMessage, sizeof(m_szChatString) - 1);
		m_szChatString[sizeof(m_szChatString) - 1] = '\0';

		AddPriorityTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, pSender, iTeamOnly));
	}
}

CLearnedHeader::CLearnedHeader(const int iId)
{
	std::strncpy(this->szBotVersion, BOT_VER, 31);
	szBotVersion[31] = 0;

	iDataVersion = LEARNED_FILE_VER;
	iProfileId = iId;
}

bool CLearnedHeader::operator == (const CLearnedHeader& other) const
{
	return !std::strcmp(szBotVersion, other.szBotVersion) &&
		iProfileId == other.iProfileId &&
		iDataVersion == other.iDataVersion;
}

void CBot::loadLearnedData() const
{
	char tmp_filename[64];
	char filename[256];

	snprintf(tmp_filename, sizeof(tmp_filename), "%d.rld", m_Profile.m_iProfileId);

	UTIL_BuildFileName(filename, BOT_PROFILES_FOLDER, tmp_filename);

	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}
	};

	if (RCZ_IsCompressedFile(filename))
	{
		unsigned char* pDecompressed = nullptr;
		uint32_t decompSize = 0;

		if (!RCZ_DecompressFileToMemory(filename, &pDecompressed, &decompSize))
			return;

		const std::unique_ptr<std::FILE, decltype(fileDeleter)> tmpfp(std::tmpfile(), fileDeleter);
		if (!tmpfp)
		{
			std::free(pDecompressed);
			return;
		}

		std::fwrite(pDecompressed, 1, decompSize, tmpfp.get());
		std::fseek(tmpfp.get(), 0, SEEK_SET);
		std::free(pDecompressed);

		CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);
		const CLearnedHeader checkheader = CLearnedHeader(m_Profile.m_iProfileId);

		std::fread(&header, sizeof(CLearnedHeader), 1, tmpfp.get());

		if (checkheader != header) {
			BotMessage(nullptr, 0, "Bots learned data for %s (profile %d) header mismatch", tmp_filename, m_Profile.m_iProfileId);
			return;
		}

		if (std::feof(tmpfp.get()))
			return;

		if (m_GASurvival != nullptr)
			m_GASurvival->load(tmpfp.get(), 16);
		if (dec_attackElectrified != nullptr)
			dec_attackElectrified->load(tmpfp.get());
		if (dec_flapWings != nullptr)
			dec_flapWings->load(tmpfp.get());
		if (dec_runForCover != nullptr)
			dec_runForCover->load(tmpfp.get());
		if (dec_faceHurtOrigin != nullptr)
			dec_faceHurtOrigin->load(tmpfp.get());
		if (dec_jump != nullptr)
			dec_jump->load(tmpfp.get());
		if (dec_duck != nullptr)
			dec_duck->load(tmpfp.get());
		if (dec_strafe != nullptr)
			dec_strafe->load(tmpfp.get());
		if (m_pPersonalGAVals != nullptr)
			m_pPersonalGAVals->load(tmpfp.get(), 22);
		if (m_personalGA != nullptr)
			m_personalGA->load(tmpfp.get(), 22);
		if (m_pFlyGA != nullptr)
			m_pFlyGA->load(tmpfp.get(), 6);
		if (m_pFlyGAVals != nullptr)
			m_pFlyGAVals->load(tmpfp.get(), 6);
		if (dec_followEnemy != nullptr)
			dec_followEnemy->load(tmpfp.get());
		if (m_pTSWeaponSelect != nullptr)
			m_pTSWeaponSelect->load(tmpfp.get(), 8 );
		if (dec_stunt != nullptr)
			dec_stunt->load(tmpfp.get());
		if (m_pCombatBits != nullptr)
			m_pCombatBits->load(tmpfp.get(), 1);
		return;
	}

	const std::unique_ptr<std::FILE, decltype(fileDeleter)> bfp(std::fopen(filename, "rb"), fileDeleter);
	if (!bfp) {
		return;
	}

	CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);
	const CLearnedHeader checkheader = CLearnedHeader(m_Profile.m_iProfileId);

	std::fread(&header, sizeof(CLearnedHeader), 1, bfp.get());

	if (checkheader != header) {
		BotMessage(nullptr, 0, "Bots learned data for %s (profile %d) header mismatch", tmp_filename, m_Profile.m_iProfileId);

		return;
	}

	if (std::feof(bfp.get())) {
		return;
	}

	if (m_GASurvival != nullptr)
		m_GASurvival->load(bfp.get(), 16);
	if (dec_attackElectrified != nullptr)
		dec_attackElectrified->load(bfp.get());
	if (dec_flapWings != nullptr)
		dec_flapWings->load(bfp.get());
	if (dec_runForCover != nullptr)
		dec_runForCover->load(bfp.get());
	if (dec_faceHurtOrigin != nullptr)
		dec_faceHurtOrigin->load(bfp.get());
	if (dec_jump != nullptr)
		dec_jump->load(bfp.get());
	if (dec_duck != nullptr)
		dec_duck->load(bfp.get());
	if (dec_strafe != nullptr)
		dec_strafe->load(bfp.get());
	if (m_pPersonalGAVals != nullptr)
		m_pPersonalGAVals->load(bfp.get(), 22);
	if (m_personalGA != nullptr)
		m_personalGA->load(bfp.get(), 22);
	if (m_pFlyGA != nullptr)
		m_pFlyGA->load(bfp.get(), 6);
	if (m_pFlyGAVals != nullptr)
		m_pFlyGAVals->load(bfp.get(), 6);
	if (dec_followEnemy != nullptr)
		dec_followEnemy->load(bfp.get());
	if (m_pTSWeaponSelect != nullptr)
		m_pTSWeaponSelect->load(bfp.get(), 8 );
	if (dec_stunt != nullptr)
		dec_stunt->load(bfp.get());
	if (m_pCombatBits != nullptr)
		m_pCombatBits->load(bfp.get(), 1);
}

void CBot::saveLearnedData() const
{
	char tmp_filename[64];
	char filename[256];

	snprintf(tmp_filename, sizeof(tmp_filename), "%d.rld", m_Profile.m_iProfileId);

	UTIL_BuildFileName(filename, BOT_PROFILES_FOLDER, tmp_filename);

	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}

	};

	const std::unique_ptr<std::FILE, decltype(fileDeleter)> tmpfp(std::tmpfile(), fileDeleter);
	if (!tmpfp) {
		return;
	}

	const CLearnedHeader header = CLearnedHeader(m_Profile.m_iProfileId);

	std::fwrite(&header, sizeof(CLearnedHeader), 1, tmpfp.get());

	if (m_GASurvival != nullptr)
		m_GASurvival->save(tmpfp.get());
	if (dec_attackElectrified != nullptr)
		dec_attackElectrified->save(tmpfp.get());
	if (dec_flapWings != nullptr)
		dec_flapWings->save(tmpfp.get());
	if (dec_runForCover != nullptr)
		dec_runForCover->save(tmpfp.get());
	if (dec_faceHurtOrigin != nullptr)
		dec_faceHurtOrigin->save(tmpfp.get());
	if (dec_jump != nullptr)
		dec_jump->save(tmpfp.get());
	if (dec_duck != nullptr)
		dec_duck->save(tmpfp.get());
	if (dec_strafe != nullptr)
		dec_strafe->save(tmpfp.get());
	if (m_pPersonalGAVals != nullptr)
		m_pPersonalGAVals->save(tmpfp.get());
	if (m_personalGA != nullptr)
		m_personalGA->save(tmpfp.get());
	if (m_pFlyGA != nullptr)
		m_pFlyGA->save(tmpfp.get());
	if (m_pFlyGAVals != nullptr)
		m_pFlyGAVals->save(tmpfp.get());
	if (dec_followEnemy != nullptr)
		dec_followEnemy->save(tmpfp.get());
	if (m_pTSWeaponSelect != nullptr)
		m_pTSWeaponSelect->save(tmpfp.get());
	if (dec_stunt != nullptr)
		dec_stunt->save(tmpfp.get());
	if (m_pCombatBits != nullptr)
		m_pCombatBits->save(tmpfp.get());

	const long dataSize = std::ftell(tmpfp.get());
	if (dataSize <= 0)
		return;

	std::fseek(tmpfp.get(), 0, SEEK_SET);

	unsigned char* pData = static_cast<unsigned char*>(std::malloc(static_cast<size_t>(dataSize)));
	if (!pData)
		return;

	if (std::fread(pData, 1, static_cast<size_t>(dataSize), tmpfp.get()) != static_cast<size_t>(dataSize))
	{
		std::free(pData);
		return;
	}

	if (!RCZ_CompressToFile(filename, pData, static_cast<uint32_t>(dataSize)))
	{
		const std::unique_ptr<std::FILE, decltype(fileDeleter)> bfp(std::fopen(filename, "wb"), fileDeleter);
		if (bfp)
			std::fwrite(pData, 1, static_cast<size_t>(dataSize), bfp.get());
	}

	std::free(pData);
}

void CBot::FreeLocalMemory()
{



















	if (m_GASurvival != nullptr)
	{
		m_GASurvival->freeMemory();
		delete m_GASurvival;
		m_GASurvival = nullptr;
	}

	if (m_pCombatBits)
	{
		delete m_pCombatBits;
		m_pCombatBits = nullptr;
	}

	if (m_pVisibles != nullptr)
	{
		m_pVisibles->freeMemory();
		delete m_pVisibles;
		m_pVisibles = nullptr;
	}

	if (dec_attackElectrified != nullptr)
	{
		delete dec_attackElectrified;
		dec_attackElectrified = nullptr;
	}
	if (dec_flapWings != nullptr)
	{
		delete dec_flapWings;
		dec_flapWings = nullptr;
	}
	if (dec_runForCover != nullptr)
	{
		delete dec_runForCover;
		dec_runForCover = nullptr;
	}
	if (dec_faceHurtOrigin != nullptr)
	{
		delete dec_faceHurtOrigin;
		dec_faceHurtOrigin = nullptr;
	}
	if (dec_jump != nullptr)
	{
		delete dec_jump;
		dec_jump = nullptr;
	}
	if (dec_duck != nullptr)
	{
		delete dec_duck;
		dec_duck = nullptr;
	}
	if (dec_strafe != nullptr)
	{
		delete dec_strafe;
		dec_strafe = nullptr;
	}

	if (m_pPersonalGAVals != nullptr)
	{
		delete m_pPersonalGAVals;
		m_pPersonalGAVals = nullptr;
	}

	if (m_personalGA != nullptr)
	{
		m_personalGA->freeGlobalMemory();
		delete m_personalGA;
		m_personalGA = nullptr;
	}

	if (m_pFlyGA != nullptr)
	{
		m_pFlyGA->freeGlobalMemory();
		delete m_pFlyGA;
		m_pFlyGA = nullptr;
	}

	if (m_pFlyGAVals != nullptr)
	{
		delete m_pFlyGAVals;
		m_pFlyGAVals = nullptr;
	}

	if (dec_followEnemy != nullptr)
	{
		delete dec_followEnemy;
		dec_followEnemy = nullptr;
	}

	if (m_pTSWeaponSelect != nullptr)
	{
		delete m_pTSWeaponSelect;
		m_pTSWeaponSelect = nullptr;
	}

	if (dec_stunt != nullptr)
	{
		delete dec_stunt;
		dec_stunt = nullptr;
	}






	m_stBotPaths.Destroy();
	m_stFailedPaths.ClearFailedPaths();

	m_Tasks.FlushTasks();

	m_Profile.m_Rep.Destroy();

	sOpenList.Clear();

	m_FailedGoals.Destroy();

	if (m_Profile.m_HAL)
	{
		FreeHALBrain(&m_Profile);

		std::free(m_Profile.m_HAL);

		m_Profile.m_HAL = nullptr;
	}
}

bool CBot::WantToLeaveGame() const
{






	const float fTimelimit = CVAR_GET_FLOAT("mp_timelimit");
	const float fBoredompercent = static_cast<float>(255 - static_cast<int>(m_iBoredom)) / 255;
	const float fLongGameTime = 1.0f - (fTimelimit * 60.0f - (gpGlobals->time - m_fJoinServerTime)) / (fTimelimit * 60.0f);

	return fBoredompercent * fLongGameTime > RANDOM_FLOAT(0.75f, 1.0f);
}

void CBot::Init()
{
	std::memset(this, 0, sizeof(CBot));

	m_iBoredom = 127;

	m_bCommInit = true;






	sOpenList.Clear();


	m_fCombatFitness = 0.0f;
	m_fTurnSpeed = gBotGlobals.m_fTurnSpeed;
	m_fMaxSpeed = 290.0f;

	m_iWaypointGoalIndex = -1;
	m_iCurrentWaypointIndex = -1;

	m_fPrevWaypointDist = 4096.0f;

	m_szBotName = nullptr;

	m_Profile.m_Rep.Init();

	m_Profile.m_iNumGames = 0;
	m_Profile.m_iFavMod = 1;
	m_Profile.m_iFavTeam = 5;
	m_Profile.m_szFavMap = nullptr;
	m_Profile.m_iSkill = DEF_BOT_SKILL;
	m_Profile.m_szSpray = nullptr;
	m_Profile.m_szBotName = BOT_DEFAULT_NAME;

	m_Profile.m_iProfileId = 0;


	m_Profile.m_GorgePercent = 50;
	m_Profile.m_LerkPercent = 50;
	m_Profile.m_FadePercent = 50;
	m_Profile.m_OnosPercent = 50;

	m_iTeam = TEAM_AUTOTEAM;

	m_fReactionTime = BOT_DEFAULT_REACTION_TIME;
	m_fThinkTime = BOT_DEFAULT_THINK_TIME;

	m_bIsUsed = false;

	m_iRespawnState = RESPAWN_NEED_TO_RESPAWN;

	m_CurrentTask = nullptr;

	m_bHasOrder = false;

	m_fSecDelTime = BOT_DEF_MSECDELTIME;

	m_FailedGoals.Destroy();

	m_pVisibles = nullptr;
	dec_flapWings = nullptr;
	m_GASurvival = nullptr;

	m_pCombatBits = nullptr;
	dec_runForCover = nullptr;
	dec_faceHurtOrigin = nullptr;
	dec_followEnemy = nullptr;
	dec_attackElectrified = nullptr;
	dec_jump = nullptr;
	dec_duck = nullptr;
	dec_stunt = nullptr;
	dec_strafe = nullptr;
	m_pPersonalGAVals = nullptr;
	m_personalGA = nullptr;
	m_pFlyGAVals = nullptr;
	m_pFlyGA = nullptr;
	m_pTSWeaponSelect = nullptr;

	SpawnInit(true);
}

void CBot::SeedFlyGAValues() const
{
	if (m_pFlyGAVals == nullptr)
		return;

	m_pFlyGAVals->clear();

	m_pFlyGAVals->add(RANDOM_FLOAT(0.0f, 0.2f));
	m_pFlyGAVals->add(RANDOM_FLOAT(0.0f, 0.2f));

	for (int i = 0; i < 4; i++)
		m_pFlyGAVals->add(0.3f - RANDOM_FLOAT(0, 6));
}

void CBot::SeedTSWeaponSelectValues() const
{
	if (m_pTSWeaponSelect == nullptr)
		return;

	m_pTSWeaponSelect->clear();

	for (int i = 0; i < 3; i++)
		m_pTSWeaponSelect->add(RANDOM_FLOAT(0, 1));

	for (int i = 0; i < 5; i++)
		m_pTSWeaponSelect->add(RANDOM_FLOAT(-1, 1));

}

void CBot::setupDataStructures()
{













	if (m_pVisibles == nullptr)
		m_pVisibles = new CBotVisibles();

	if (dec_flapWings == nullptr)
	{
		dec_flapWings = new CPerceptron(4);
	}

	if (m_GASurvival == nullptr)
	{
		m_GASurvival = new CBotGAValues();
	}

	if (!m_pCombatBits)
	{
		m_pCombatBits = new CIntGAValues(0);
	}


	if (dec_runForCover == nullptr)
	{
		dec_runForCover = new CPerceptron(3);
	}

	if (dec_faceHurtOrigin == nullptr)
	{
		dec_faceHurtOrigin = new CPerceptron(3);
	}

	if (dec_followEnemy == nullptr)
	{
		dec_followEnemy = new CPerceptron(3);
	}

	if (dec_attackElectrified == nullptr)
	{
		dec_attackElectrified = new CPerceptron(7);
	}

	if (dec_jump == nullptr)
	{
		dec_jump = new CPerceptron(4);
	}

	if (dec_duck == nullptr)
	{
		dec_duck = new CPerceptron(4);
	}

	if (dec_stunt == nullptr)
	{
		dec_stunt = new CPerceptron(5);
	}

	if (dec_strafe == nullptr)
	{
		dec_strafe = new CPerceptron(4);
	}

	if (m_pPersonalGAVals == nullptr)
	{
		m_pPersonalGAVals = new CBotGAValues();
	}
	if (m_personalGA == nullptr)
	{
		m_personalGA = new CGA(5);
	}

	if (m_pFlyGAVals == nullptr)
	{
		m_pFlyGAVals = new CBotGAValues();
	}

	SeedFlyGAValues();


	if (m_pFlyGA == nullptr)
	{
		m_pFlyGA = new CGA(6);
	}

	if (m_pTSWeaponSelect == nullptr)
	{
		m_pTSWeaponSelect = new CBotGAValues();
	}

	SeedTSWeaponSelectValues();







	loadLearnedData();
}

void CBot::SpawnInit(const bool bInit)
{
	m_bNeedToToggleLaser = false;
	m_fToggleLaserTime = 0.0f;
	m_fLaserPressTime = 0.0f;
	m_bHasLongJump = false;

	m_fLastPlaceDetpack = 0.0f;
	m_fNextShootButton = 0.0f;
	m_bNearestRememberPointVisible = false;
	m_bZoom = false;
	RemoveCondition(BOT_CONDITION_SELECTED_GUN);
	m_fPrevFlyHeight = 0.0f;
	m_pTank = nullptr;
	m_pElectricEnemy = nullptr;
	m_bUsedMelee = false;

	m_bPlacedPipes = false;
	m_fGrenadePrimeTime = 0.0f;
	m_iGrenadeHolding = 0;

	m_bAcceptHealth = false;

	m_fNextUseScientist = 0.0f;
	m_fNextUseBarney = 0.0f;

	m_fNextGetEnemyTime = 0.0f;

	m_vAvoidMoveTo = Vector(0, 0, 0);
	m_fAvoidTime = 0.0f;

	m_fUpgradeTime = 0.0f;

	m_fHoldAttackTime = 0.0f;
	m_iGear = 0;
	m_bNotFollowingWaypoint = false;
	m_fLastNoMove = 0.0f;
	m_iVisUpdateRevs = 0;
	m_fUpTime = 0.0f;
	m_fAttemptEvolveTime = 0.0f;
	m_fLookForBuildableTime = 0.0f;
	m_fNextBuildTime = 0.0f;
	m_fNextUseVGUI = 0.0f;
	m_bSaidInPosition = false;
	m_bSaidMoveOut = false;
	m_fNextClearFailedGoals = 0.0f;

	m_iSICarryType = SI_CARRY_NONE;
	m_iSIMaxArmor = 0;

	if (!bInit)
	{
		m_bHasAskedForOrder = false;
		m_fRespawnTime = 0.0f;
		CBotTask TypeMessageTask;

		if (!m_Tasks.NoTasksLeft())
			m_Tasks.GetTask(BOT_TASK_TYPE_MESSAGE, &TypeMessageTask);

		m_Tasks.FlushTasks();

		if (!HasCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES))
		{
			m_TSObjectives.Clear();





		}

		clearUsedTeleporters();

		m_fChatMessageTime = gpGlobals->time + RANDOM_FLOAT(10, 20);

		if (gBotGlobals.IsMod(MOD_BG) || gBotGlobals.IsMod(MOD_AHL))
		{
			if (pev && pev->maxspeed > m_fMaxSpeed)
				m_fMaxSpeed = pev->maxspeed;
		}
		else if (gBotGlobals.IsMod(MOD_SI))
		{
			const int iTeam = UTIL_GetTeam(m_pEdict);

			if (iTeam >= 0 && iTeam <= 1)
			{
				if (g_Researched[iTeam][RESEARCH_LEGS_2].researched ||
					g_Researched[iTeam][RESEARCH_LEGS_2].stolen)
					m_bHasLongJump = true;
			}
		}
		else if (gBotGlobals.IsNS())
		{
			if (m_OrderTask.Task() != BOT_TASK_NONE)
			{
				AddPriorityTask(m_OrderTask);
			}
		}

		if (TypeMessageTask.Task() != BOT_TASK_NONE)
			AddPriorityTask(TypeMessageTask);

		m_stBotPaths.Destroy();

		sOpenList.Clear();

		int team = GetTeam();

		if (team < 0 || team >= MAX_TEAMS)
			team = 0;

		if (m_personalGA->canPick())
		{
			IIndividual* ind = m_personalGA->pick();

			m_pPersonalGAVals->freeMemory();
			delete m_pPersonalGAVals;

			m_pPersonalGAVals = static_cast<CBotGAValues*>(ind);
			m_pPersonalGAVals->setFitness(0);
		}
		else
		{
			m_pPersonalGAVals->clear();

			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));

			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));

			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));

			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
			m_pPersonalGAVals->add(RANDOM_FLOAT(-1, 1));
		}

		dec_attackElectrified->setWeights(m_pPersonalGAVals, 15, 7);

		if (gBotGlobals.m_enemyCostGAsForTeam[team].canPick())
		{
			IIndividual* costs = gBotGlobals.m_enemyCostGAsForTeam[team].pick();

			m_GASurvival->freeMemory();
			delete m_GASurvival;

			m_GASurvival = static_cast<CBotGAValues*>(costs);
			m_GASurvival->setFitness(0);
		}
		else
		{
			m_GASurvival->clear();
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));

			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));

			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));

			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));
			m_GASurvival->add(RANDOM_FLOAT(-1, 1));






		}
	}

	m_iBotWeapons = 0;
	m_pCurrentWeapon = nullptr;

	m_fNextCheckCover = 0.0f;

	m_pLastEnemy = nullptr;


	m_iLastFailedWaypoint = -1;


	m_fListenToSoundTime = 0.0f;


	m_fLastCallRunPlayerMove = 0.0f;

	m_pPickupEntity = nullptr;

	m_fLastUpdateConditions = 0.0f;

	m_CurrentTask = nullptr;

	m_fLastThinkTime = 0.0f;


	m_fUpdateWaypointTime = 0.0f;

	m_bKill = false;
	m_bCanUseAmmoDispenser = true;

	m_fLastLookTime = 0.0f;

	m_bMoveToIsValid = false;


	m_iWaypointGoalIndex = -1;
	m_iCurrentWaypointIndex = -1;
	m_iPrevWaypointIndex = -1;
	m_iCurrentWaypointFlags = 0;
	m_fPrevWaypointDist = 4096.0f;
	m_fLastSeeWaypoint = 0.0f;

	m_fStuckTime = 0.0f;
	m_fMoveSpeed = 0.0f;
	m_fUpSpeed = 0.0f;
	m_fStrafeSpeed = 0.0f;

	m_fStrafeTime = 0.0f;

	m_fStartJumpTime = 0.0f;
	m_fEndJumpTime = 0.0f;
	m_fStartDuckTime = 0.0f;
	m_fEndDuckTime = 0.0f;

	m_fWallAtLeftTime = 0.0f;
	m_fWallAtRightTime = 0.0f;

	m_fUpdateVisiblesTime = 0.0f;






	m_pEnemy = nullptr;

	m_fFirstSeeEnemyTime = 0.0f;
	m_fGetAimVectorTime = 0.0f;

	m_pEnemyRep = nullptr;




	if (HasCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES))
		m_ibBotConditions = BOT_CONDITION_DONT_CLEAR_OBJECTIVES;
	else
		m_ibBotConditions = 0;

	m_fFindPathTime = 0.0f;

	m_pAvoidEntity = nullptr;

	m_bNeedToInit = false;


	m_vMoveToVector = Vector(0, 0, 0);

	m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
	m_fLastLookTime = 0.0f;

	m_pHurtEdict = nullptr;
	m_vHurtOrigin = Vector(0, 0, 0);
	m_fHurtTime = 0.0f;

	m_fGetAimVectorTime = 0.0f;

	m_fNextUseSayMessage = 0.0f;

	m_fIdealMoveSpeed = m_fMaxSpeed;
}

int CBot::GetTeam() const
{
	return UTIL_GetTeam(m_pEdict);
}





int CBot::SpeciesOnTeam(const int iSpecies) const
{
	return UTIL_SpeciesOnTeam(iSpecies, GetTeam());
}





void CBot::BotChat(eBotChatType iChatType, edict_t* pChatEdict, const bool bSayNow)
{
	const CClient* pClient = nullptr;
	int iTeamOnly = 0;

	if (!FBitSet(gBotGlobals.m_iConfigSettings, BOT_CONFIG_CHATTING))
		return;

	if (m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
		return;

	dataUnconstArray <char*>* pChatArray = nullptr;

	int iArrayNum = -1;

	if (pChatEdict)
	{
		if (pChatEdict->v.flags & FL_CLIENT)
		{
			pClient = gBotGlobals.m_Clients.GetClientByEdict(pChatEdict);
		}

		if (pClient == nullptr)
		{
			BugMessage(nullptr, "Caution : BotChat() Can't find pClient to talk to (Probably a bot fell/drowned/died from worldspawn)");
		}


		if (pClient == nullptr)
			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.AverageRepOnServer());
		else if (pChatEdict->v.flags & FL_CLIENT)
		{
			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
		}
	}

	switch (iChatType)
	{
	case BOT_CHAT_LEAVEGAME:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_LeaveGame[iArrayNum];
	}
	break;
	case BOT_CHAT_KILLS:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_Kills[iArrayNum];
	}
	break;
	case BOT_CHAT_KILLED:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_Killed[iArrayNum];
	}
	break;
	case BOT_CHAT_IDLE:
		pChatArray = &gBotGlobals.m_BotChat.m_Idle;
		break;
	case BOT_CHAT_THANKS:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_Thanks[iArrayNum];
	}
	break;
	case BOT_CHAT_GREETINGS:

	{
		const int iIndex = ENTINDEX(pChatEdict) - 1;

		if (iIndex < 0 || iIndex >= MAX_PLAYERS)
			return;

		if (!(m_iSaidGreetingsTo & 1u << iIndex))
		{
			m_iSaidGreetingsTo |= 1u << iIndex;

			iArrayNum = BotFunc_GetRepArrayNum(m_Profile.m_Rep.GetClientRep(pClient));
			pChatArray = &gBotGlobals.m_BotChat.m_Greetings[iArrayNum];
		}
		else
			return;
	}
	break;
	case BOT_CHAT_LAUGH:
	{
		pChatArray = &gBotGlobals.m_BotChat.m_Laugh[iArrayNum];
	}
	break;
	case BOT_CHAT_MAX:
		break;
	case BOT_CHAT_HELP:
		iTeamOnly = 1;
		pChatArray = &gBotGlobals.m_BotChat.m_Help;
		break;
	case BOT_CHAT_UNKNOWN:
		break;
	}

	if (pChatArray == nullptr)
		return;

	if (pChatArray->IsEmpty())
		return;

	assert(pChatArray->Size() > 0);

	const char* pChatStr = pChatArray->Random();

	if (pChatStr == nullptr)
		return;

	std::strncpy(m_szChatString, pChatStr, BOT_CHAT_MESSAGE_LENGTH - 1);
	m_szChatString[BOT_CHAT_MESSAGE_LENGTH - 1] = 0;

	if (std::strstr(m_szChatString, "%n"))
	{
		if (pChatEdict == nullptr)
			return;
		if (!(pChatEdict->v.flags & FL_CLIENT))
			return;
		char szName[80];

		RemoveNameTags(STRING(pChatEdict->v.netname), szName);

		if (!BotFunc_FillString(m_szChatString, "%n", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	if (std::strstr(m_szChatString, "%r"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 0)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%r", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	if (std::strstr(m_szChatString, "%g"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 1)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%g", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	if (std::strstr(m_szChatString, "%b"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, -1)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%b", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	if (std::strstr(m_szChatString, "%e"))
	{
		const char* szPlayerName;

		if ((szPlayerName = BotFunc_GetRandomPlayerName(this, 2)) == nullptr)
		{
			return;
		}

		char szName[80];

		RemoveNameTags(szPlayerName, szName);

		if (!BotFunc_FillString(m_szChatString, "%e", szName, BOT_CHAT_MESSAGE_LENGTH))
			return;
	}

	if (!BotFunc_FillString(m_szChatString, "%m", STRING(gpGlobals->mapname), BOT_CHAT_MESSAGE_LENGTH))
		return;

	if (m_szChatString[0])
	{







		if (bSayNow)
			AddPriorityTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, nullptr, iTeamOnly));
		else
			AddTask(CBotTask(BOT_TASK_TYPE_MESSAGE, 0, nullptr, iTeamOnly));
	}
}

bool CBot::BotCanUseBuiltStructure(const edict_t* structure) const
{
	if (!structure || FNullEnt(structure))
		return false;

	if (structure->v.owner != m_pEdict)
		return false;

	if (structure->v.health <= 0.0f)
		return false;

	return true;
}

const char* BotFunc_GetRandomPlayerName(CBot* pBot, const int iState)
{
	dataUnconstArray<const char*> arrayNames;

	const edict_t* pEdict = pBot->m_pEdict;

	CClient* pClient;

	int iGotRep;

	arrayNames.Init();

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (FNullEnt(pPlayer))
			continue;
		if (!*STRING(pPlayer->v.netname))
			continue;
		if (pPlayer == pEdict)
			continue;
		switch (iState)
		{
		case -1:
			pClient = gBotGlobals.m_Clients.GetClientByIndex(i - 1);

			if ((iGotRep = pBot->m_Profile.m_Rep.GetClientRep(pClient)) != -1)
			{
				if (iGotRep < 3)
					arrayNames.Add(STRING(pPlayer->v.netname));
			}
			break;
		case 0:
			arrayNames.Add(STRING(pPlayer->v.netname));
			break;
		case 1:
			pClient = gBotGlobals.m_Clients.GetClientByIndex(i - 1);

			if ((iGotRep = pBot->m_Profile.m_Rep.GetClientRep(pClient)) != -1)
			{
				if (iGotRep > 6)
					arrayNames.Add(STRING(pPlayer->v.netname));
			}
			break;
		case 2:
			if (pBot->IsEnemy(pPlayer))
				arrayNames.Add(STRING(pPlayer->v.netname));
			break;
		}
	}

	if (!arrayNames.IsEmpty())
	{
		assert(arrayNames.Size() > 0);

		const char* pName = arrayNames.Random();

		arrayNames.Clear();

		return pName;
	}

	return nullptr;
}

bool BotFunc_FillString(char* string, const char* fill_point, const char* fill_with, const size_t max_len)
{
	size_t len = std::strlen(string) + 1;


	if (fill_with == nullptr)
		return false;

	char* ptr = string;

	const size_t fill_point_length = std::strlen(fill_point);

	while ((ptr = std::strstr(ptr, fill_point)) != nullptr)
	{
		static char temp[1024];
		char* before = static_cast<char*>(std::malloc(sizeof(char) * len));
		char* after = static_cast<char*>(std::malloc(sizeof(char) * len));

		if (before == nullptr || after == nullptr) {
			if (before != nullptr) {
				std::free(before);
				before = nullptr;
			}
			if (after != nullptr) {
				std::free(after);
				after = nullptr;
			}
			throw std::bad_alloc();
		}

		std::memset(before, 0, len);
		std::memset(after, 0, len);

		const ptrdiff_t start = ptr - string;
		std::strncpy(before, string, start);

		string[start] = 0;

		const size_t end = start + fill_point_length;
		std::strncpy(after, &string[end], len - end);
		after[len - end] = 0;

		len = snprintf(temp, sizeof(temp), "%s%s%s", before, fill_with, after);

		std::strncpy(string, temp, max_len - 1);
		string[max_len - 1] = 0;

		ptr = string;

		std::free(before);

		before = nullptr;

		std::free(after);

		after = nullptr;






















	}

	return true;
}

bool CBot::builtTeleporterEntrance() const
{
	edict_t* pent = nullptr;

	while ((pent = UTIL_FindEntityByClassname(pent, "building_teleporter")) != nullptr)
	{
		if (pent->v.iuser1 == 1 && pent->v.euser2 == m_pEdict)
			return true;
	}

	return false;
}

bool CBot::builtTeleporterExit() const
{
	return getTeleporterExit() != nullptr;
}

edict_t* CBot::getTeleporterExit() const
{
	edict_t* pent = nullptr;

	while ((pent = UTIL_FindEntityByClassname(pent, "building_teleporter")) != nullptr)
	{
		if (pent->v.iuser1 == 2 && pent->v.euser2 == m_pEdict)
			return pent;
	}

	return pent;
}

int CBot::GetLadderDir(const bool bCheckWaypoint) const
{
	constexpr float CLIMB_THRESHOLD = 8.0f;
	constexpr int INVALID_WAYPOINT = -1;

	auto getDirection = [](const float targetZ, const float currentZ, const float threshold) -> int {
		if (targetZ > currentZ - threshold)
			return 1;
		if (targetZ < currentZ)
			return -1;
		return 0;
		};

	if (bCheckWaypoint)
	{
		const int iNextWaypoint = GetNextWaypoint();
		if (iNextWaypoint != INVALID_WAYPOINT)
		{
			const Vector& vNextWptOrigin = waypoints[iNextWaypoint].origin;
			return getDirection(vNextWptOrigin.z, pev->origin.z, CLIMB_THRESHOLD);
		}
	}

	return getDirection(m_vMoveToVector.z, pev->origin.z, CLIMB_THRESHOLD);
}













bool CBot::NotStartedGame()
{
	m_iTeam = GetTeam();

	if (m_bStartedGame == false)
		return true;

	switch (gBotGlobals.m_iCurrentMod)
	{



	case MOD_HL_RALLY:
		return !m_bSelectedCar;
	case MOD_NS:

		if (m_iTeam != TEAM_MARINE && m_iTeam != TEAM_ALIEN)
		{
			return true;
		}

		return IsInReadyRoom();
	case MOD_BG:
		return !pev->playerclass && !pev->team;
	case MOD_WW:
		if (pev->iuser1)
		{
			m_bStartedGame = false;
			return true;
		}
		return false;
	case MOD_SI:
		if (pev->iuser1 || FBitSet(pev->flags, FL_SPECTATOR))
		{
			m_bStartedGame = false;
			return true;
		}
		return false;
	case MOD_TS:
	case MOD_AHL:
		return false;
	default:
		break;
	}

	return FBitSet(pev->flags, FL_SPECTATOR);
}

void CBot::StartGame()
{
	switch (gBotGlobals.m_iCurrentMod)
	{







	case MOD_HL_RALLY:












		break;
	case MOD_GEARBOX:

		if (std::strncmp("op4ctf_", STRING(gpGlobals->mapname), 7) == 0 ||
			std::strncmp("op4cp_", STRING(gpGlobals->mapname), 6) == 0)
		{
			FakeClientCommand(m_pEdict, "jointeam 3");
			FakeClientCommand(m_pEdict, "selectchar 7");
			m_bStartedGame = true;
		}
		break;







































	case MOD_BUMPERCARS:
	{
		FakeClientCommand(m_pEdict, "changeclass %d", RANDOM_LONG(1, 20));
		break;
	}
	case MOD_NS:
	{
























		if (gBotGlobals.IsCombatMap())
		{
			if (m_fCombatFitness > 0.0f)
			{
				if (m_pCombatBits != nullptr)
				{
					m_pCombatBits->setFitness(m_fCombatFitness);
					gBotGlobals.m_pCombatGA[m_iCombatTeam].addToPopulation(m_pCombatBits->copy());
					m_fCombatFitness = 0.0f;

					delete m_pCombatBits;
					m_pCombatBits = nullptr;
				}
			}
		}

		if (gBotGlobals.m_fNextJoinTeam > gpGlobals->time)
			return;

		if (m_Profile.m_iFavTeam == TEAM_AUTOTEAM)
		{
			FakeClientCommand(m_pEdict, "autoassign");
		}
		else
		{
			switch (m_Profile.m_iFavTeam)
			{
			case TEAM_ALIEN:
				FakeClientCommand(m_pEdict, "jointeamtwo");

				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BALANCE_TEAMS))
					m_Profile.m_iFavTeam = TEAM_MARINE;
				break;
			case TEAM_MARINE:
				FakeClientCommand(m_pEdict, "jointeamone");

				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BALANCE_TEAMS))
					m_Profile.m_iFavTeam = TEAM_ALIEN;

				break;
			}
		}

		m_iCombatTeam = 0;

		if (IsAlien())
			m_iCombatTeam = 1;

		if (gBotGlobals.IsCombatMap())
		{
			if (gBotGlobals.m_pCombatGA[m_iCombatTeam].canPick())
			{
				delete m_pCombatBits;

				m_pCombatBits = static_cast<CIntGAValues*>(gBotGlobals.m_pCombatGA[m_iCombatTeam].pick());

				m_iCombatInfo = m_pCombatBits->get();
			}
			else
			{
				if (!m_pCombatBits || !m_pCombatBits->get() || m_iCombatInfo == m_pCombatBits->get())
				{
					m_iCombatInfo = RANDOM_LONG(0, BOT_COMBAT_WANT_SENUP3 * 2 - 1);

					delete m_pCombatBits;

					m_pCombatBits = new CIntGAValues(m_iCombatInfo);
				}
				else
					m_iCombatInfo = m_pCombatBits->get();
			}
		}

		gBotGlobals.m_fNextJoinTeam = gpGlobals->time + 1.0f;

		SpawnInit(false);

		m_bStartedGame = true;

		return;
	}
	case MOD_IOS:
	{
		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_IOS_SELECT_TEAM:
			break;
		case VGUI_MENU_IOS_SELECT_POSITION:
			break;
		}
	}
	break;
	case MOD_TS:
	case MOD_AHL:
	{
		m_bStartedGame = true;
	}

	break;
	case MOD_BG:
	{
		if (m_fNextUseVGUI > gpGlobals->time)
			break;

		m_fNextUseVGUI = gpGlobals->time + 1.0f;

		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_BG_SELECT_TEAM:
		{
			int iTeam = m_Profile.m_iFavTeam;

			if (iTeam < 1 || iTeam > 5 || iTeam == 3 || iTeam == 4)
				iTeam = 5;

			FakeClientCommand(m_pEdict, "jointeam %d", iTeam);
		}
		break;
		case VGUI_MENU_BG_SELECT_AMERICAN_CLASS:
		case VGUI_MENU_BG_SELECT_BRITISH_CLASS:
			FakeClientCommand(m_pEdict, "joinclass %d", RANDOM_LONG(1, 3));
			m_bStartedGame = true;

			m_fNextUseVGUI = gpGlobals->time + 3.0f;
			break;
		}
	}
	break;
	case MOD_DMC:
		FakeClientCommand(m_pEdict, "_firstspawn");
		m_bStartedGame = true;
		return;
	case MOD_WW:
	{
		if (m_fNextUseVGUI > gpGlobals->time)
			break;

		m_fNextUseVGUI = gpGlobals->time + 1.0f;

		switch (this->m_iVguiMenu)
		{
		case VGUI_MENU_WW_TEAM_SELECT:
		{
			int iTeam = m_Profile.m_iFavTeam;
			if (iTeam < 1 || iTeam > 5)
				iTeam = 5;
			FakeClientCommand(m_pEdict, "jointeam %d", iTeam);
		}
		break;
		case VGUI_MENU_WW_CLASS_SELECT:
		{
			int iClass = m_Profile.m_iClass;
			if (iClass < 1 || iClass > static_cast<int>(WWCLASS_ARCHMAGE))
				iClass = RANDOM_LONG(1, static_cast<int>(WWCLASS_ARCHMAGE));
			FakeClientCommand(m_pEdict, "changeclass %d", iClass);
			m_bStartedGame = true;
		}
		break;
		default:
			if (m_fJoinServerTime + 3.0f < gpGlobals->time)
			{
				FakeClientCommand(m_pEdict, "jointeam 5");
			}
			break;
		}
	}
	break;
	case MOD_SI:
	{
		switch (this->m_iVguiMenu)
		{
		case MSG_SI_IDLE:
		{
			if (m_pEdict->v.view_ofs != g_vecZero)
				FakeClientCommand(m_pEdict, "spectate");

			if (m_fJoinServerTime + 1.0f <= gpGlobals->time)
				this->m_iVguiMenu = MSG_SI_TEAM_SELECT;
			break;
		}
		case MSG_SI_TEAM_SELECT:
		{
			this->m_iVguiMenu = MSG_SI_MODEL_SELECT;

			int iTeam = m_Profile.m_iFavTeam;

			if (iTeam < 1 || iTeam > 3)
			{
				const int iTeam1Players = UTIL_PlayersOnTeam(0);
				const int iTeam2Players = UTIL_PlayersOnTeam(1);

				if (iTeam1Players == iTeam2Players)
					iTeam = 3;
				else if (iTeam1Players < iTeam2Players)
					iTeam = 1;
				else
					iTeam = 2;
			}

			FakeClientCommand(m_pEdict, "setteam %d", iTeam);
			break;
		}
		case MSG_SI_MODEL_SELECT:
		{
			this->m_iVguiMenu = MSG_SI_IDLE;

			const int iModel = RANDOM_LONG(1, 6);
			FakeClientCommand(m_pEdict, "setmodel %d", iModel);

			m_fJoinServerTime = gpGlobals->time;
			m_bStartedGame = true;
			break;
		}
		default:
			this->m_iVguiMenu = MSG_SI_IDLE;
			break;
		}
		return;
	}
	}

	if (RANDOM_LONG(0, 100) < 50)
	{
		PrimaryAttack();
		m_bStartedGame = true;
	}
}

eClimbType CBot::GetClimbType() const
{
	if (m_pEnemy != nullptr)
		return BOT_CLIMB_NONE;

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (IsSkulk())
		{
			if (IsWallSticking())
				return BOT_CLIMB_WALL_STICKING;
			if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_WALL_STICK)
				return BOT_CLIMB_TRYING_WALL_STICK;
		}
		else if (IsLerk())
		{
			if (m_iCurrentWaypointIndex != -1)
			{
				if (m_iCurrentWaypointFlags & W_FL_LADDER)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_FLY)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_WALL_STICK)
					return BOT_CLIMB_FLYING;
			}
		}
		else if (IsFade())
		{
			if (m_iCurrentWaypointIndex != -1)
			{
				if (m_iCurrentWaypointFlags & W_FL_FLY)
					return BOT_CLIMB_FLYING;
				if (m_iCurrentWaypointFlags & W_FL_WALL_STICK)
					return BOT_CLIMB_FLYING;
			}
		}
		break;
	case MOD_GEARBOX:
		if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_FLY)
		{
			if (HasWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)))
				return BOT_CLIMB_FLYING;

			return BOT_CLIMB_NOT_FLYING;
		}
		break;
	default:
		break;
	}

	if (IsOnLadder())
		return BOT_CLIMB_CLIMBING;

	if (m_iCurrentWaypointIndex != -1 && m_iCurrentWaypointFlags & W_FL_LADDER)
	{
		if (gBotGlobals.IsNS() && IsSkulk())
		{
			return BOT_CLIMB_TRYING_WALL_STICK;
		}

		return BOT_CLIMB_NOT_TOUCHING;
	}

	return BOT_CLIMB_NONE;
}

void CBot::Think()
{
	static TraceResult tr;

	m_f3dVelocity = (pev->velocity + pev->basevelocity).Length();
	m_f2dVelocity = (pev->velocity + pev->basevelocity).Length2D();

	m_bLookForNewTasks = true;

	m_fMoveSpeed = 0.0f;

	if (m_fUpTime < gpGlobals->time)
		m_fUpSpeed = 0.0f;

	m_iLastButtons = pev->button;

	pev->flags |= FL_FAKECLIENT;

	m_pSquadLeader = nullptr;

	if (NotStartedGame())
	{
		StartGame();

		return;
	}

	if (!m_FailedGoals.IsEmpty() && m_fNextClearFailedGoals < gpGlobals->time)
	{
		m_FailedGoals.Destroy();
	}

	if (m_stSquad)
	{
		if (!m_stSquad->IsLeader(m_pEdict))
			m_pSquadLeader = m_stSquad->GetLeader();
		else
		{
			if (!m_bSaidMoveOut && m_fNextUseSayMessage < gpGlobals->time)
			{
				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
					Impulse(SAYING_8);
					break;
				case MOD_AHL:
					break;
				default:
					FakeClientCommand(m_pEdict, "say_team \"Let's go!\"");
					break;
				}

				m_bSaidMoveOut = true;
				m_fNextUseSayMessage = gpGlobals->time + 5.0f;
			}
		}

		if (m_pSquadLeader)
		{
			if (EntityIsAlive(m_pSquadLeader))
			{
				if ((gBotGlobals.IsNS() && EntityIsCommander(m_pSquadLeader)) || IsEnemy(m_pSquadLeader))
					UpdateCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
				else
					RemoveCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
			}
			else
				UpdateCondition(BOT_CONDITION_SQUAD_LEADER_DEAD);
		}
	}

	if (!HasCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME) && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BOTS_LEAVE_AND_JOIN))
	{
		if (WantToLeaveGame())
			UpdateCondition(BOT_CONDITION_WANT_TO_LEAVE_GAME);
	}

	m_fCombatFitness = pev->frags / static_cast<float>(m_iNumDeaths);

	if (!IsAlive())
	{
		constexpr bool feigned = false;





		if constexpr (!feigned)
		{
			if (m_bNeedToInit)
			{
				m_iNumDeaths++;
				m_fSurvivalTime = gpGlobals->time - m_fSpawnTime;
				const int fragsSinceDeath = pev->frags - m_iNumFragsSinceDeath;
				int team = GetTeam();

				if (team < 0 || team >= MAX_TEAMS)
					team = 0;

				const int teamScoreSinceDeath = gBotGlobals.m_iTeamScores[team] - m_iPrevTeamScore;
				m_iPrevTeamScore = gBotGlobals.m_iTeamScores[team];

				const float fFitness = m_fSurvivalTime * 0.001f + static_cast<float>(fragsSinceDeath) * 0.2f + static_cast<float>(teamScoreSinceDeath) * 0.2f;

				m_GASurvival->setFitness(fFitness);

				if (gBotGlobals.IsMod(MOD_TS))
				{
					m_pTSWeaponSelect->setFitness(fFitness);

					gBotGlobals.m_TSWeaponChoices.addToPopulation(m_pTSWeaponSelect->copy());
				}

				CGA* ga = &gBotGlobals.m_enemyCostGAsForTeam[team];

				IIndividual* newCopy = m_GASurvival->copy();

				ga->addToPopulation(newCopy);

				if (m_bUsedMelee)
				{
					ga = m_personalGA;

					m_pPersonalGAVals->setFitness(fFitness);

					newCopy = m_pPersonalGAVals->copy();

					ga->addToPopulation(newCopy);
					m_bUsedMelee = false;
				}

				FightDied(this);
				NavDied(this);

				SpawnInit(false);

				m_fSpawnTime = 0;

				if (gBotGlobals.IsMod(MOD_TS))
				{
					FakeClientCommand(m_pEdict, "buy");
					FakeClientCommand(m_pEdict, "menuselect 7");
				}
			}

			if (gBotGlobals.IsMod(MOD_TS))
			{
				if (m_fRespawnTime < gpGlobals->time)
				{
					FakeClientCommand(m_pEdict, "respawn");
					m_fRespawnTime = gpGlobals->time + 5.0f;
				}
			}

			if (RANDOM_LONG(0, 1))
				pev->button = IN_ATTACK;
			else
				pev->button = 0;

			return;
		}
	}

	if (m_fSpawnTime == 0.0f)
	{
		m_fSpawnTime = gpGlobals->time;
		m_iNumFragsSinceDeath = pev->frags;
		m_fPrevHealth = pev->health;

		m_vSpawnPosition.SetVector(pev->origin);
	}



	m_bNeedToInit = true;


	if (m_stSquad)
	{
		if (m_stSquad->IsStealthMode())
			m_fIdealMoveSpeed = m_fMaxSpeed / 2;
	}

	if (gBotGlobals.IsNS() && IsCommander())
	{
		this->BotCommand();
		return;
	}



	WorkViewAngles();

	WorkMoveDirection();

	CheckStuck();

	if (m_fLastThinkTime >= gpGlobals->time)
	{
		return;
	}

	m_fLastThinkTime = gpGlobals->time + m_fThinkTime;

	if (!HasCondition(BOT_CONDITION_SELECTED_GUN))
	{
		if (gBotGlobals.IsMod(MOD_TS))
		{
			if (gBotGlobals.m_TSWeaponChoices.canPick())
			{
				IIndividual* costs = gBotGlobals.m_TSWeaponChoices.pick();

				m_pTSWeaponSelect->freeMemory();
				delete m_pTSWeaponSelect;

				m_pTSWeaponSelect = static_cast<CBotGAValues*>(costs);
				m_pTSWeaponSelect->setFitness(0);

				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DISABLE_WEAPON_LEARN))
				{
					m_pTSWeaponSelect->set(0, RANDOM_FLOAT(0, 1));
					m_pTSWeaponSelect->set(1, RANDOM_FLOAT(0, 1));
					m_pTSWeaponSelect->set(2, RANDOM_FLOAT(0, 1));
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						const float fval = m_pTSWeaponSelect->get(i);

						if (fval < 0.0f)
							m_pTSWeaponSelect->set(i, 0.0f);
						else if (fval > 1.0f)
							m_pTSWeaponSelect->set(i, 1.0f);
					}
				}
			}
			else
			{
				SeedTSWeaponSelectValues();
			}

			if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_KUNGFU))
			{
				UTIL_makeTSweapon(m_pEdict, static_cast<TSWeapon>(static_cast<int>(m_pTSWeaponSelect->get(0) * 35)));
				UTIL_makeTSweapon(m_pEdict, static_cast<TSWeapon>(static_cast<int>(m_pTSWeaponSelect->get(1) * 35)));
				UTIL_makeTSweapon(m_pEdict, static_cast<TSWeapon>(static_cast<int>(m_pTSWeaponSelect->get(2) * 35)));
			}

			RemoveCondition(BOT_CONDITION_DONT_CLEAR_OBJECTIVES);
			UpdateCondition(BOT_CONDITION_SELECTED_GUN);
		}
	}

	m_fIdealMoveSpeed = m_fMaxSpeed;

	UpdateConditions();

	if (m_fUpdateVisiblesTime < gpGlobals->time)
	{
		m_fUpdateVisiblesTime = gpGlobals->time + m_Profile.m_fVisionTime;

		if (!UpdateVisibles())
		{
			if (m_fNextWorkRangeCosts < gpGlobals->time)
				m_fNextWorkRangeCosts = gpGlobals->time + 1.0f;
		}
	}


	if (m_iLastButtons == pev->button)
		pev->button = 0;

	switch (gBotGlobals.m_iCurrentMod)
	{












































































































































































	case MOD_NS:
	{
		const int iSpecies = pev->iuser3;

		m_iResources = pev->vuser4.z / 100.0f;
		m_iExperience = pev->vuser4.z;
		m_iLevel = NS_GetPlayerLevel(m_iExperience);

		if (IsGestating())
			return;

		if (gBotGlobals.IsNS() && m_iCurrentWaypointIndex != -1 && !(m_iCurrentWaypointFlags & W_FL_WALL_STICK))
		{
			if (IsWallSticking())
				Duck();
		}

		if (IsAlien())
		{
			if (m_iLastSpecies != iSpecies)
			{
				m_Tasks.FlushTasks();
			}
			m_iLastSpecies = iSpecies;
		}

		edict_t* pCommander;

		if (IsMarine())
		{
			if (!gBotGlobals.IsCombatMap() && (pCommander = gBotGlobals.GetCommander()) != nullptr)
			{
				if (m_fNextUseSayMessage < gpGlobals->time)
				{
					if (pev->health < pev->max_health * 0.25f)
					{
						Impulse(10);
						m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(18.0f, 26.0f);


						if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pCommander))
							pClient->AddNewToolTip(BOT_TOOL_TIP_COMMANDER_HEALTH);
					}
				}
			}





















		}
	}
	break;
	case MOD_TS:
	{
		if (m_pAvoidEntity && m_fNextCheckCover < gpGlobals->time)
		{

			if (UTIL_IsGrenadeRocket(m_pAvoidEntity))
			{
				TraceResult traceResult;
				BotFunc_TraceToss(m_pAvoidEntity, nullptr, &traceResult);
				RunForCover(traceResult.vecEndPos,  true);
			}

			if (!m_pEnemy && pev->health < m_fPrevHealth)
			{
				UTIL_MakeVectors(pev->v_angle);
				constexpr float lookBehindDistance = 128.0f;
				Vector lookBehindOrigin = GetGunPosition() - gpGlobals->v_forward * lookBehindDistance;
				BotEvent(BOT_EVENT_HURT, nullptr, nullptr, lookBehindOrigin);
			}
		}

		if (m_pCurrentWeapon && !m_pCurrentWeapon->IsMelee())
		{
			const bool bClipEmpty = m_pCurrentWeapon->ClipIsEmpty();
			const bool bCanReload = m_pCurrentWeapon->CanReload();
			const bool bOutOfAmmo = m_pCurrentWeapon->OutOfAmmo();

			if (bClipEmpty)
			{
				if (m_pEnemy)
				{
					const int iBestWeapon = m_Weapons.GetBestWeaponId(this, m_pEnemy);

					if (iBestWeapon != 0 && iBestWeapon != m_pCurrentWeapon->GetID())
					{
						SwitchWeapon(static_cast<byte>(iBestWeapon));
					}
					else if (bCanReload && !bOutOfAmmo)
					{
						pev->button |= IN_RELOAD;
					}
				}
				else if (bCanReload && !bOutOfAmmo)
				{
					pev->button |= IN_RELOAD;
				}
			}
			else if (!m_pEnemy && m_pCurrentWeapon->LowOnAmmo() && bCanReload)
			{
				pev->button |= IN_RELOAD;
			}
		}
	}
	break;
	case MOD_GEARBOX:
	{
		if (m_pCurrentWeapon &&
			m_pCurrentWeapon->GetID() == static_cast<int>(GearboxWeapon::EAGLE) &&
			!m_bNeedToToggleLaser &&
			m_fToggleLaserTime < 0.1f)
		{
			UseWeaponLaser();
		}
	}
	break;
	default:
		break;
	}


	if (m_iCurrentWaypointIndex == -1 || !(m_iCurrentWaypointFlags & W_FL_LADDER))
	{
		UTIL_TraceLine(pev->origin, m_vMoveToVector, ignore_monsters, ignore_glass, m_pEdict, &tr);

		if (tr.flFraction >= 1.0f)
		{
			UpdateCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
			m_fLastSeeWaypoint = 0.0f;
		}
		else
		{
			bool bRemove = true;

			if (tr.pHit)
			{
				if (std::strcmp(STRING(tr.pHit->v.classname), "worldspawn") != 0)
				{
					if (BotFunc_EntityIsMoving(&tr.pHit->v) ||
						std::strncmp(STRING(tr.pHit->v.classname), "func_door", 8) == 0)
						bRemove = false;
				}
			}

			if (bRemove)
			{
				if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
					m_fLastSeeWaypoint = gpGlobals->time;

				RemoveCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
			}
			else
			{
				UpdateCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT);
				m_fLastSeeWaypoint = 0.0f;
			}
		}
	}
	else if (m_bMoveToIsValid)
		m_fLastSeeWaypoint = 0.0f;

	m_CurrentTask = m_Tasks.CurrentTask();

	bool bFollowLeader = true;

	bool bCanUpgrade = true;

	if (m_CurrentTask)
	{
		edict_t* pTaskEdict;

		if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
		{
			UTIL_TraceLine(pev->origin, EntityOrigin(pTaskEdict), ignore_monsters, ignore_glass, m_pEdict, &tr);

			if (tr.flFraction >= 1.0f)
				UpdateCondition(BOT_CONDITION_SEE_TASK_EDICT);
			else
				RemoveCondition(BOT_CONDITION_SEE_TASK_EDICT);
		}

		bFollowLeader = m_CurrentTask->Task() != BOT_TASK_FIND_PATH;

		if (m_CurrentTask->Task() == BOT_TASK_NORMAL_ATTACK)
		{
			if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
				bFollowLeader = false;

			bCanUpgrade = false;
		}
	}


	if (gBotGlobals.IsNS() && bCanUpgrade && gBotGlobals.IsCombatMap() && m_fUpgradeTime < gpGlobals->time)
	{
		AddPriorityTask(CBotTask(BOT_TASK_COMBAT_UPGRADE, 0));
		m_fUpgradeTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);
	}

	if (bFollowLeader && m_stSquad && m_pSquadLeader && HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER) && !HasCondition(BOT_CONDITION_SQUAD_LEADER_DEAD))
	{

		const Vector vMoveTo = m_stSquad->GetFormationVector(m_pEdict);

		if (DistanceFrom(vMoveTo, true) > m_stSquad->GetSpread())
			SetMoveVector(vMoveTo);
		else
		{
			if (!UTIL_OnGround(&m_pSquadLeader->v))
				touchedWpt();
			StopMoving();
		}
	}
	else
	{
		if (IsSquadLeader())
			BotSquadLeaderThink();

		if (m_fUpdateWaypointTime < gpGlobals->time)
		{
			if (const bool waypointUpdated = BotNavigate_UpdateWaypoint(this); !waypointUpdated)
			{
				m_fUpdateWaypointTime = gpGlobals->time + 0.5f;
			}
		}
	}

	if (m_pEnemy == nullptr)
	{
		edict_t* pPlayer;

		if (GetClimbType() == BOT_CLIMB_NONE && (!PlayerStandingOnMe() && !StandingOnPlayer()) && m_fListenToSoundTime < gpGlobals->time && !m_iOrderType)
		{
			m_fListenToSoundTime = gpGlobals->time + m_fReactionTime + RANDOM_FLOAT(0.3f, 0.75f);

			if ((pPlayer = UTIL_UpdateSounds(pev)) != nullptr)
			{
				if (!m_Tasks.HasTask(BOT_TASK_LISTEN_TO_SOUND))
				{
					AddPriorityTask(CBotTask(BOT_TASK_LISTEN_TO_SOUND, 0, pPlayer, 0, RANDOM_FLOAT(2.0f, 3.0f)));
				}
			}
		}
		else if (m_fChatMessageTime < gpGlobals->time)
		{
			if (!m_Tasks.HasTask(BOT_TASK_TYPE_MESSAGE))
			{
				m_fChatMessageTime = gpGlobals->time + RANDOM_FLOAT(10, 20);

				if (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatPercent)
				{
					BotChat(BOT_CHAT_IDLE, nullptr);
					gettingBored();
				}
			}
		}
		else
		{
			if (m_fLastSeeEnemyTime > 0 && m_fLastSeeEnemyTime + 5.0f < gpGlobals->time) {

				if (m_pCurrentWeapon && m_pCurrentWeapon->CanReload() && m_pCurrentWeapon->OutOfAmmo()) {
					AddPriorityTask(CBotTask(BOT_TASK_RELOAD));
					m_fLastSeeEnemyTime = 0.0f;
				}
				else {
					m_fLastSeeEnemyTime = 0.0f;
				}
			}
		}
	}
	else
	{
		m_fChatMessageTime = gpGlobals->time + 5.0f;
		m_fLastSeeEnemyTime = gpGlobals->time;
	}

	if (m_stSquad)
	{
		if (m_stSquad->IsProneMode())
		{
			if (m_iTS_State != TS_State_Stunt && gBotGlobals.IsMod(MOD_TS))
				AltButton();
		}

		if (m_stSquad->IsCrouchMode())
		{
			Duck();
		}

		if (!m_stSquad->SquadCanShoot())
		{
			UpdateCondition(BOT_CONDITION_CANT_SHOOT);
		}
		else
			RemoveCondition(BOT_CONDITION_CANT_SHOOT);
	}

	RemoveCondition(BOT_CONDITION_CANT_SHOOT);
	m_pEnemy = nullptr;
	DoTasks();

	RemoveCondition(BOT_CONDITION_TASK_EDICT_PAIN);

	if (m_bLookForNewTasks)
	{
		LookForNewTasks();
	}




	if (WantToFindEnemy())
	{
		m_pEnemy = NavPreferCarrier(this, FindEnemy());
	}
	else
		m_pEnemy = nullptr;





	if (gBotGlobals.IsNS())
	{
		m_iLastSpecies = pev->iuser3;
	}

	{
		const edict_t* pFoe = NavFoe(pev);
		const edict_t* pAt = m_pEnemy;
		if ((pFoe == nullptr || (pAt != nullptr && pAt != pFoe)) && !(FightFreeFire() && FightMayShoot(pev, pAt)))
			pev->button &= ~(IN_ATTACK | IN_ATTACK2);
	}

	ProcessLaserToggle();
	if (m_pCurrentWeapon && !RcrWeaponAllowed(m_pCurrentWeapon->GetID()))
	{
		static float s_next[33];
		float& next = s_next[ENTINDEX(m_pEdict)];
		if (gpGlobals->time >= next || next > gpGlobals->time + 0.5f)
		{
			next = gpGlobals->time + 0.5f;
			const int id = m_Weapons.GetBestWeaponId(this, m_pEnemy);
			if (id > 0 && RcrWeaponAllowed(id))
				SwitchWeapon(static_cast<byte>(id));
		}
	}
	if (CVAR_GET_FLOAT("rcbot_shoot") == 0 ||
		(m_pCurrentWeapon && !RcrWeaponAllowed(m_pCurrentWeapon->GetID())))
		pev->button &= ~(IN_ATTACK | IN_ATTACK2);




}

bool CBot::WantToFindEnemy() const
{
	if (pev->waterlevel >= 2)
		return false;

	if (pev->fuser4 > gpGlobals->time && pev->fuser4 < gpGlobals->time + 4.0f)
		return false;

	if (gBotGlobals.IsMod(MOD_TS)) {
		return !gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DONT_SHOOT);
	}
	if (HasCondition(BOT_CONDITION_CANT_SHOOT) ||
		((CVAR_GET_FLOAT("rcbot_shoot") == 0 ||
		  (CVAR_GET_FLOAT("rcbot_shoot") < 0 && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DONT_SHOOT) &&
		   !RcrServant(const_cast<edict_t*>(m_pEdict)))))) {
		return false;
	}
	if (!FightFreeFire() && NavFoe(pev) == nullptr) {
		return false;
	}
	if (gBotGlobals.IsMod(MOD_BUMPERCARS)) {
		return true;
	}
	if (!HasCondition(BOT_CONDITION_HAS_WEAPON)) {
		return false;
	}















	return true;
}

void CBot::LookForNewTasks()
{
	bool bRoam = false;

	StopMoving();

	Vector vOrigin;

	int iBestStructureToBuild = 0;

	dataStack<edict_t*> tempStack;
	edict_t* pEntity;
	entvars_t* pEntitypev;

	float fDistance = 0.0f;
	float fNearestBuildableDist = 0.0f;
	float fNearestAmmoDispDist = 0.0f;
	float fNearestWeldableDist = 0.0f;
	float fNearestHealablePlayerDist = 0.0f;
	float fNearestCommandStationDist = 0.0f;
	float fNearestBuildPositionDist = 0.0f;
	float fNearestPickupEntityDist = 0.0f;
	float fNearestHiveDist = 0.0f;
	float fNearestResourceFountainDist = 0.0f;
	float fNearestHEVchargerDist = 0.0f;
	float fNearestHealthchargerDist = 0.0f;
	float fNearestButtonDist = 0.0f;

	edict_t* pNearestHEVcharger = nullptr;
	edict_t* pNearestHealthcharger = nullptr;
	edict_t* pNearestHealablePlayer = nullptr;
	edict_t* pNearestCommandStation = nullptr;
	edict_t* pNearestBuildable = nullptr;
	edict_t* pNearestAmmoDisp = nullptr;
	edict_t* pNearestWeldable = nullptr;
	edict_t* pNearestBuildEdict = nullptr;
	edict_t* pNearestPickupEntity = nullptr;
	edict_t* pNearestHive = nullptr;
	edict_t* pNearestResourceFountain = nullptr;
	edict_t* pNearestButton = nullptr;

	edict_t* pNearestScientist = nullptr;
	edict_t* pNearestBarney = nullptr;

	edict_t* pEnemyFlag = nullptr;

	bool bIsNS = gBotGlobals.IsNS();
	bool bIsMarine = bIsNS && IsMarine();
	bool bIsGorge = bIsNS && IsGorge();
	bool bCanBuild = bIsMarine || bIsGorge;
	bool bCanCommand = bIsMarine && gBotGlobals.GetCommander() == nullptr;
	bool bIsAlien = IsAlien();

	bool bNeedHealth = pev->health < pev->max_health * 0.75f;
	bool bNeedArmor = pev->armorvalue < static_cast<float>(VALVE_MAX_NORMAL_BATTERY) / 2;

	bool bCanUseScientist = !m_Tasks.HasSchedule(BOT_SCHED_USING_SCIENTIST);
	bool bCanUseBarney = !m_Tasks.HasSchedule(BOT_SCHED_USING_BARNEY);

	int iMod = gBotGlobals.m_iCurrentMod;

	char* szClassname;

	if (m_pLastEnemy && EntityIsAlive(m_pLastEnemy))
		m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
	else
		m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;


	int iToBuild = 0;

	m_pVisibles->resetIter();

	while ((pEntity = m_pVisibles->nextVisible()) != nullptr)
	{
		bool bCanBuildNearby;
		if (pEntity == m_pEdict)
			continue;

		bCanBuildNearby = false;

		pEntitypev = &pEntity->v;

		vOrigin = EntityOrigin(pEntity);

		fDistance = DistanceFrom(vOrigin);

		szClassname = const_cast<char*>(STRING(pEntitypev->classname));

		switch (iMod)
		{
		case MOD_DMC:
		{
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
		}
		break;
		case MOD_BUMPERCARS:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist) {
				if (CanPickup(pEntity)) {
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
			break;


















































































































		case MOD_TS:
		case MOD_AHL:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
			break;
		case MOD_GEARBOX:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
					continue;
				}
			}

			if (pEntity->v.frame == 0.0f)
			{
				if (bNeedArmor && (!pNearestHEVcharger || fDistance < fNearestHEVchargerDist))
				{
					if (std::strcmp(szClassname, "func_recharge") == 0)
					{
						fNearestHEVchargerDist = fDistance;
						pNearestHEVcharger = pEntity;
					}
				}

				if (bNeedHealth && (!pNearestHealthcharger || fDistance < fNearestHealthchargerDist))
				{
					if (std::strcmp(szClassname, "func_healthcharger") == 0)
					{
						fNearestHealthchargerDist = fDistance;
						pNearestHealthcharger = pEntity;
					}
				}

				if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || (fNearestButtonDist < fDistance)))
				{
					if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 ||
						(std::strstr(szClassname, "button") != nullptr))
					{
						fNearestButtonDist = fDistance;
						pNearestButton = pEntity;
					}
				}
			}
			break;
		case MOD_WW:
		{
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
				}
			}
		}
		break;
		case MOD_SI:
			if (!pNearestPickupEntity || fDistance < fNearestPickupEntityDist)
			{
				if (CanPickup(pEntity))
				{
					fNearestPickupEntityDist = fDistance;
					pNearestPickupEntity = pEntity;
					continue;
				}
			}

			if (bCanUseScientist && m_fNextUseScientist < gpGlobals->time)
			{
				if (FStrEq(szClassname, "monster_scientist"))
				{
					const int iSciTeam = UTIL_GetTeam(pEntity);
					const int iBotTeam = GetTeam();

					if (iSciTeam != iBotTeam && EntityIsAlive(pEntity))
					{
						if (!pNearestScientist || fDistance < fNearestPickupEntityDist)
						{
							pNearestScientist = pEntity;
						}
					}
				}
			}

			if (pEntity->v.frame == 0.0f)
			{
				if (bNeedArmor && (!pNearestHEVcharger || fDistance < fNearestHEVchargerDist))
				{
					if (std::strcmp(szClassname, "func_recharge") == 0)
					{
						fNearestHEVchargerDist = fDistance;
						pNearestHEVcharger = pEntity;
					}
				}

				if (bNeedHealth && (!pNearestHealthcharger || fDistance < fNearestHealthchargerDist))
				{
					if (std::strcmp(szClassname, "func_healthcharger") == 0)
					{
						fNearestHealthchargerDist = fDistance;
						pNearestHealthcharger = pEntity;
					}
				}

				if (m_fUseButtonTime < gpGlobals->time && (!pNearestButton || (fNearestButtonDist < fDistance)))
				{
					if (std::strncmp(szClassname, "func_door", 9) == 0 && pEntity->v.spawnflags & 256 ||
						(std::strstr(szClassname, "button") != nullptr))
					{
						fNearestButtonDist = fDistance;
						pNearestButton = pEntity;
					}
				}
			}
			break;
		case MOD_FLF:
			break;
		case MOD_NS:

			if (bCanBuild)
			{
				if (EntityIsBuildable(pEntity))
				{
					if (!pNearestBuildable || fDistance < fNearestBuildableDist)
					{
						pNearestBuildable = pEntity;
						fNearestBuildableDist = fDistance;
					}
				}
			}

			if (bIsMarine)
			{
				if (pEntitypev->iuser3 == AVH_USER3_ARMORY || pEntitypev->iuser3 == AVH_USER3_ADVANCED_ARMORY)
				{
					if (!pNearestAmmoDisp || fDistance < fNearestAmmoDispDist)
					{
						pNearestAmmoDisp = pEntity;
						fNearestAmmoDispDist = fDistance;
						continue;
					}
				}

				if (!pNearestWeldable || fDistance < fNearestWeldableDist)
				{
					if (EntityIsWeldable(pEntity))
					{
						pNearestWeldable = pEntity;
						fNearestWeldableDist = fDistance;
						continue;
					}
				}

				if (bCanCommand && pEntitypev->iuser3 == AVH_USER3_COMMANDER_STATION)
				{
					if (!pNearestCommandStation || fDistance < fNearestCommandStationDist)
					{
						pNearestCommandStation = pEntity;
						fNearestCommandStationDist = fDistance;
					}
				}
			}
			else if (bIsAlien)
			{
				if (bIsGorge)
				{
					if (m_fNextBuildTime < gpGlobals->time && (!pNearestBuildEdict || fDistance < fNearestBuildPositionDist))
					{
						iToBuild = BotFunc_GetStructureForGorgeBuild(pev, pEntitypev);

						if (iToBuild)
						{
							iBestStructureToBuild = iToBuild;
							pNearestBuildEdict = pEntity;
							fNearestBuildPositionDist = fDistance;
						}
					}

					if (EntityIsAlive(pEntity) && EntityIsAlien(pEntity) && pEntitypev->health < pEntitypev->max_health * 0.75f && (!pNearestHealablePlayer || fDistance < fNearestHealablePlayerDist))
					{
						if (!EntityIsAlienStruct(pEntity) || !EntityIsBuildable(pEntity))
						{
							pNearestHealablePlayer = pEntity;
							fNearestHealablePlayerDist = fDistance;
						}
					}
					else if (pEntitypev->iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
					{
						if (!HasVisitedResourceTower(pEntity))
						{
							pNearestResourceFountain = pEntity;
							fNearestResourceFountainDist = fDistance;
						}
					}
				}

				if (pEntitypev->iuser3 == AVH_USER3_HIVE && (!pNearestHive || fDistance < fNearestHiveDist))
				{
					pNearestHive = pEntity;
					fNearestHiveDist = fDistance;
				}





			}

			break;
		}
	}

	int iNewScheduleId = m_Tasks.GetNewScheduleId();

	switch (iMod)
	{
	case MOD_TS:
		if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_DONT_PICKUP_WEAPONS) && pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestPickupEntity));

			break;
		}

		if (gBotGlobals.m_bTeamPlay || gBotGlobals.isMapType(NON_TS_TEAMPLAY))
		{
			int iWpt;

			if (!m_TSObjectives.IsEmpty())
			{
				TSObjective pObj = m_TSObjectives.Random();

				iWpt = WaypointLocations.NearestWaypoint(pObj.getOrigin(), REACHABLE_RANGE, m_iLastFailedWaypoint, false, false, true, nullptr);

				bRoam = (GetTeam() == 1 && !RANDOM_LONG(0, 2)) || (GetTeam() == 2 && !RANDOM_LONG(0, 10));

				if (!bRoam && iWpt != -1)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));

					edict_t* pUse = nullptr;

					while ((pUse = UTIL_FindEntityInSphere(pUse, WaypointOrigin(iWpt), 100)) != nullptr)
					{
						if (std::strcmp("ts_hack", STRING(pUse->v.classname)) == 0 ||
							std::strcmp("ts_bomb", STRING(pUse->v.classname)) == 0) {
							break;
						}
					}

					if (GetTeam() == 1)
						AddTask(CBotTask(BOT_TASK_DEFEND, iNewScheduleId));
					else if (pUse)
						AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pUse, 0, 9, Vector(0, 0, 0)));

					break;
				}
			}

			iWpt = WaypointFindRandomGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_ENDLEVEL, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
				break;
			}

		}

		bRoam = true;

		break;
	case MOD_BUMPERCARS:
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		bRoam = true;

		break;
	case MOD_NS:
		if (bIsMarine)
		{
			if (pNearestBuildable)
			{
				AddPriorityTask(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable, 0, 0, Vector(0, 0, 0), 30.0f));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);

				break;
			}
			if (pNearestAmmoDisp &&
				m_pCurrentWeapon &&
				m_pCurrentWeapon->HasWeapon(m_pEdict) &&
				m_pCurrentWeapon->CanGetMorePrimaryAmmo())
			{
				AddPriorityTask(CBotTask(BOT_TASK_USE_AMMO_DISP, iNewScheduleId, pNearestAmmoDisp, 0, 0, EntityOrigin(pNearestAmmoDisp)));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestAmmoDisp));
				break;
			}
			if (pNearestWeldable && HasWeapon(static_cast<int>(NSWeapon::WELDER)))
			{
				AddPriorityTask(CBotTask(BOT_TASK_WELD_OBJECT, iNewScheduleId, pNearestWeldable, 0, 0, EntityOrigin(pNearestWeldable)));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestWeldable));
				break;
			}




			else if (gBotGlobals.GetCommander())
			{
				if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_FOR_ORDERS))
				{
					if (!m_bHasAskedForOrder)
					{
						if (m_fNextUseSayMessage < gpGlobals->time)
						{
							Impulse(ORDER_REQUEST);
							m_bHasAskedForOrder = true;
							m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

							m_fNextUseSayMessage = gpGlobals->time + RANDOM_FLOAT(8.0f, 12.0f);

							if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(gBotGlobals.GetCommander()))
							{
								pClient->AddNewToolTip(BOT_TOOL_TIP_COMMANDER_MARINE_ORDER);
							}
						}
					}

					StopMoving();

					break;
				}
			}

			bRoam = true;
		}
		else if (IsAlien())
		{
			bool bNotCombatMap = !gBotGlobals.IsCombatMap();

			m_bHasGestated = !IsSkulk();

			if (bIsGorge)
			{
				CActionUtilities actions;

				int iNumResourceFountains = UTIL_CountEntities("func_resource");
				int iNumAlienResourceTowers = UTIL_CountEntities("alienresourcetower");
				float fNumResourceTowers = 1.0f;

				if (iNumResourceFountains > 0)
					fNumResourceTowers = 1.0f - static_cast<float>(iNumAlienResourceTowers) / iNumResourceFountains;


				float fHiveResources = static_cast<float>(m_iResources) / NS_HIVE_RESOURCES;
				float fStructResources = static_cast<float>(m_iResources) / (NS_DEFENSE_CHAMBER_RESOURCES * 2);
				float fResTowerResources = static_cast<float>(m_iResources) / NS_RESOURCE_TOWER_RESOURCES;
				float fBuildableHealth = 0.0f;
				float fHealHealthUtility = 0.0f;







				fStructResources = std::min(fStructResources, 1.0f);

				fStructResources *= gBotGlobals.m_fStructureBuildingImportance;






				fResTowerResources = std::min(fResTowerResources, 1.0f);

				fResTowerResources *= fNumResourceTowers * gBotGlobals.m_fResTowerImportance;

				fHiveResources = std::min(fHiveResources, 1.0f);

				fHiveResources *= gBotGlobals.m_fHiveImportance;

				if (pNearestBuildable)
					fBuildableHealth = 1.0f - pNearestBuildable->v.fuser1 / 1000;

				fBuildableHealth *= gBotGlobals.m_fRefillStructureImportance;

				if (pNearestHealablePlayer)
					fHealHealthUtility = (1.0f - pNearestHealablePlayer->v.health / pNearestHealablePlayer->v.max_health) * 0.5f;

				fHealHealthUtility *= gBotGlobals.m_fHealingImportance;

				actions.add(BOT_CAN_HEAL, iNumAlienResourceTowers && pNearestHealablePlayer != nullptr, fHealHealthUtility);
				actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && pNearestHive && UTIL_CanBuildHive(&pNearestHive->v), fHiveResources);
				actions.add(BOT_CAN_REFILL_STRUCT, !gBotGlobals.IsCombatMap() && pNearestBuildable != nullptr, fBuildableHealth);
				actions.add(BOT_CAN_BUILD_STRUCT, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && iBestStructureToBuild, fStructResources);
				actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap() && pNearestResourceFountain, fResTowerResources);

				eCanDoStuff action = actions.getBestAction();











































				if (bNotCombatMap && UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2, true) > UTIL_PlayersOnTeam(TEAM_ALIEN) * gBotGlobals.m_fGorgeAmount)
				{
					m_bHasGestated = false;
				}
				else if (action != BOT_CAN_NONE)
				{
					switch (action)
					{
					case BOT_CAN_BUILD_HIVE:
						if (bNotCombatMap)
						{
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_HIVE_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestHive, ALIEN_BUILD_HIVE));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
						}
						break;
					case BOT_CAN_BUILD_RESOURCE:
						if (bNotCombatMap)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestResourceFountain, ALIEN_BUILD_RESOURCES));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
						}
						break;
					case BOT_CAN_REFILL_STRUCT:
						if (bNotCombatMap)
						{
							AddPriorityTask(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);

							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(25.0f, 35.0f));
							break;
						}
						break;
					case BOT_CAN_BUILD_STRUCT:
						if (bNotCombatMap)
						{
							if (fNearestBuildPositionDist < 96)
								AddPriorityTask(CBotTask(BOT_TASK_AVOID_OBJECT, iNewScheduleId, pNearestBuildEdict, 0, 2.0f));

							AddPriorityTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, nullptr, iBestStructureToBuild));

							switch (iBestStructureToBuild)
							{
							case ALIEN_BUILD_OFFENSE_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_OFFENSE_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_DEFENSE_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_DEFENSE_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_SENSORY_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_SENSORY_CHAMBER_RESOURCES));
								break;
							case ALIEN_BUILD_MOVEMENT_CHAMBER:
								AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_MOVEMENT_CHAMBER_RESOURCES));
							}

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(30.0f, 40.0f));
							break;
						}
						break;
					case BOT_CAN_HEAL:
						if (pNearestHealablePlayer == nullptr)
							break;

						AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealablePlayer));

						if (UTIL_EntityIsHive(pNearestHealablePlayer))
						{
							AddTask(CBotTask(BOT_TASK_MOVE_TO_VECTOR, iNewScheduleId, nullptr, 0, 32.0f, UTIL_GetGroundVector(pNearestHealablePlayer) + Vector(0, 0, pev->size.z / 2)));
						}

						AddTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pNearestHealablePlayer));
						break;
					case BOT_CAN_NONE:
						break;
					default:;
					}
				}
				else
				{
					CActionUtilities buildactions;
















					if (fHiveResources == 0.0f && UTIL_GetNumHives() < 3)
						fHiveResources = gBotGlobals.m_fHiveImportance / static_cast<float>(UTIL_GetNumHives() + 1);
					if (fResTowerResources == 0.0f)
						fResTowerResources = gBotGlobals.m_fResTowerImportance / static_cast<float>(UTIL_CountEntities("alienresourcetower") + 1);

					actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap(), fHiveResources);
					actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap(), fResTowerResources);

					action = actions.getBestAction();

					int iRand = 0;

					if (action == BOT_CAN_NONE)
						iRand = RANDOM_LONG(1, 2);







					if (action == BOT_CAN_BUILD_HIVE || iRand == 1)
					{
						if (UTIL_GetNumHives() < 3)
						{
							if (edict_t* pHive = UTIL_GetRandomUnbuiltHive())
							{
								AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pHive));
								AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, pHive, NS_HIVE_RESOURCES));
								AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pHive, ALIEN_BUILD_HIVE));

								m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
								m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
							}
						}
					}
					else
					{
						if (edict_t* pFuncResource = UTIL_FindRandomUnusedFuncResource(this))
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pFuncResource));
							AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, pFuncResource, NS_RESOURCE_TOWER_RESOURCES));
							AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pFuncResource, ALIEN_BUILD_RESOURCES));

							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(70.0f, 80.0f));
						}
					}
				}
			}
			else if (IsFade())
			{
				if (pev->health < pev->max_health)
				{
					AddPriorityTask(CBotTask(BOT_TASK_HEAL_PLAYER, 0, m_pEdict));
					break;
				}
			}

			if (!m_pLastEnemy && m_fAttemptEvolveTime < gpGlobals->time)
			{
				if (bNotCombatMap && !m_bHasGestated)
				{
					int iRand = RANDOM_LONG(0, 100);

					bool bGoGorge = true;

					if (UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) >= UTIL_PlayersOnTeam(TEAM_ALIEN) *
						gBotGlobals.m_fGorgeAmount)
						bGoGorge = false;

					if (bGoGorge)
					{
						if (m_iResources < NS_GORGE_RESOURCES)
							bGoGorge = false;
					}

					if (bGoGorge )
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_TWO));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					if (m_iResources >= NS_ONOS_RESOURCES && iRand <= this->m_Profile.m_OnosPercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_FIVE));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					if (m_iResources >= NS_FADE_RESOURCES && iRand <= this->m_Profile.m_FadePercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_FOUR));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
					if (m_iResources >= NS_LERK_RESOURCES && iRand <= this->m_Profile.m_LerkPercent)
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_EVOLVE, 0, nullptr, ALIEN_LIFEFORM_THREE));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeDef)
				{
					if (!HasUpgraded(BOT_UPGRADE_DEF))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_DEF));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeMov)
				{
					if (!HasUpgraded(BOT_UPGRADE_MOV))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_MOV));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}

				if (gBotGlobals.m_bCanUpgradeSens)
				{
					if (!HasUpgraded(BOT_UPGRADE_SEN))
					{
						AddPriorityTask(CBotTask(BOT_TASK_ALIEN_UPGRADE, 0, nullptr, BOT_UPGRADE_SEN));
						m_fAttemptEvolveTime = gpGlobals->time + 1.0f;
						break;
					}
				}
			}

			bRoam = m_Tasks.NoTasksLeft();
		}
		break;








































































































































































































































































































































































	case MOD_HL_RALLY:
	{
		int iWpt;

		if (m_iCurrentWaypointIndex != -1)
		{
			if (WaypointFlags(m_iCurrentWaypointIndex) & W_FL_ENDLEVEL)
			{
				iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_IMPORTANT, &m_FailedGoals);

				if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
				{
					AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
					break;
				}
			}
		}

		iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_ENDLEVEL, &m_FailedGoals);

		if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
			break;
		}
	}
	break;
	case MOD_GEARBOX:
	{
		if (m_bHasFlag)
		{
			bRoam = true;
			break;
		}

		int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_IMPORTANT, &m_FailedGoals);

		if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
			break;
		}

		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		if (pNearestHEVcharger)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHEVcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEV_CHARGER, iNewScheduleId, pNearestHEVcharger));
			break;
		}

		if (pNearestHealthcharger)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealthcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEALTH_CHARGER, iNewScheduleId, pNearestHealthcharger));
			break;
		}

		if (bNeedHealth)
		{
			int iHealthWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iHealthWpt && iHealthWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iHealthWpt, -1));
				break;
			}
		}

		bRoam = m_Tasks.NoTasksLeft();
		break;
	}
	case MOD_DMC:
		if (bNeedHealth)
		{
			int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
				break;
			}
		}
		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}
		bRoam = true;
		break;
	case MOD_SI:
	{

		if (m_iSICarryType == SI_CARRY_SCI || m_iSICarryType == SI_CARRY_RSRC)
		{
			const int iBotTeam = GetTeam();
			const int iGmanWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 8192.0f, iBotTeam, W_FL_BARNEY_POINT, &m_FailedGoals);

			if (iGmanWpt != -1 && m_iCurrentWaypointIndex != iGmanWpt)
			{
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iGmanWpt, -1));
				break;
			}
		}

		if (pNearestButton)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestButton));
			AddTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pNearestButton));
			m_fUseButtonTime = gpGlobals->time + 5.0f;
			break;
		}

		if (!HasCondition(BOT_CONDITION_HAS_WEAPON))
		{
			const int iWeaponWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_WEAPON, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iWeaponWpt && iWeaponWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWeaponWpt, -1));
				break;
			}
		}

		if (pNearestScientist)
		{
			m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(10.0f, 20.0f);

			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestScientist));

			m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USING_SCIENTIST);
			break;
		}

		if (bCanUseScientist && m_fNextUseScientist < gpGlobals->time)
		{
			const int iEnemyTeam = (GetTeam() == 0) ? 1 : 0;
			const int iSciWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 8192.0f, iEnemyTeam, W_FL_SCIENTIST_POINT, &m_FailedGoals);

			if (iSciWpt != -1 && m_iCurrentWaypointIndex != iSciWpt)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iSciWpt, -1));
				m_fNextUseScientist = gpGlobals->time + RANDOM_FLOAT(15.0f, 30.0f);
				break;
			}
		}

		if (pNearestPickupEntity)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestPickupEntity));
			AddTask(CBotTask(BOT_TASK_PICKUP_ITEM, iNewScheduleId, pNearestPickupEntity));
			break;
		}

		if (pNearestHealthcharger && pev->health < pev->max_health * 0.4f)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHealthcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEALTH_CHARGER, iNewScheduleId, pNearestHealthcharger));
			break;
		}

		if (pNearestHEVcharger && pev->armorvalue < static_cast<float>(VALVE_MAX_NORMAL_BATTERY) * 0.25f)
		{
			AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestHEVcharger));
			AddTask(CBotTask(BOT_TASK_USE_HEV_CHARGER, iNewScheduleId, pNearestHEVcharger));
			break;
		}

		if (bNeedHealth)
		{
			const int iHealthWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_HEALTH, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iHealthWpt && iHealthWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iHealthWpt, -1));
				break;
			}
		}

		if (bNeedArmor)
		{
			const int iArmorWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 2000.0f, -1, W_FL_ARMOR, &m_FailedGoals);

			if (m_iCurrentWaypointIndex != iArmorWpt && iArmorWpt != -1)
			{
				AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iArmorWpt, -1));
				break;
			}
		}

		bRoam = m_Tasks.NoTasksLeft();
		break;
	}
	default:
		bRoam = true;
	}


	if (bRoam)
	{
		if (m_pSquadLeader)
		{
			AddTask(CBotTask(BOT_TASK_FOLLOW_LEADER, iNewScheduleId));
		}
		else
		{
			m_bLookingForEnemy = false;

			bool bCheckEnemy = RANDOM_LONG(0, 1) && (!IsGorge() && m_vRememberedPositions.gotPosition());

			if (bCheckEnemy)
			{

























			}






			if (!bCheckEnemy)
			{
				switch (gBotGlobals.m_iCurrentMod)
				{






































































				case MOD_GEARBOX:
				{
					if (hasFlag())
					{
						int iWpt = WaypointFindNearestGoal(pev->origin, m_pEdict, 4096.0f, -1, W_FL_RESCUE, &m_FailedGoals);

						bRoam = false;

						if (m_iCurrentWaypointIndex != iWpt && iWpt != -1)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iWpt, -1));
							return;
						}
					}
				}
				break;
				case MOD_DMC:
				{
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_WEAPON, &m_FailedGoals);

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_WW:
				{
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_IMPORTANT, &m_FailedGoals);

					bRoam = false;

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_WAIT, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(8.0f, 12.0f)));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_HL_DM:
				{
					int iWpt = NavRoamGoal(this, WaypointFindRandomGoal(m_pEdict, -1, W_FL_WEAPON, &m_FailedGoals));

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_BG:
				{
					int iWpt = WaypointFindRandomGoal(m_pEdict, -1, W_FL_ENDLEVEL, &m_FailedGoals);

					bRoam = false;

					if (iWpt != -1)
					{
						AddPriorityTask(CBotTask(BOT_TASK_WAIT, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(8.0f, 12.0f)));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
					}
				}
				break;
				case MOD_NS:
					if (IsMarine())
					{
						if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
						{
							edict_t* pEnt = nullptr;

							while ((pEnt = UTIL_FindEntityByClassname(pEnt, "team_command")) != nullptr)
							{
								if (pEnt->v.team != pev->team)
									break;
							}

							if (pEnt)
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pEnt), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
									break;
								}
							}
						}
						else
						{

							if (edict_t* pHive = BotFunc_FindRandomEntity("team_hive"))
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pHive), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
								}
							}
						}
					}
					else if (IsAlien())
					{
						if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
						{
							edict_t* pEnt = nullptr;

							while ((pEnt = UTIL_FindEntityByClassname(pEnt, "team_hive")) != nullptr)
							{
								if (pEnt->v.team != pev->team)
									break;
							}

							if (pEnt)
							{
								int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(pEnt), REACHABLE_RANGE, -1, false);

								if (iWpt != -1)
								{
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
									break;
								}
							}
						}
						else if (gBotGlobals.m_pMarineStart && (!IsGorge() || gBotGlobals.IsCombatMap()) && RANDOM_LONG(0, 100) > 50)
						{
							int iWpt = WaypointLocations.NearestWaypoint(EntityOrigin(gBotGlobals.m_pMarineStart), REACHABLE_RANGE, -1, false);

							if (iWpt != -1)
							{
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));
								break;
							}
						}
					}

					break;
				default:
					break;
				}

				if (m_Tasks.NoTasksLeft())
				{
					bool bCanMakeSquad = !gBotGlobals.IsConfigSettingOn(BOT_CONFIG_DISABLE_BOT_SQUADS) && (m_fLookForSquadTime < gpGlobals->time &&
						gBotGlobals.m_iCurrentMod != MOD_RC &&
						gBotGlobals.m_iCurrentMod != MOD_RC2 &&
						gBotGlobals.m_iCurrentMod != MOD_BUMPERCARS &&
						gBotGlobals.m_iCurrentMod != MOD_NS &&
						gBotGlobals.m_iCurrentMod != MOD_DMC &&
						gBotGlobals.m_iCurrentMod != MOD_SI &&
						gBotGlobals.m_iCurrentMod != MOD_TS &&
						gBotGlobals.m_iCurrentMod != MOD_WW &&
						gBotGlobals.m_iCurrentMod != MOD_FLF &&
						gBotGlobals.m_iCurrentMod != MOD_GEARBOX &&
						gBotGlobals.m_iCurrentMod != MOD_HL_DM &&
						gBotGlobals.m_iCurrentMod != MOD_AHL);

					if (bCanMakeSquad && !gBotGlobals.m_bTeamPlay && !gBotGlobals.isMapType(NON_TS_TEAMPLAY))
						bCanMakeSquad = false;






					if (bCanMakeSquad && gBotGlobals.IsNS())
					{
						if (IsFade())
						{
							if (pev->iuser4 & MASK_UPGRADE_11 &&
								pev->iuser4 & MASK_UPGRADE_13 &&
								pev->iuser4 & MASK_UPGRADE_15)
							{
								bCanMakeSquad = false;
							}
						}
						else
						{
							bCanMakeSquad = !IsOnos() && !IsGorge();
						}
					}

					if (bCanMakeSquad)
					{
						AddTask(CBotTask(BOT_TASK_ASSEMBLE_SQUAD, iNewScheduleId));
						m_fLookForSquadTime = gpGlobals->time + RANDOM_FLOAT(10.0f, 20.0f);
					}
					else
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, -1, -1));
				}
			}
			else
			{
				Vector vPos;
				CRememberPosition* position = m_vRememberedPositions.getNewest();
				vPos = position->getVector();
				Vector vSpottedOrigin = vPos;

				int iWpt = WaypointLocations.NearestWaypoint(vPos, REACHABLE_RANGE, -1);

				if (iWpt == -1)
				{
					vPos = position->getVisibleOrigin();
					iWpt = WaypointLocations.NearestWaypoint(vPos, REACHABLE_RANGE, -1);
				}

				if (iWpt != -1)
				{
					bool bNormal = true;
					if (position->hasFlags(BOT_REMEMBER_SENTRY))
					{
						int iCoverWpt = WaypointLocations.GetCoverWaypoint(vPos, vPos, &m_FailedGoals);

						if (iCoverWpt != -1)
						{
							AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iCoverWpt, -1));
							AddTask(CBotTask(BOT_TASK_THROW_GRENADE, iNewScheduleId, nullptr, 0, 0, vPos));

							if (position->getEntity())
								AddTask(CBotTask(BOT_TASK_NORMAL_ATTACK, iNewScheduleId, position->getEntity()));

							bNormal = false;
						}
					}

					if (bNormal && !m_FailedGoals.IsMember(iWpt))
					{

						if (vSpottedOrigin != vPos)
						{
							AddPriorityTask(CBotTask(BOT_TASK_WAIT_AND_FACE_VECTOR, iNewScheduleId, nullptr, 0, 1.0f, vSpottedOrigin));
						}

						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, iWpt, -1));

						m_bLookingForEnemy = true;




					}
				}

































			}

			if (m_Tasks.NoTasksLeft())
			{
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, -1, -1));
			}

			if (m_bLookingForEnemy)
			{
				AddTask(CBotTask(BOT_TASK_SEARCH_FOR_ENEMY, iNewScheduleId));

				if (gBotGlobals.IsNS())
				{
					if (IsMarine() && HasWeapon(static_cast<int>(NSWeapon::MINE)))
						AddTask(CBotTask(BOT_TASK_DEPLOY_MINES, iNewScheduleId, nullptr, 0, 0, Vector(0, 0, 0), 10.0f));
				}






			}
		}

		if (IsGorge() && hasWeb())
			AddTask(CBotTask(BOT_TASK_WEB, iNewScheduleId));
	}
}

bool CBot::UpdateVisibles()
{
	unsigned char* pvs;
	unsigned char* pas;

	Vector vOrigin;


	static edict_t* pNearestBuildable = nullptr;
	static float fNearestBuildableDist = 0;


	static float fDistance = 0.0f;
	static float fNearestAvoidEntity = 0.0f;
	static float fPlayerAvoidDist = 0.0f;
	static bool bLookForBuildable = false;

	static edict_t* pNearestResourceFountain = nullptr;
	static float fNearestResourceFountainDist = 0.0f;

	static edict_t* pNearestBuildEdict = nullptr;
	static float fNearestBuildPositionDist = 0.0f;

	static int iToBuild = 0;
	static int iBestStructureToBuild = 0;
	static edict_t* pTeleporter = nullptr;

	const bool bIsNS = gBotGlobals.IsNS();
	const bool bIsGorge = bIsNS && IsGorge();
	bool bSeeLeader = false;
	const bool bNeedToFollowLeader = !m_Tasks.HasTask(BOT_TASK_FOLLOW_LEADER) && m_pSquadLeader &&
		!m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_HIVE) &&
		!m_Tasks.HasSchedule(BOT_SCHED_NS_CHECK_STRUCTURE);

	static edict_t* pNearestHive = nullptr;
	static float fNearestHiveDist = 0;
	int iNeededmetal = 0;

	pvs = nullptr;
	pas = nullptr;

	bool bWorkEnemyCosts = false;


	bLookForBuildable = !m_Tasks.HasSchedule(BOT_SCHED_BUILD) &&
		(
			(bIsGorge || IsMarine()) && gBotGlobals.IsNS()
			&& m_fLookForBuildableTime < gpGlobals->time);


	if (m_iVisUpdateRevs == 0)
	{
		m_iVisUpdateRevs = 1;
		fDistance = 0.0f;
		m_pAvoidEntity = nullptr;

		fPlayerAvoidDist = pev->size.Length2D() * 3;

		RemoveCondition(BOT_CONDITION_SEE_ENEMY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);

		pNearestBuildable = nullptr;
		fNearestBuildableDist = 0.0f;

		pNearestResourceFountain = nullptr;
		fNearestResourceFountainDist = 0.0f;

		pNearestBuildEdict = nullptr;
		fNearestBuildPositionDist = 0.0f;

		pNearestHive = nullptr;
		fNearestHiveDist = 0.0f;

		pTeleporter = nullptr;

		iToBuild = 0;
		iBestStructureToBuild = 0;

		if (bLookForBuildable)
			m_fLookForBuildableTime = gpGlobals->time + 1.0f;

		TraceResult tr;

		UTIL_MakeVectors(pev->v_angle);

		const Vector v_src = GetGunPosition();

		UTIL_TraceLine(v_src, v_src + gpGlobals->v_forward * 768, dont_ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

		m_fDistanceFromWall = (tr.vecEndPos - v_src).Length();

		bWorkEnemyCosts = true;

		clearEnemyCosts();
	}

	m_CurrentTask = m_Tasks.CurrentTask();

	if (bIsNS)
	{
		if (IsMarine() && pev->groundentity)
		{
			if (pev->groundentity->v.iuser3 == AVH_USER3_INFANTRYPORTAL)
				m_pAvoidEntity = pev->groundentity;
		}
	}

	(*gFunctionTable.pfnSetupVisibility)(nullptr, m_pEdict, &pvs, &pas);

	int iMax = m_iVisUpdateRevs + m_Profile.m_iVisionRevs;

	iMax = std::min(iMax, gpGlobals->maxEntities);

	bool bFinished = false;

	CRememberPosition* pos = m_vRememberedPositions.positionNearest(m_vGoalOrigin.GetVector(), pev->origin);

	if (pos != nullptr)
	{

		if (ENGINE_CHECK_VISIBILITY(m_pEdict, pvs))
		{
			m_vNearestRememberPoint.SetVector(pos->getVector());
			m_bNearestRememberPointVisible = true;
		}

	}
	else
	{
		m_bNearestRememberPointVisible = false;
	}

	for (int i = m_iVisUpdateRevs; i <= iMax; i++)
	{
		edict_t* pEntity = INDEXENT(i);

		if (!pEntity)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}
		if (pEntity->free)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		if (FNullEnt(pEntity))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}
		if (pEntity->v.effects & EF_NODRAW)
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		vOrigin = EntityOrigin(pEntity);

		fDistance = DistanceFrom(vOrigin);

		if (fDistance > ((pEntity->v.flags & FL_CLIENT) ? FightSeeDistance(pEntity) : static_cast<float>(BOT_VIEW_DISTANCE)))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		bool bCheckInFOV = pEntity != NavFoe(pev) || fDistance > FightCurrent().foeDist;

		if (bIsGorge)
		{
			bCheckInFOV = pEntity->v.iuser3 != AVH_USER3_HIVE;
		}
		else if (bIsNS && pEntity->v.iuser3 == AVH_USER3_BREAKABLE)
			bCheckInFOV = false;

		if (bCheckInFOV)
		{
			if (pEntity->v.flags & FL_CLIENT ? DotProductFromOrigin(&vOrigin) <= FightCurrent().viewCos : !FInViewCone(&vOrigin))
			{
				m_pVisibles->setVisible(i, false);
				continue;
			}
		}

		pvs = ENGINE_SET_PVS(reinterpret_cast<float*>(&vOrigin));

		if (!ENGINE_CHECK_VISIBILITY(m_pEdict, pvs))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		if (bIsNS && EntityIsAlienStruct(pEntity))
			gBotGlobals.m_HiveMind.AddStructure(pEntity, i);

		if (!FVisible(pEntity))
		{
			m_pVisibles->setVisible(i, false);
			continue;
		}

		if (pEntity == m_pEnemy)
		{
			UpdateCondition(BOT_CONDITION_SEE_ENEMY);
		}

		if ((!m_pAvoidEntity || fDistance < fNearestAvoidEntity) && !(m_iCurrentWaypointFlags & W_FL_JUMP))
		{
			if (CanAvoid(pEntity, fDistance, fPlayerAvoidDist) && m_fAvoidTime < gpGlobals->time)
			{
				fNearestAvoidEntity = fDistance;
				m_pAvoidEntity = pEntity;
			}
		}

		if (m_CurrentTask && bLookForBuildable)
		{
			const entvars_t* pEntitypev = &pEntity->v;

			if (CanBuild(pEntity, &iNeededmetal))
			{
				if (!pNearestBuildable || fDistance < fNearestBuildableDist)
				{
					fNearestBuildableDist = fDistance;
					pNearestBuildable = pEntity;
				}
			}
			else if (bIsGorge && !gBotGlobals.IsCombatMap())
			{
				if (m_fNextBuildTime < gpGlobals->time && (!pNearestBuildEdict || fDistance < fNearestBuildPositionDist))
				{
					iToBuild = BotFunc_GetStructureForGorgeBuild(pev, &pEntity->v);

					if (iToBuild)
					{
						iBestStructureToBuild = iToBuild;
						pNearestBuildEdict = pEntity;
						fNearestBuildPositionDist = fDistance;
					}
				}

				if (pEntitypev->iuser3 == AVH_USER3_HIVE && (!pNearestHive || fDistance < fNearestHiveDist))
				{
					pNearestHive = pEntity;
					fNearestHiveDist = fDistance;
				}

				if (pEntity->v.iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
				{
					if (!HasVisitedResourceTower(pEntity))
					{
						pNearestResourceFountain = pEntity;
						fNearestResourceFountainDist = fDistance;
					}
				}
			}
			else if (IsMarine() && !gBotGlobals.IsCombatMap() && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_AT_RESOURCES))
			{
				if (pEntity->v.iuser3 == AVH_USER3_FUNC_RESOURCE && (!pNearestResourceFountain || fDistance < fNearestResourceFountainDist))
				{
					pNearestResourceFountain = pEntity;
					fNearestResourceFountainDist = fDistance;
				}
			}
		}





























































		if (!bSeeLeader && m_pSquadLeader == pEntity)
			bSeeLeader = true;

		m_pVisibles->setVisible(i, true);


		if (bWorkEnemyCosts)
			workEnemyCosts(pEntity, vOrigin, fDistance);
	}

	if (iMax >= gpGlobals->maxEntities)
	{
		m_iVisUpdateRevs = 0;
		bFinished = true;
	}
	else
		m_iVisUpdateRevs = iMax + 1;


	if (bLookForBuildable && !gBotGlobals.IsCombatMap())
	{
		if (gBotGlobals.IsNS())
		{
			CActionUtilities actions;

			const int iNumResourceFountains = UTIL_CountEntities("func_resource");
			const int iNumAlienResourceTowers = UTIL_CountEntities("alienresourcetower");

			float fNumResourceTowers = 1.0f;

			if (iNumResourceFountains > 0)
				fNumResourceTowers = 1.0f - static_cast<float>(iNumAlienResourceTowers) / static_cast<float>(iNumResourceFountains);








			float fHiveResources = static_cast<float>(m_iResources) / NS_HIVE_RESOURCES;
			float fStructResources = static_cast<float>(m_iResources) / (NS_DEFENSE_CHAMBER_RESOURCES * 2);
			float fResTowerResources = static_cast<float>(m_iResources) / NS_RESOURCE_TOWER_RESOURCES;
			float fBuildableHealth = 0.0f;

			fStructResources = std::min(fStructResources, 1.0f);

			fStructResources *= gBotGlobals.m_fStructureBuildingImportance;

			fResTowerResources = std::min(fResTowerResources, 1.0f);

			fResTowerResources *= fNumResourceTowers * gBotGlobals.m_fResTowerImportance;

			fHiveResources = std::min(fHiveResources, 1.0f);

			fHiveResources *= gBotGlobals.m_fHiveImportance;

			if (pNearestBuildable)
				fBuildableHealth = 1.0f - pNearestBuildable->v.fuser1 / 1000;

			fBuildableHealth *= gBotGlobals.m_fRefillStructureImportance;

			actions.add(BOT_CAN_BUILD_HIVE, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && bIsGorge && pNearestHive && UTIL_CanBuildHive(&pNearestHive->v), fHiveResources);
			actions.add(BOT_CAN_REFILL_STRUCT, !gBotGlobals.IsCombatMap() && pNearestBuildable != nullptr, fBuildableHealth);
			actions.add(BOT_CAN_BUILD_STRUCT, iNumAlienResourceTowers && !gBotGlobals.IsCombatMap() && bIsGorge && iBestStructureToBuild, fStructResources);
			actions.add(BOT_CAN_BUILD_RESOURCE, !gBotGlobals.IsCombatMap() && bIsGorge && pNearestResourceFountain, fResTowerResources);

			const eCanDoStuff action = actions.getBestAction();





































			const int iNewScheduleId = m_Tasks.GetNewScheduleId();

			switch (action)
			{
			case BOT_CAN_BUILD_HIVE:
				AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_HIVE_RESOURCES));
				AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestHive, ALIEN_BUILD_HIVE));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
				break;
			case BOT_CAN_BUILD_RESOURCE:
				AddTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain, NS_RESOURCE_TOWER_RESOURCES));
				AddTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_RESOURCE_TOWER_RESOURCES));
				AddTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, pNearestResourceFountain, ALIEN_BUILD_RESOURCES));

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				break;
			case BOT_CAN_REFILL_STRUCT:
				m_Tasks.AddTaskToFront(CBotTask(BOT_TASK_BUILD, iNewScheduleId, pNearestBuildable));
				m_Tasks.AddTaskToFront(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestBuildable));
				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				break;
			case BOT_CAN_BUILD_STRUCT:
				if (fNearestBuildPositionDist < 85)
				{
					AddPriorityTask(CBotTask(BOT_TASK_AVOID_OBJECT, iNewScheduleId, pNearestBuildEdict, 0, 2.0f));
				}

				AddPriorityTask(CBotTask(BOT_TASK_BUILD_ALIEN_STRUCTURE, iNewScheduleId, nullptr, iBestStructureToBuild));

				switch (iBestStructureToBuild)
				{
				case ALIEN_BUILD_OFFENSE_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_OFFENSE_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_DEFENSE_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_DEFENSE_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_SENSORY_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_SENSORY_CHAMBER_RESOURCES));
					break;
				case ALIEN_BUILD_MOVEMENT_CHAMBER:
					AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCES, iNewScheduleId, nullptr, NS_MOVEMENT_CHAMBER_RESOURCES));
				}

				m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_BUILD);
				m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(55.0f, 65.0f));
				break;
			default:
				if (!EntityIsCommander(nullptr) && pNearestResourceFountain && IsMarine() && !gBotGlobals.IsCombatMap() && gBotGlobals.IsConfigSettingOn(BOT_CONFIG_WAIT_AT_RESOURCES))
				{
					if (!UTIL_FuncResourceIsOccupied(pNearestResourceFountain) && !m_Tasks.HasTask(BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD))
					{
						AddPriorityTask(CBotTask(BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD, iNewScheduleId, pNearestResourceFountain));
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pNearestResourceFountain));
					}
				}
			}



		}

















	}

	if (bSeeLeader && bNeedToFollowLeader)
	{
		if (!IsEnemy(m_pSquadLeader))
		{
			AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), m_pSquadLeader));

			m_bSaidInPosition = false;
		}
	}

	if (pTeleporter)
	{
		const int iSched = m_Tasks.GetNewScheduleId();

		AddPriorityTask(CBotTask(BOT_TASK_USE_TELEPORTER, iSched, pTeleporter->v.euser1, reinterpret_cast<int>(pTeleporter), 0,
			pTeleporter->v.origin));
		AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iSched, pTeleporter));

		m_Tasks.SetTimeToCompleteSchedule(iSched, 15.0f);
	}





	return bFinished;
}

bool CBot::CanAvoid(edict_t* pEntity, const float fDistanceToEntity, const float fAvoidDistance) const
{
	char* szClassname;

	assert(pEntity != NULL);

	if (pev->groundentity == pEntity)
		return false;

	if (pEntity == nullptr)
		return false;
	if (pEntity == m_pEdict)
		return false;
	if (pEntity->v.effects & EF_NODRAW)
		return false;
	if (m_stSquad)
	{
		if (m_stSquad->IsMember(pEntity))
		{
			return false;
		}
	}
	if (pEntity == m_pEnemy && m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
	{
		return false;
	}

	szClassname = const_cast<char*>(STRING(pEntity->v.classname));


	if (gBotGlobals.IsMod(MOD_HL_DM))
	{

		if (std::strncmp(szClassname, "weapon_", 7) != 0 &&
			std::strncmp(szClassname, "ammo_", 5) != 0)
		{
			if (UTIL_IsGrenadeRocket(pEntity))
			{
				if (fDistanceToEntity > 512.0f)
					return false;

				TraceResult tr;

				UTIL_TraceLine(pEntity->v.origin, pEntity->v.origin + pEntity->v.velocity * 3 - Vector(0, 0, 200), ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

				if (DistanceFrom(tr.vecEndPos) < EXPLODE_RADIUS)
				{
					if ( pEntity->v.owner)
					{
						return pEntity->v.owner == m_pEdict || !(pEntity->v.owner->v.flags & FL_CLIENT);
					}
				}

				return true;
			}
		}

		if (std::strncmp(szClassname, "rpg_rocket", 10) != 0)
		{
			if (BotFunc_EntityIsMoving(&pEntity->v))
			{
				if (DistanceFrom(pEntity->v.origin + pEntity->v.velocity * DistanceFromEdict(pEntity)) < EXPLODE_RADIUS)
				{
					if ( pEntity->v.owner)
					{
						return (pEntity->v.owner->v.flags & FL_CLIENT) != FL_CLIENT;
					}

					return true;
				}
			}
		}
	}
	if (fDistanceToEntity > fAvoidDistance)
		return false;

	if (IsOnLadder())
		return false;
	if (m_iCurrentWaypointFlags & W_FL_LADDER)
		return false;

	if (m_CurrentTask)
	{
		if (pEntity == m_CurrentTask->TaskEdict())
			return false;
	}


	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_BUMPERCARS:
	{
		if (std::strncmp("trigger_", szClassname, 8) == 0)
		{
			if (std::strcmp("crash", &szClassname[8]) == 0 ||
				std::strcmp("hurt", &szClassname[8]) == 0) {
				return true;
			}
		}
	}
	break;
	case MOD_TS:





	default:
		break;
	}

	if (pEntity->v.solid == SOLID_NOT)
		return false;
	if (pEntity->v.solid == SOLID_TRIGGER)
		return false;

	if (std::strncmp(szClassname, "func_door", 9) == 0)
		return false;

	if (pEntity->v.flags & FL_WORLDBRUSH)
	{
		if (m_iCurrentWaypointIndex != -1)
		{
			if (WaypointDistance(EntityOrigin(pEntity), m_iCurrentWaypointIndex) < 100)
			{
				return false;
			}
		}

		const Vector vEntOrigin = EntityOrigin(pEntity);
		return DotProductFromOrigin(&vEntOrigin) > 0.9f;
	}

	return true;
}

void CBot::BotSquadLeaderThink()
{
	if (m_CurrentTask)
	{
		switch (m_CurrentTask->Task())
		{
		case BOT_TASK_LISTEN_TO_SOUND:
		{
			edict_t* pEntity = m_CurrentTask->TaskEdict();

			if (pEntity && IsEnemy(pEntity))
			{
				m_stSquad->ChangeFormation(SQUAD_FORM_VEE);
			}
		}
		break;
		default:
			break;
		}
	}
	return;
}
























Vector CBot::GetAimVector(const edict_t* pBotEnemy)
{
	Vector vEnemyOrigin;

	if ( gBotGlobals.IsMod(MOD_GEARBOX) && pBotEnemy->v.flags & FL_MONSTER)
	{


		if (!HasCondition(BOT_CONDITION_SEE_ENEMY_BODY) && HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD))
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs;
		else if (HasCondition(BOT_CONDITION_SEE_ENEMY_HEAD))
		{
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs;
			vEnemyOrigin.z -= pBotEnemy->v.size.z * 0.1f;
		}
		else
			vEnemyOrigin = pBotEnemy->v.origin + pBotEnemy->v.view_ofs / 2;

		if (IsCurrentWeapon(static_cast<int>(GearboxWeapon::RPG)))
		{
			UTIL_MakeVectors(pev->v_angle);

			vEnemyOrigin = vEnemyOrigin + pBotEnemy->v.velocity / 2 + gpGlobals->v_forward * RANDOM_FLOAT(0, 16);
		}
	}




	else
	{
		vEnemyOrigin = EntityOrigin(pBotEnemy);
	}

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_RC:
	case MOD_RC2:
		if (m_pCurrentWeapon)
		{
			if (m_pCurrentWeapon->GetID() == VALVE_WEAPON_HANDGRENADE)
			{
				const float zComp = (vEnemyOrigin.z - pev->origin.z) / 2;
				vEnemyOrigin = EntityOrigin(pBotEnemy);
				vEnemyOrigin = vEnemyOrigin + (vEnemyOrigin - pev->origin).Length() / 320 * pBotEnemy->v.velocity;
				vEnemyOrigin.z += zComp;

				if (zComp > MAX_JUMP_HEIGHT)
				{
					Jump();
				}
			}
		}
		break;
	case MOD_DMC:
		if (m_pCurrentWeapon)
		{
			if (m_pCurrentWeapon->GetID() == static_cast<int>(DMCWeapon::ROCKET1))
			{
				TraceResult tr;

				const float fFootZ = vEnemyOrigin.z - pBotEnemy->v.size.z / 2 + 1.0f;

				UTIL_TraceLine(GetGunPosition(), Vector(vEnemyOrigin.x, vEnemyOrigin.y, fFootZ), ignore_monsters, m_pEdict, &tr);

				if (tr.flFraction >= 1.0f)
					vEnemyOrigin.z = fFootZ;
			}
		}
		break;
	case MOD_NS:
		break;
	default:
		break;
	}

	if (m_fGetAimVectorTime < gpGlobals->time)
	{
		float fSpeed;


		if (m_pEnemyRep == nullptr)
		{
			m_fAimFactor = static_cast<float>(MAX_BOT_SKILL) - static_cast<float>(m_Profile.m_iSkill);
			m_fAimFactor /= MAX_BOT_SKILL;

			fSpeed = 0.5f;
		}
		else
		{
			const int iRep = m_pEnemyRep->CurrentRep();
			m_fAimFactor = static_cast<float>(MAX_BOT_SKILL) - static_cast<float>(m_Profile.m_iSkill) + static_cast<float>(BOT_MAX_REP - iRep);
			m_fAimFactor /= MAX_BOT_SKILL + BOT_MAX_REP;

			fSpeed = static_cast<float>(iRep) / BOT_MAX_REP;

			if (fSpeed == 0.0f)
				fSpeed = 0.1f;
		}

		const FightLevel& level = FightCurrent();
		const Vector vEnemyFactors = pBotEnemy->v.size / 2 + (level.velocityError ? pBotEnemy->v.velocity : Vector(0, 0, 0));


		m_fAimFactor *= 1 - level.aimSkill;

		const float fleX = m_fAimFactor * vEnemyFactors.x;
		const float fleY = m_fAimFactor * vEnemyFactors.y;
		const float fleZ = m_fAimFactor * vEnemyFactors.z;

		const float flX = RANDOM_FLOAT(-fleX, fleX);
		const float flY = RANDOM_FLOAT(-fleY, fleY);
		const float flZ = RANDOM_FLOAT(-fleZ, fleZ);

		m_vOffsetVector = Vector(flX, flY, flZ);

		if (m_bZoom)
			m_vOffsetVector = m_vOffsetVector * 0.5f;

		m_fGetAimVectorTime = gpGlobals->time + RANDOM_FLOAT(level.aimTime - 0.2f, level.aimTime + 0.2f) * fSpeed;
	}

	return vEnemyOrigin + m_vOffsetVector + FightLead(this, pBotEnemy);
}

float CBot::DistanceFrom(const Vector& vOrigin, const bool twoD) const
{

	if (twoD)
		return (vOrigin - GetGunPosition()).Length2D();

	return (vOrigin - GetGunPosition()).Length();
}

edict_t* CBot::BotCheckForWeldables()
{
	constexpr float MAX_WELDABLE_DISTANCE = 80.0f;
	edict_t* pWeldable = nullptr;

	while ((pWeldable = UTIL_FindEntityByClassname(pWeldable, "func_weldable")) != nullptr)
	{
		if (pWeldable->v.health <= 0 || pWeldable->v.health >= pWeldable->v.max_health)
		{
			continue;
		}

		if (!FVisible(pWeldable))
		{
			continue;
		}

		const float distance = DistanceFromEdict(pWeldable);

		if (distance < MAX_WELDABLE_DISTANCE)
		{
			return pWeldable;
		}
	}

	return nullptr;
}

float CBot::DistanceFromEdict(const edict_t* pEntity) const
{
	return DistanceFrom(EntityOrigin(pEntity));
}

bool CBot::FVisible(const edict_t* pEntity)
{

	if (pEntity == m_pEnemy)
	{
		UpdateCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
	}

	const Vector vOrigin = EntityOrigin(pEntity);

	TraceResult tr;

	UTIL_TraceLine(GetGunPosition(), vOrigin, dont_ignore_monsters, pev->pContainingEntity, &tr);

	if (tr.flFraction < 1.0f)
	{
		if (tr.pHit == pEntity)
		{
			return true;
		}

		if (pEntity == m_pEnemy)
		{
			RemoveCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		}


		{
			bool bCanSeeHead = true;

			UTIL_TraceLine(GetGunPosition(), pEntity->v.origin + pEntity->v.view_ofs, dont_ignore_monsters, pev->pContainingEntity, &tr);

			if (tr.flFraction < 1.0f)
				bCanSeeHead = tr.pHit == pEntity;

			if (bCanSeeHead)
			{
				if (m_pEnemy == pEntity)
				{
					UpdateCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
				}

				return true;
			}
		}
	}
	else
		return true;

	if (pEntity == m_pEnemy)
	{
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_BODY);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY_HEAD);
		RemoveCondition(BOT_CONDITION_SEE_ENEMY);
	}

	return false;
}

bool CBot::FVisible(const Vector& vecOrigin) const
{
	TraceResult tr;

	UTIL_TraceLine(GetGunPosition(), vecOrigin, ignore_monsters, pev->pContainingEntity, &tr);

	return tr.flFraction >= 1.0f;
}

bool CBot::FInViewCone(Vector* pOrigin) const
{

	return DotProductFromOrigin(pOrigin) > 0.5f;
}

float CBot::DotProductFromOrigin(const Vector* pOrigin) const
{
	static Vector vecLOS;
	static float flDot;

	UTIL_MakeVectors(pev->v_angle);

	vecLOS = *pOrigin - GetGunPosition();
	vecLOS = vecLOS.Normalize();

	flDot = DotProduct(vecLOS, gpGlobals->v_forward);

	return flDot;
}

void CBot::UpdateConditions()
{

	if (m_pSquadLeader)
	{
		TraceResult tr;

		UTIL_TraceLine(GetGunPosition(), EntityOrigin(m_pSquadLeader), ignore_monsters, ignore_glass, m_pEdict, &tr);

		if (tr.flFraction >= 1.0f)
			UpdateCondition(BOT_CONDITION_SEE_SQUAD_LEADER);
		else
			RemoveCondition(BOT_CONDITION_SEE_SQUAD_LEADER);
	}

	if (m_fLastUpdateConditions > gpGlobals->time)
		return;

	RemoveCondition(BOT_CONDITION_HAS_WEAPON);
	RemoveCondition(BOT_CONDITION_ENEMY_OCCLUDED);
	RemoveCondition(BOT_CONDITION_TASK_EDICT_NA);
	RemoveCondition(BOT_CONDITION_HAS_WEAPON);

	if (m_Weapons.GetBestWeaponId(this, nullptr) > 0)
	{

		UpdateCondition(BOT_CONDITION_HAS_WEAPON);
	}

	if (gBotGlobals.IsNS() && IsMarine())
	{
		m_iPrimaryWeaponId = m_Weapons.GetPrimaryWeaponId();
		m_iSecondaryWeaponId = m_Weapons.GetSecondaryWeaponId();
	}

	if (m_pEnemy)
	{
		if (!HasCondition(BOT_CONDITION_SEE_ENEMY))
		{
			UpdateCondition(BOT_CONDITION_ENEMY_OCCLUDED);
		}
		else
		{
			if (!EntityIsAlive(m_pEnemy))
			{

				UpdateCondition(BOT_CONDITION_ENEMY_DEAD);
			}
		}
	}

	if ((m_CurrentTask = m_Tasks.CurrentTask()) != nullptr)
	{
		edict_t* pTaskEdict;

		if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
		{
			if (FNullEnt(pTaskEdict))
			{
				UpdateCondition(BOT_CONDITION_TASK_EDICT_NA);
				m_CurrentTask->SetEdict(nullptr);
			}
		}
	}

	m_fLastUpdateConditions = gpGlobals->time + m_fReactionTime;
}

bool CBot::SwitchWeapon(const byte iId)
{
	if (IsCurrentWeapon(iId))
		return true;

	if (gBotGlobals.IsMod(MOD_TS) || m_Weapons.HasWeapon(m_pEdict, iId))
	{
		if (gBotGlobals.IsMod(MOD_TS))
		{
			usercmd_t user;

			user.lerp_msec = 0;
			user.msec = 0;
			user.viewangles = pev->v_angle;
			user.forwardmove = 0;
			user.sidemove = 0;
			user.upmove = 0;
			user.lightlevel = 127;
			user.buttons = 0;
			user.impulse = 0;
			user.weaponselect = iId;
			user.impact_index = 0;
			user.impact_position = Vector(0, 0, 0);
#ifndef RCBOT_META_BUILD
			CmdStart(m_pEdict, &user, 0);
			CmdEnd(m_pEdict);
#else
			MDLL_CmdStart(m_pEdict, &user, 0);
			MDLL_CmdEnd(m_pEdict);
#endif
			if (gBotGlobals.IsMod(MOD_TS))
			{
				m_pCurrentWeapon = m_Weapons.GetWeapon(iId);
				if (m_pCurrentWeapon->GetID() == 0)
					m_pCurrentWeapon->SetWeapon(iId, nullptr);
			}
		}
		else if (gBotGlobals.IsMod(MOD_DMC))
		{
			usercmd_t user;

			user.lerp_msec = 0;
			user.msec = 0;
			user.viewangles = pev->v_angle;
			user.forwardmove = 0;
			user.sidemove = 0;
			user.upmove = 0;
			user.lightlevel = 127;
			user.buttons = 0;
			user.impulse = 0;
			user.weaponselect = iId;
			user.impact_index = 0;
			user.impact_position = Vector(0, 0, 0);
#ifndef RCBOT_META_BUILD
			CmdStart(m_pEdict, &user, 0);
			CmdEnd(m_pEdict);
#else
			MDLL_CmdStart(m_pEdict, &user, 0);
			MDLL_CmdEnd(m_pEdict);
#endif
			m_pCurrentWeapon = m_Weapons.GetWeapon(iId);
		}
		else
		{
			CBotWeapon* pWeapon;

			if ((pWeapon = m_Weapons.GetWeapon(iId)) != nullptr)
			{
				char* szClassname = pWeapon->GetClassname();

				if (szClassname == nullptr)
					BugMessage(nullptr, "CBot::SwitchWeapon() : szClassname NULL (CBotWeapon::GetClassname() returned NULL)");
				else
					FakeClientCommand(m_pEdict, "%s\n", szClassname);
			}
		}
	}
	else
		return false;

	m_bZoom = false;

	return true;
}

void CBot::WorkViewAngles()
{
	m_CurrentTask = m_Tasks.CurrentTask();

	switch (m_CurrentLookTask)
	{
	case BOT_LOOK_TASK_NONE:
		break;
	case BOT_LOOK_TASK_FACE_ENTITY:
	{
		const edict_t* pEdict = m_CurrentTask->TaskEdict();

		if (pEdict && !FNullEnt(pEdict))
		{
			SetViewAngles(pEdict->v.origin);
		}
		else
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NONE;
		}
	}
	break;
	case BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS:

		if (m_bNearestRememberPointVisible && !m_pEnemy && m_bLookingForEnemy)
		{
			SetViewAngles(m_vNearestRememberPoint.GetVector());
		}
		else
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

		break;
	case BOT_LOOK_TASK_FACE_HURT_ORIGIN:

		if (m_pEnemy != nullptr || m_fHurtTime + BOT_FACE_HURT_TIME < gpGlobals->time)
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		else
			SetViewAngles(m_vHurtOrigin);

		break;
	case BOT_LOOK_TASK_FACE_GROUND:
		SetViewAngles(pev->origin - Vector(0, 0, 4096.0f));
		break;
	case BOT_LOOK_TASK_NEXT_WAYPOINT:
	{















		SetViewAngles(m_vMoveToVector);
	}
	break;
	case BOT_LOOK_TASK_LOOK_AROUND:
	{

		if (m_fLastLookTime < gpGlobals->time)
		{
			m_fLastLookTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 5.0f);

			float fIdealYaw = pev->ideal_yaw + (RANDOM_FLOAT(0.0f, 180.0f) - 90.0f);

			UTIL_FixFloatAngle(&fIdealYaw);

			UTIL_MakeVectors(Vector(0, fIdealYaw, 0));

			m_vCurrentLookDir = GetGunPosition() + gpGlobals->v_forward * 64;
		}

		SetViewAngles(m_vCurrentLookDir);
	}
	break;
	case BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY:

		if (m_fSearchEnemyTime < gpGlobals->time)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
			break;
		}

		if (m_pLastEnemy == nullptr)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;
		}
		else
		{
			SetViewAngles(m_vLastSeeEnemyPosition.GetVector());
		}
		break;
	case BOT_LOOK_TASK_SEARCH_FOR_ENEMY:

		if (m_fSearchEnemyTime < gpGlobals->time)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
			break;
		}


		if (m_fLastLookTime < gpGlobals->time)
		{

			Vector vBaseLookOrigin;

			if (m_pLastEnemy != nullptr && EntityIsAlive(m_pLastEnemy))
			{

				vBaseLookOrigin = m_vLastSeeEnemyPosition.GetVector();
			}
			else if (m_bMoveToIsValid)
			{
				vBaseLookOrigin = m_vMoveToVector;
			}
			else
			{
				m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
				break;
			}

			Vector vRandom = Vector(RANDOM_FLOAT(0.0f, 128.0f) - 64.0f, RANDOM_FLOAT(0.0f, 128.0f) - 64.0f,
				RANDOM_FLOAT(0.0f, 128.0f) - 64.0f);
			vRandom = vRandom.Normalize();
			vRandom = vRandom * 64;

			m_vCurrentLookDir = vBaseLookOrigin + vRandom;
			m_fLastLookTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 4.0f);
		}

		SetViewAngles(m_vCurrentLookDir);

		break;
	case BOT_LOOK_TASK_FACE_ENEMY:
	{
		const float fTempspeed = m_fTurnSpeed;

		m_fTurnSpeed = 15 * (1 - FightCurrent().turn);
		if (m_fTurnSpeed <= 0.0f)
			m_fTurnSpeed = 1.0f;

		if (m_pEnemy)
		{
			SetViewAngles(GetAimVector(m_pEnemy));
		}
		else
		{
			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
			m_fSearchEnemyTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 8.0f);
		}

		m_fTurnSpeed = fTempspeed;
	}
	break;

	case BOT_LOOK_TASK_FACE_TEAMMATE:
		break;
	case BOT_LOOK_TASK_FACE_TASK_VECTOR:
		if (m_CurrentTask)
			SetViewAngles(m_CurrentTask->TaskVector());
		else
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		break;
	case BOT_LOOK_TASK_FACE_GOAL_OBJECT:
		m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
		break;
	case BOT_LOOK_TASK_FACE_TASK_EDICT:

		m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

		if (m_CurrentTask)
		{
			edict_t* pTaskEdict;

			if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
			{
				Vector vOrigin = AbsOrigin(pTaskEdict);

				if (IsMarine())
				{
					switch (m_CurrentTask->Task())
					{
					case BOT_TASK_BUILD:
					case BOT_TASK_USE_AMMO_DISP:
						vOrigin = pTaskEdict->v.origin;
						vOrigin.z = pev->origin.z;
						break;
					default:
						break;
					}
				}

				SetViewAngles(vOrigin);
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
			}
		}
		break;
	}
}


void BotFunc_ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate)
{
	float fCurrent180;


	const float fDiff = std::fabs(*fCurrent - *fIdeal);

	if (fDiff <= 0.1f)
	{
		*fSpeed = fDiff;

		return;
	}

	*fSpeed = std::min(fDiff, *fSpeed);


	if (*fCurrent >= 0 && *fIdeal >= 0)
	{
		if (*fCurrent > *fIdeal)
			*fCurrent -= *fSpeed;
		else
			*fCurrent += *fSpeed;
	}
	else if (*fCurrent >= 0 && *fIdeal < 0)
	{
		fCurrent180 = *fCurrent - 180;

		if (fCurrent180 > *fIdeal)
			*fCurrent += *fSpeed;
		else
			*fCurrent -= *fSpeed;
	}
	else if (*fCurrent < 0 && *fIdeal >= 0)
	{
		fCurrent180 = *fCurrent + 180;
		if (fCurrent180 > *fIdeal)
			*fCurrent += *fSpeed;
		else
			*fCurrent -= *fSpeed;
	}
	else
	{
		if (*fCurrent > *fIdeal)
			*fCurrent -= *fSpeed;
		else
			*fCurrent += *fSpeed;
	}

	UTIL_FixFloatAngle(fCurrent);

	*fUpdate = *fCurrent;
}

void CBot::ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate)
{
	BotFunc_ChangeAngles(fSpeed, fIdeal, fCurrent, fUpdate);




























































}

































































void CBot::SetViewAngles(const Vector& pOrigin)
{































































































	Vector vComponent;
	Vector vAngles;

	float fTurnSpeed;

	bool bUsePitch = false;
	const eClimbType iClimbType = GetClimbType();
	const bool bCanClimb = iClimbType != BOT_CLIMB_NONE;

	if (constexpr double epsilon = 0.00001; std::abs(gBotGlobals.m_fUpdateLadderTime - (-1)) > epsilon && m_fUpdateLadderAngleTime < gpGlobals->time)
	{
		UnSetLadderAngleAndMovement();
		m_fUpdateLadderAngleTime = gpGlobals->time + gBotGlobals.m_fUpdateLadderTime;
	}

	if (IsSkulk() && (iClimbType == BOT_CLIMB_WALL_STICKING ||
		iClimbType == BOT_CLIMB_TRYING_WALL_STICK) &&
		m_CurrentLookTask != BOT_LOOK_TASK_FACE_ENEMY)
	{


		vComponent = m_vMoveToVector - GetGunPosition();
		vAngles = UTIL_VecToAngles(vComponent);
		UTIL_FixAngles(&vAngles);
	}
	else if (bCanClimb && LadderAnglesSet())
	{
		vAngles = GetLadderAngles();

		bUsePitch = true;
	}
	else
	{
		vComponent = pOrigin - GetGunPosition();

		vAngles = UTIL_VecToAngles(vComponent);

		UTIL_FixAngles(&vAngles);

		if (bCanClimb && m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT)
		{
			constexpr float LADDER_ANGLE_UP = 40.0f;
			constexpr float LADDER_ANGLE_DOWN = -40.0f;

			const int iLadderDir = GetLadderDir();

			if (iLadderDir == 1)
				vAngles.x = LADDER_ANGLE_UP;
			else if (iLadderDir == -1)
				vAngles.x = LADDER_ANGLE_DOWN;
			SetLadderAngles(vAngles);

			bUsePitch = true;

			m_fTurnSpeed = MAX_JUMP_HEIGHT;
		}
		else if (LadderAnglesSet())
			UnSetLadderAngleAndMovement();
	}

	m_CurrentTask = m_Tasks.CurrentTask();


	vAngles.z = 0;
	pev->v_angle.z = 0;

	float zComp = m_vMoveToVector.z - pev->origin.z;

	if (zComp < 0)
		zComp = -zComp;

	if (bUsePitch == false)
	{
		if (m_CurrentLookTask)
		{
			switch (m_CurrentLookTask)
			{
			case BOT_LOOK_TASK_SEARCH_FOR_ENEMY:
			case BOT_LOOK_TASK_FACE_ENEMY:
			case BOT_LOOK_TASK_FACE_TEAMMATE:
			case BOT_LOOK_TASK_FACE_GOAL_OBJECT:
			case BOT_LOOK_TASK_FACE_ENTITY:
			case BOT_LOOK_TASK_FACE_TASK_VECTOR:
			case BOT_LOOK_TASK_FACE_TASK_EDICT:
			case BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY:
			case BOT_LOOK_TASK_FACE_GROUND:
			case BOT_LOOK_TASK_LOOK_AROUND:
				bUsePitch = true;
				break;
			default:
				bUsePitch = false;
				break;
			}
		}
	}

	if (bUsePitch == false)
	{
		if (pev->waterlevel > 0)
		{
			bUsePitch = true;
		}
		else if (zComp > MAX_JUMP_HEIGHT)
			bUsePitch = true;
	}

	if (bUsePitch)
	{
		pev->idealpitch = -vAngles.x;
	}
	else
		pev->idealpitch = 0;

	pev->ideal_yaw = vAngles.y;

	const float yaw_diff = UTIL_AngleDiff(pev->ideal_yaw, pev->v_angle.y);
	fTurnSpeed = std::fabs(yaw_diff) / m_fTurnSpeed;
	ChangeAngles(&fTurnSpeed, &pev->ideal_yaw, &pev->v_angle.y, &pev->angles.y);

	const float pitch_diff = UTIL_AngleDiff(pev->idealpitch, pev->v_angle.x);
	fTurnSpeed = std::fabs(pitch_diff) / m_fTurnSpeed;
	ChangeAngles(&fTurnSpeed, &pev->idealpitch, &pev->v_angle.x, &pev->angles.x);

	m_fTurnSpeed = gBotGlobals.m_fTurnSpeed;
	pev->angles.x = -pev->v_angle.x / 3;
	pev->angles.y = pev->v_angle.y;
}

void CBot::touchedWpt()
{
	if (gBotGlobals.IsNS() && m_bFlappedWings)
	{
		bool bLeaderWalking = false;

		if (m_pSquadLeader)
			bLeaderWalking = UTIL_OnGround(&m_pSquadLeader->v);
		m_bFlappedWings = false;

		if ((!bLeaderWalking && DistanceFrom(m_vMoveToVector) < BOT_WAYPOINT_TOUCH_DIST)
			|| (m_iCurrentWaypointFlags & (W_FL_WALL_STICK | W_FL_FLY | W_FL_LADDER)))
		{

			m_pFlyGAVals->setFitness(1000.0f);

			m_pFlyGA->addToPopulation(m_pFlyGAVals->copy());

			if (m_pFlyGA->canPick())
			{
				IIndividual* ind = m_pFlyGA->pick();

				dec_flapWings->setTrained();

				m_pFlyGAVals->freeMemory();
				delete m_pFlyGAVals;

				m_pFlyGAVals = static_cast<CBotGAValues*>(ind);
				m_pFlyGAVals->setFitness(0);

				float x1 = m_pFlyGAVals->get(0);
				float x2 = m_pFlyGAVals->get(1);

				x1 = std::max(x1, 0.01f);
				x2 = std::max(x2, 0.01f);
				x1 = std::min(x1, 0.2f);
				x2 = std::min(x2, 0.2f);

				m_pFlyGAVals->set(0, x1);
				m_pFlyGAVals->set(1, x2);

			}
			else
			{
				SeedFlyGAValues();
			}
		}
	}
}

void CBot::gotStuck()
{
	if (m_iCurrentWaypointIndex > 0)
	{
		--m_iCurrentWaypointIndex;
	}
	m_bNotFollowingWaypoint = true;
}

void CBot::WorkMoveDirection()
{


	float fAngle;


	bool bNullMove = false;

	const eClimbType iCurrentClimbState = GetClimbType();

	if (!m_bNotFollowingWaypoint && iCurrentClimbState == BOT_CLIMB_NONE)
	{
		if (m_iCurrentWaypointIndex == -1)
		{









			if (DistanceFrom(m_vMoveToVector) < BOT_WAYPOINT_TOUCH_DIST)
			{
				StopMoving();
			}
		}
	}

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
	{
		const int iPrevWaypointFlags = WaypointFlags(m_iPrevWaypointIndex);

		bool bLeaderWalking = true;

		if (m_pSquadLeader && HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER))
			bLeaderWalking = UTIL_OnGround(&m_pSquadLeader->v);

		if (m_iCurrentWaypointFlags & W_FL_FLY || iPrevWaypointFlags & W_FL_FLY ||
			m_iCurrentWaypointFlags & W_FL_LADDER || iPrevWaypointFlags & W_FL_LADDER ||
			m_iCurrentWaypointFlags & W_FL_WALL_STICK || iPrevWaypointFlags & W_FL_WALL_STICK ||
			!bLeaderWalking)
		{
			if (m_vMoveToVector.z > pev->absmin.z)
			{
				if ((IsLerk() || IsMarine()) && HasJetPack() && !(m_iCurrentWaypointFlags & W_FL_LADDER))
				{
					if (!onGround())
					{
						m_fPrevFlyHeight = std::max(pev->absmin.z - m_fStartFlyHeight, m_fPrevFlyHeight);

						m_bFlappedWings = true;
					}
					else
					{
						m_fStartFlyHeight = pev->absmin.z;

						if (m_bFlappedWings)
						{
							m_pFlyGAVals->setFitness(m_fPrevFlyHeight);

							IIndividual* newCopy = m_pFlyGAVals->copy();

							m_pFlyGA->addToPopulation(newCopy);

							if (m_pFlyGA->canPick())
							{
								IIndividual* ind = m_pFlyGA->pick();

								dec_flapWings->setTrained();

								m_pFlyGAVals->freeMemory();
								delete m_pFlyGAVals;

								m_pFlyGAVals = static_cast<CBotGAValues*>(ind);
								m_pFlyGAVals->setFitness(0);

								float x1 = m_pFlyGAVals->get(0);
								float x2 = m_pFlyGAVals->get(1);

								x1 = std::max(x1, 0.01f);
								x2 = std::max(x2, 0.01f);
								x1 = std::min(x1, 0.2f);
								x2 = std::min(x2, 0.2f);

								m_pFlyGAVals->set(0, x1);
								m_pFlyGAVals->set(1, x2);
							}
							else
							{
								SeedFlyGAValues();
							}
						}

						m_bFlappedWings = false;
						m_fPrevFlyHeight = 0.0f;
					}

					std::vector<ga_value> inputs;

					const float fEnergy = NS_AmountOfEnergy();

					inputs.emplace_back(fEnergy * 0.01f);
					inputs.emplace_back(m_vMoveToVector.z - pev->absmin.z);
					inputs.emplace_back(pev->velocity.z);
					inputs.emplace_back(m_pFlyGAVals->get(1));

					dec_flapWings->setWeights(m_pFlyGAVals, 2, 4);

					dec_flapWings->input(inputs);
					dec_flapWings->execute();

					if (fEnergy == 100.0f || (!dec_flapWings->trained() || dec_flapWings->fired()))
					{
						FlapWings();
					}
					else
					{
						StopMoving();

						if (m_CurrentLookTask == BOT_LOOK_TASK_NEXT_WAYPOINT)
							m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
					}

					inputs.clear();
				}


















			}
		}
	}
	break;
	case MOD_GEARBOX:
	{
		if (iCurrentClimbState == BOT_CLIMB_FLYING && m_CurrentTask && m_iCurrentWaypointIndex != -1) {
			const Vector wapointOri = WaypointOrigin(m_iCurrentWaypointIndex);
			const bool isAboveGrapplePoint = wapointOri.z < pev->origin.z;
			const bool reachedGrapplePoint = (wapointOri - pev->origin).Length() < 96;

			if (reachedGrapplePoint) {
				m_fHoldAttackTime = 0.0f;
			}

			if (!isAboveGrapplePoint && !reachedGrapplePoint) {
				StopMoving();

				const CBotTask grapTask = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(GearboxWeapon::GRAPPLE), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
				if (!IsCurrentWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)) && !m_Tasks.HasTask(grapTask)) {
					AddPriorityTask(grapTask);
				}
				else {
					PrimaryAttack();
					m_fHoldAttackTime = gpGlobals->time + 1.0f;
				}
			}
		}
		break;
	}
	default:
		break;
	}

	if (!m_bMoveToIsValid)
	{
		if (iCurrentClimbState == BOT_CLIMB_CLIMBING)
			bNullMove = false;
		else
		{
			bNullMove = true;

			if (IsMarine() && pev->groundentity)
			{
				if (pev->groundentity->v.iuser3 == AVH_USER3_INFANTRYPORTAL)
					bNullMove = false;
			}
		}
	}

	if ((m_vMoveToVector - pev->origin).Length() < 4)
		bNullMove = true;
	else if (m_bNotFollowingWaypoint)
		bNullMove = false;
	if (m_pAvoidEntity && m_bMoveToIsValid)
		bNullMove = false;

	if (bNullMove)
	{
		m_fMoveSpeed = 0.0f;
		m_fStrafeSpeed = 0.0f;

		if (pev->waterlevel == 3)
			Jump();

		return;
	}

	if (iCurrentClimbState != BOT_CLIMB_NONE)
	{
		if (m_iCurrentWaypointIndex != -1)
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

			if (!IsSkulk())
				m_vMoveToVector = WaypointOrigin(m_iCurrentWaypointIndex);
		}
	}







	const bool bOnLadder = m_iCurrentWaypointFlags & W_FL_LADDER;
	if (m_iCurrentWaypointIndex != -1 && bOnLadder && IsLerk())
	{
		if (WaypointOrigin(m_iCurrentWaypointIndex).z > pev->origin.z)
		{
			m_fMoveSpeed = 0.0f;
			m_fStrafeSpeed = 0.0f;

			return;
		}
	}



















	if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
		m_pAvoidEntity = nullptr;

	if (m_pAvoidEntity)
	{
		if (m_fAvoidTime <= gpGlobals->time)
		{
			const bool bEnemy = IsEnemy(m_pAvoidEntity);
			if (bEnemy)
			{
				if (m_pAvoidEntity->v.velocity.x || m_pAvoidEntity->v.velocity.y)
				{
					m_vAvoidMoveTo = ((m_vMoveToVector - pev->origin).Normalize() + (pev->origin - EntityOrigin(m_pAvoidEntity)).Normalize()) * (pev->size.Length2D() * 1.1f);
					m_vAvoidMoveTo = pev->origin + m_vAvoidMoveTo;
					m_vAvoidMoveTo.z = pev->origin.z;

					m_fAvoidTime = gpGlobals->time + 0.2f;
				}
			}
		}

		if (m_fAvoidTime > gpGlobals->time)
			fAngle = UTIL_YawAngleBetweenOrigin(pev, m_vAvoidMoveTo);
		else
			fAngle = UTIL_GetAvoidAngle(m_pEdict, EntityOrigin(m_pAvoidEntity));
	}
	else
	{
		fAngle = UTIL_YawAngleBetweenOrigin(pev, m_vMoveToVector);
	}

	if (pev->waterlevel > 0)
	{
		if (m_fUpTime < gpGlobals->time)
		{
			if (m_vMoveToVector.z < pev->origin.z)
			{
				m_fUpSpeed = -m_fMaxSpeed;
			}
			else if (m_vMoveToVector.z > pev->origin.z)
			{
				m_fUpSpeed = m_fMaxSpeed;
			}
		}

		if (m_fUpSpeed > 0)
		{
			if (UTIL_PointContents(m_vMoveToVector) != CONTENTS_WATER)
			{
				pev->button &= ~IN_JUMP;
				m_fUpSpeed = m_vMoveToVector.z - pev->origin.z;

				m_fUpSpeed = std::min(m_fUpSpeed, m_fMaxSpeed);
			}
		}
	}
	else if (IsSkulk() && iCurrentClimbState != BOT_CLIMB_NONE)
	{
		if (m_vMoveToVector.z < pev->origin.z)
		{
			m_fUpSpeed = -m_fMaxSpeed;
		}
		else if (m_vMoveToVector.z + pev->size.z / 2 > pev->origin.z)
		{
			m_fUpSpeed = m_fMaxSpeed;
		}
	}

	UTIL_FixFloatAngle(&fAngle);

	const float radians = fAngle * static_cast<float>(M_PI) / 180.0f;
	const float flMove = std::cos(radians);
	const float flSide = std::sin(radians);





































	m_fMoveSpeed = m_fIdealMoveSpeed * flMove;

	if (m_fStrafeTime < gpGlobals->time)
		m_fStrafeSpeed = m_fIdealMoveSpeed * flSide;

	if (iCurrentClimbState == BOT_CLIMB_CLIMBING && !IsSkulk())
	{
		pev->button |= IN_FORWARD;
	}

	float fMoveSpeed = m_fMoveSpeed;
	float fStrafeSpeed = m_fStrafeSpeed;

	if (fMoveSpeed < 0.0f)
		fMoveSpeed = -fMoveSpeed;
	if (fStrafeSpeed < 0.0f)
		fStrafeSpeed = -fStrafeSpeed;

	if (fMoveSpeed < 1.0f)
		m_fMoveSpeed = 0.0f;
	if (fStrafeSpeed < 1.0f)
		m_fStrafeSpeed = 0.0f;

	if (gBotGlobals.IsMod(MOD_HL_RALLY))
	{
		const float fSpeed = pev->velocity.Length2D();

		if (m_iGear < 5)
		{
			if (fSpeed < m_fIdealMoveSpeed)
			{
				FakeClientCommand(m_pEdict, "gearup");
				m_iGear++;
			}
		}

		if (m_iGear > 2)
		{
			if (fSpeed < m_fIdealMoveSpeed)
			{
				FakeClientCommand(m_pEdict, "geardown");
				m_iGear--;
			}
		}

		if (m_iGear > -1)
		{
			if (m_fMoveSpeed < 0.0f)
			{
				FakeClientCommand(m_pEdict, "geardown");
				m_iGear--;

				m_fMoveSpeed = -m_fMoveSpeed;
			}
		}
	}
}

bool CBot::CanPickup(const edict_t* pPickup) const
{
	if (pPickup == nullptr)
		return false;

	if (m_fPickupItemTime > gpGlobals->time)
		return false;

	if (pPickup->v.effects & EF_NODRAW)
		return false;

	if (pPickup->v.origin.z > pev->origin.z + MAX_JUMP_HEIGHT)
		return false;

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (IsMarine())
		{
			return pPickup->v.iuser3 == AVH_USER3_MARINEITEM;
		}
		break;
	case MOD_BUMPERCARS:
		if (std::strcmp("item_powerup", STRING(pPickup->v.netname)) == 0)
			return true;
		break;



















	case MOD_RC:
	case MOD_RC2:
























	case MOD_DMC:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		if (std::strncmp(szClassname, "item_artifact", 13) == 0)
			return true;
	}
	break;
	case MOD_TS:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		if (std::strncmp(szClassname, "ts_powerup", 10) == 0)
			return true;
		if (std::strcmp(szClassname, "ts_groundweapon") == 0)
			return true;
	}
	break;
	case MOD_AHL:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		if (std::strncmp(szClassname, "weapon_", 7) == 0)
			return !m_Weapons.HasWeapon(m_pEdict, szClassname);
		if (std::strncmp(szClassname, "ammo_", 5) == 0)
			return true;
		if (FStrEq(szClassname, "item_bandage"))
			return pev->health < pev->max_health;
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		if (std::strncmp(szClassname, "item_armor", 10) == 0 || FStrEq(szClassname, "item_battery"))
			return pev->armorvalue < 100;
	}
	break;
	case MOD_SI:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		if (std::strncmp(szClassname, "weapon_", 7) == 0)
		{
			return !m_Weapons.HasWeapon(m_pEdict, szClassname);
		}
		if (std::strncmp(szClassname, "ammo_", 5) == 0)
			return true;
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		if (FStrEq(szClassname, "weapon_generic"))
			return true;
		if (FStrEq(szClassname, "item_resource"))
			return true;
	}
	break;
	case MOD_GEARBOX:
	{
		const char* szClassname = STRING(pPickup->v.classname);

		if (FStrEq(szClassname, "item_ctflongjump") || FStrEq(szClassname, "item_longjump"))
			return !m_bHasLongJump;
	}
	break;
	case MOD_WW:
	{
		const char* szClassname = const_cast<char*>(STRING(pPickup->v.classname));

		if (FStrEq(szClassname, "ammo_spellbook"))
			return true;
		if (FStrEq(szClassname, "item_healthkit"))
			return pev->health < pev->max_health;
		if (std::strncmp(szClassname, "item_armor", 10) == 0)
			return pev->armorvalue < 100;
		if (FStrEq(szClassname, "item_tfgoal"))
			return true;
	}
	break;
	default:
		return false;
	}

	return false;
}

bool CBot::Touch(edict_t* pentTouched)
{
	const entvars_t* pentTouchedpev = &pentTouched->v;

	char* szClassname = const_cast<char*>(STRING(pentTouched->v.classname));





















	if (pentTouched->v.solid == SOLID_TRIGGER)
	{
		if (std::strcmp(szClassname, "item_longjump") == 0 ||
			std::strcmp(szClassname, "item_ctflongjump") == 0)
			m_bHasLongJump = true;
		else if (!m_bHasFlag && std::strcmp(szClassname, "item_tfgoal") == 0)
			m_bHasFlag = true;
		else if (!m_bHasFlag && std::strcmp(szClassname, "item_ctfflag") == 0)
		{
			m_bHasFlag = true;
#ifdef RCBOT_META_BUILD
			MDLL_Touch(pentTouched, m_pEdict);
#else
			extern DLL_FUNCTIONS other_gFunctionTable;

			(*other_gFunctionTable.pfnTouch)(pentTouched, m_pEdict);
#endif
			if (pentTouched->v.owner == m_pEdict)
			{
				m_Tasks.FlushTasks();
				m_bHasFlag = true;
				m_stBotPaths.Destroy();

				m_pFlag = pentTouched;
			}

			return true;
		}
	}

	if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_TOUCH_LEVEL))
		DebugMessage(BOT_DEBUG_TOUCH_LEVEL, nullptr, 0, "Touch() %s touched %s", m_szBotName, szClassname);

	if (m_pPickupEntity == pentTouched)
	{
		if ((m_CurrentTask = m_Tasks.CurrentTask()) != nullptr)
		{
			if (m_CurrentTask->Task() == BOT_TASK_PICKUP_ITEM &&
				m_CurrentTask->TaskEdict() == m_pPickupEntity)
			{
				m_Tasks.FinishedCurrentTask();
			}
		}

		m_fPickupItemTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);

		m_pPickupEntity = nullptr;

		return false;
	}

	if (pentTouched->v.solid != SOLID_TRIGGER)
	{
		constexpr bool bIsMoving = false;
		const bool bIsDoor = std::strncmp(szClassname, "func_door", 9) == 0 || std::strncmp(szClassname, "func_plat", 9) == 0;

		if (bIsDoor)
		{
			if (bIsMoving == BotFunc_EntityIsMoving(pentTouchedpev))
				m_fLastSeeWaypoint = 0;
		}

		const bool bUsingLift = m_Tasks.HasSchedule(BOT_SCHED_USE_LIFT);

		if (bIsDoor && m_iCurrentWaypointIndex != -1)
		{
			if (pentTouched->v.movedir.z && !NavIsLift(pentTouched))
			{
				if (WaypointOrigin(m_iCurrentWaypointIndex).z > GetGunPosition().z + MAX_JUMP_HEIGHT || !FVisible(m_vMoveToVector))
				{
					if (edict_t* pBestTarget = BotFunc_FindNearestButton(pev->origin, &pentTouched->v))
					{
						const int iNewScheduleId = m_Tasks.GetNewScheduleId();

						if constexpr (false)
						{
							m_Tasks.FinishSchedule(BOT_SCHED_USE_LIFT);
						}
						else if (!bUsingLift)
						{
							AddPriorityTask(CBotTask(BOT_TASK_USE, iNewScheduleId, pBestTarget));
							AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pBestTarget));
							m_Tasks.GiveSchedIdDescription(iNewScheduleId, BOT_SCHED_USE_LIFT);
							m_Tasks.SetTimeToCompleteSchedule(iNewScheduleId, RANDOM_FLOAT(10.0f, 15.0f));
						}
					}
					else
					{
						const float fRange = pentTouched->v.size.Length2D();

						const int iWpt = WaypointFindNearestGoal(GetGunPosition(), m_pEdict, fRange, -1, W_FL_LIFT, &m_FailedGoals);

						if (iWpt != -1)
						{
							char* szClassnames[3] = { "func_button","button_target","func_rot_button" };

							if (edict_t* pButton = UTIL_FindNearestEntity(szClassnames, 3, WaypointOrigin(iWpt), fRange, true))
							{
								const int iScheduleId = m_Tasks.GetNewScheduleId();

								const CBotTask* pCurrentTask = m_Tasks.CurrentTask();
								CBotTask CurrentTask = CBotTask(BOT_TASK_NONE);

								if (pCurrentTask)
									CurrentTask = *pCurrentTask;

								m_Tasks.FlushTasks();

								AddTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, pButton));
								AddTask(CBotTask(BOT_TASK_USE, iScheduleId, pButton));

								if (CurrentTask.Task() != BOT_TASK_NONE)
									AddTask(CurrentTask);

								m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_USE_LIFT);
							}
						}
					}
				}
			}
		}

		if (bIsDoor)
		{
			if constexpr (false)
			{
				bool bWait = true;

				if (m_iCurrentWaypointIndex != -1)
				{
					if (FVisible(WaypointOrigin(m_iCurrentWaypointIndex)))
					{
						float fZcomp = m_vMoveToVector.z - pev->origin.z;

						if (fZcomp < 0)
							fZcomp = -fZcomp;

						bWait = fZcomp >= 36;
					}
				}

				if (bWait)
				{
					if ((EntityOrigin(pentTouched) - pev->origin).Length2D() > pentTouchedpev->size.Length2D() / 3)
					{
						const Vector vPentOrigin = EntityOrigin(pentTouched);
						SetMoveVector(vPentOrigin);
					}
					else
					{
						StopMoving();
					}
				}
			}
			else
			{
				if (gBotGlobals.IsMod(MOD_DMC) && (pentTouched->v.health > 0 || pentTouched->v.spawnflags & 256))
				{
					const Vector vOrigin = EntityOrigin(pentTouched);

					if (vOrigin.z > pev->absmin.z + 16)
					{
						const CBotTask UseTask = CBotTask(BOT_TASK_USE, 0, pentTouched, -1);

						if (!m_Tasks.HasTask(UseTask))
							AddPriorityTask(UseTask);
					}
				}
			}
		}
	}





	return false;
}

bool BotFunc_EntityIsMoving(const entvars_t* pev)
{
	const Vector velocity = pev->velocity;
	const Vector avelocity = pev->avelocity;

	return velocity.x || velocity.y || velocity.z ||
		avelocity.x || avelocity.y || avelocity.z;
}

void CBot::Blocked(const edict_t* pentBlocked)
{
	char* szClassname = const_cast<char*>(STRING(pentBlocked->v.classname));

	const entvars_t* pentBlockedpev = &pentBlocked->v;

	if (pentBlockedpev->flags & FL_WORLDBRUSH && pentBlockedpev->velocity.z)
	{
		this->m_bKill = true;
	}

	if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_BLOCK_LEVEL))
		DebugMessage(BOT_DEBUG_BLOCK_LEVEL, nullptr, 0, "Block() %s blocked by %s", szClassname, m_szBotName);
}




bool CBot::hasBlink() const
{
	return m_Weapons.HasWeapon(m_pEdict, static_cast<int>(NSWeapon::BLINK));
}

void CBot::RunPlayerMove()
{
	UpdateMsec();

	constexpr int MIN_MSEC_THRESHOLD = 10;

	if (m_iMsecVal < MIN_MSEC_THRESHOLD) {
		return;
	}

	m_fLastCallRunPlayerMove = gpGlobals->time;

	UTIL_FixAngles(&pev->angles);
	UTIL_FixAngles(&pev->v_angle);

	if (m_iCurrentWaypointFlags & W_FL_STAY_NEAR)
	{
		m_fIdealMoveSpeed = m_fMaxSpeed / 2;
	}
	else
		m_fIdealMoveSpeed = m_fMaxSpeed;

	if ((!IsSkulk() && m_iCurrentWaypointFlags & W_FL_CROUCH) || (m_fStartDuckTime <= gpGlobals->time && m_fEndDuckTime > gpGlobals->time))
	{
		Duck();
	}

	if (m_fStartJumpTime <= gpGlobals->time && m_fEndJumpTime > gpGlobals->time) {
		Jump();
	}

	if (gBotGlobals.IsMod(MOD_AHL) && (pev->button & IN_JUMP) && (pev->button & IN_DUCK))
	{
		pev->button &= ~IN_DUCK;
	}

	if (m_fHoldAttackTime > gpGlobals->time) {
		PrimaryAttack();
	}
















	NavFrame(this);
	if (pev->deadflag == DEAD_NO && (pev->waterlevel >= 2 || NavSwimming(this)))
	{
		m_pEnemy = nullptr;
		m_fHoldAttackTime = 0;
		pev->button &= ~(IN_ATTACK | IN_ATTACK2);
	}
	else
	{
		NavTrips(this);
		FightSwordChase(this);
		AttackFrame(this);
		FightRpgGuard(this);
		FightFrame(this);
		NavKeepMoving(this);
	}
	NavGuard(this);

	if (pev->deadflag == DEAD_NO && CVAR_GET_FLOAT("rcbot_freeze") != 0)
	{
		m_fMoveSpeed = m_fStrafeSpeed = m_fUpSpeed = 0;
		pev->button = 0;
		pev->impulse = 0;
	}

	(*g_engfuncs.pfnRunPlayerMove)(m_pEdict, pev->angles, m_fMoveSpeed, m_fStrafeSpeed, m_fUpSpeed, pev->button,
		pev->impulse, m_iMsecVal);

}

void CBot::ThrowGrenade(const edict_t* pEnemy, int preference, const bool bDontPrime)
{
	const float gren_speed = RANDOM_FLOAT(330.0f, 390.0f);
	const float dist = DistanceFromEdict(pEnemy);
	float ftime = dist / gren_speed;

	if (!bDontPrime && ftime > 3.909f)
		return;

	if (!bDontPrime)
	{
		ftime = std::max(ftime, 0.4f);

		ftime = 3.909f - ftime;
	}
	else
		ftime = 0.1f;

	m_fGrenadePrimeTime = gpGlobals->time + ftime;

	if (preference == 0)
		preference = RANDOM_LONG(1, 2);











	if (dist < 200.0f)
	{
		RunForCover(EntityOrigin(pEnemy), true);
	}
}

bool CBot::ThrowingGrenade() const
{
	return m_iGrenadeHolding && m_fGrenadePrimeTime > gpGlobals->time;
}

void CBot::UpdateMsec()
{
	float fMsec = (gpGlobals->time - m_fLastCallRunPlayerMove) * 1000.0f;
	fMsec = std::max(fMsec, 0.0f);
	fMsec = std::min(fMsec, 255.0f);
	m_iMsecVal = static_cast<unsigned char>(fMsec);

    m_iMsecVal = std::min(m_iMsecVal, static_cast<decltype(m_iMsecVal)>(255));
}

edict_t* CBot::FindEnemy()
{
	const edict_t* pOldEnemy = m_pEnemy;
	if (m_pEnemy && m_fNextGetEnemyTime < gpGlobals->time)
	{
		if (gBotGlobals.IsNS())
		{
			if (EntityIsAlienStruct(m_pEnemy) || EntityIsMarineStruct(m_pEnemy))
			{
				m_pEnemy = nullptr;

				m_fNextGetEnemyTime = gpGlobals->time + RANDOM_FLOAT(0.75f, 1.25f);
			}
		}
		else if (gBotGlobals.IsMod(MOD_TS))
		{
			m_pEnemy = nullptr;

			m_fNextGetEnemyTime = gpGlobals->time + RANDOM_FLOAT(0.75f, 1.25f);
		}
	}

	if (m_pEnemy == nullptr)
	{
		int iBestPriority = 0;

		float fBestFitness = 0;


		edict_t* pEntity;


		m_pVisibles->resetIter();

		while ((pEntity = m_pVisibles->nextVisible()) != nullptr)
		{

			if (pEntity == pOldEnemy)
				continue;

			if (IsEnemy(pEntity))
			{
				const float fDistance = DistanceFromEdict(pEntity);


















				int iPriority = 10;

				const entvars_t* pEnemypev = &pEntity->v;

				CBotReputation* pRep = nullptr;

				if (pEnemypev->flags & FL_CLIENT)
				{
					if (const CClient* pEnemyClient = gBotGlobals.m_Clients.GetClientByEdict(pEntity))
					{
						pRep = this->m_Profile.m_Rep.GetRep(pEnemyClient->GetPlayerRepId());

						if (pRep)
						{
							const int iRep = pRep->CurrentRep();

							iPriority = BOT_MAX_REP - iRep;
						}
					}
				}

				const float fFitness = fDistance + pEnemypev->velocity.Length();

				const char* szClassname = const_cast<char*>(STRING(pEnemypev->classname));

				if (std::strcmp("func_breakable", szClassname) == 0)
				{
					iPriority = 5;
				}

				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
					if (EntityIsAlienStruct(pEntity))
					{
						if (pEntity->v.iuser3 == AVH_USER3_HIVE)
							iPriority = 11;
						else
							iPriority = 8;
					}
					else if (EntityIsMarineStruct(pEntity))
						iPriority = 8;
					break;



















				default:
					break;
				}

				if (iPriority >= iBestPriority && (!m_pEnemy || fFitness < fBestFitness))
				{
					m_pEnemy = pEntity;
					fBestFitness = fFitness;
					m_pEnemyRep = pRep;

					iBestPriority = iPriority;
				}
			}
		}

		if (m_pEnemy)
		{
			m_Tasks.RemoveSimilarTask(BOT_TASK_NORMAL_ATTACK);
			AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, m_Tasks.GetNewScheduleId(), m_pEnemy));

			EnemyFound(m_pEnemy);
		}
	}
























	return m_pEnemy;
}

bool EntityIsMarine(edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_MARINE_PLAYER:
		return true;
	default:
		break;
	}

	return EntityIsMarineStruct(pEdict);
}

bool EntityIsMarineStruct(const edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_COMMANDER_STATION:
	case AVH_USER3_TURRET_FACTORY:
	case AVH_USER3_ARMORY:
	case AVH_USER3_ADVANCED_ARMORY:
	case AVH_USER3_ARMSLAB:
	case AVH_USER3_PROTOTYPE_LAB:
	case AVH_USER3_OBSERVATORY:
	case AVH_USER3_CHEMLAB:
	case AVH_USER3_MEDLAB:
	case AVH_USER3_NUKEPLANT:
	case AVH_USER3_TURRET:
	case AVH_USER3_SIEGETURRET:
	case AVH_USER3_RESTOWER:
	case AVH_USER3_PLACEHOLDER:
	case AVH_USER3_INFANTRYPORTAL:
	case AVH_USER3_NUKE:
	case AVH_USER3_PHASEGATE:
	case AVH_USER3_ADVANCED_TURRET_FACTORY:
		return true;
	default:
		break;
	}

	return false;
}

bool EntityIsAlien(edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_ALIEN_PLAYER1:
	case AVH_USER3_ALIEN_PLAYER2:
	case AVH_USER3_ALIEN_PLAYER3:
	case AVH_USER3_ALIEN_PLAYER4:
	case AVH_USER3_ALIEN_PLAYER5:
	case AVH_USER3_ALIEN_EMBRYO:
		return true;
	default:
		break;
	}
	return EntityIsAlienStruct(pEdict);
}

bool EntityIsAlienStruct(const edict_t* pEdict)
{
	switch (pEdict->v.iuser3)
	{
	case AVH_USER3_HIVE:
	case AVH_USER3_DEFENSE_CHAMBER:
	case AVH_USER3_MOVEMENT_CHAMBER:
	case AVH_USER3_OFFENSE_CHAMBER:
	case AVH_USER3_SENSORY_CHAMBER:
	case AVH_USER3_ALIENRESTOWER:
	{
		return true;
	}
	default:
		break;
	}
	return false;
}

bool CBot::IsEnemy(edict_t* pEntity)
{

	if (pEntity == m_pEdict)
		return false;

	if (pEntity->v.takedamage == DAMAGE_NO)
		return false;

	if (pEntity->v.effects & EF_NODRAW)
		return false;

	if (!FightMayShoot(pev, pEntity))
		return false;
	if (!(pEntity->v.flags & FL_CLIENT))
		return true;

	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_HL_RALLY:
		return false;
	case MOD_NS:
	{
		const int iBestWeaponId = m_Weapons.GetBestWeaponId(this, pEntity);

		if (iBestWeaponId <= 0)
			return false;

		if (pEntity->v.iuser3 == AVH_USER3_BREAKABLE)
		{
			const CBotWeapon* pBestWeapon = m_Weapons.GetWeapon(iBestWeaponId);

			if (pBestWeapon)
			{
				if (pBestWeapon->IsMelee())
				{
					if (EntityOrigin(pEntity).z > pev->origin.z + MAX_JUMP_HEIGHT)
						return false;
				}
			}

			return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
		}

		if (!EntityIsAlive(pEntity))
			return false;

		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ABNORMAL_GAME))
		{
			return (EntityIsMarine(pEntity) || EntityIsAlien(pEntity)) && (pEntity->v.team && pEntity->v.team != pev->team);
		}

		if (IsAlien())
		{
			return EntityIsMarine(pEntity);
		}
		else if (IsMarine())
		{
			if (EntityIsAlien(pEntity))
			{
				if (!(pEntity->v.iuser4 & MASK_VIS_SIGHTED))
					return false;
				if (pEntity->v.iuser4 & MASK_VIS_DETECTED)
				{
				}
				return true;
			}
		}
	}

	break;
	case MOD_DMC:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT)
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_BUMPERCARS:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_MONSTER && !std::strcmp("monster_human_grunt", STRING(pEntity->v.classname)))
			return true;

		return pEntity->v.flags & FL_CLIENT;
	case MOD_TS:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
		{
			if (gBotGlobals.isMapType(NON_TS_TEAMPLAY) || gBotGlobals.m_bTeamPlay)
			{
				char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
				char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);
				char model1[64];
				char model2[64];

				std::strcpy(model1, g_engfuncs.pfnInfoKeyValue(infobuffer1, "model"));
				std::strcpy(model2, g_engfuncs.pfnInfoKeyValue(infobuffer2, "model"));

				return std::strcmp(model1, model2) != 0;
			}

			return true;
		}
		else
		{
			const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				edict_t* pPlayer = nullptr;
				const Vector origin = EntityOrigin(pEntity);

				while ((pPlayer = UTIL_FindEntityInSphere(pPlayer, origin, 200)) != nullptr)
				{
					if (pPlayer->v.flags & FL_CLIENT)
					{
						if (pPlayer == m_pEdict)
						{
							if (DistanceFrom(origin) < 80)
								break;
						}
						else
							break;
					}
				}

				return (m_iTS_State != TS_State_Stunt && pPlayer == m_pEdict || pPlayer != m_pEdict && pPlayer != nullptr &&
					IsInVisibleList(pPlayer) && IsEnemy(pPlayer)) && BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		break;
	case MOD_RC:
	case MOD_RC2:
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
			return true;

		if (pEntity->v.flags & FL_MONSTER)
		{
			const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

			if (FStrEq(szClassname, "monster_barney"))
				return false;
			if (FStrEq(szClassname, "monster_scientist"))
				return false;
			if (FStrEq(szClassname, "monster_gman"))
				return false;
			if (FStrEq(szClassname, "monster_furniture"))
				return false;
			if (FStrEq(szClassname, "monster_tentacle"))
				return false;

			return true;
		}
		break;

















































	case MOD_GEARBOX:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		if (!EntityIsAlive(pEntity))
			return false;
		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT &&
			(std::strncmp("op4ctf_", STRING(gpGlobals->mapname), 7) == 0 ||
				std::strncmp("op4cp_", STRING(gpGlobals->mapname), 6) == 0))
		{

			if (!std::strcmp(szClassname, "ctf_barney") || !std::strcmp(szClassname, "cl_suit") || !std::strcmp(szClassname, "ctf_gina") ||
				!std::strcmp(szClassname, "ctf_gordon") || !std::strcmp(szClassname, "otis") || !std::strcmp(szClassname, "ctf_scientist"))
			{
				return TEAM_BLACK_MESA;
			}
			if (!std::strcmp(szClassname, "beret") || !std::strcmp(szClassname, "drill") || !std::strcmp(szClassname, "grunt") ||
				!std::strcmp(szClassname, "recruit") || !std::strcmp(szClassname, "shephard") || !std::strcmp(szClassname, "tower"))
			{
				return TEAM_OPPOSING_FORCE;
			}
			return pEntity->v.flags & FL_CLIENT && GetTeam() != UTIL_GetTeam(pEntity);
		}
		if (pEntity->v.flags & FL_CLIENT)
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_HL_DM:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}

		if (!EntityIsAlive(pEntity))
			return false;
		if (!gBotGlobals.m_bTeamPlay)
			return pEntity->v.flags & FL_CLIENT;
		if (pEntity->v.flags & FL_CLIENT)
		{
			char* infobuffer1 = (*g_engfuncs.pfnGetInfoKeyBuffer)(m_pEdict);
			char* infobuffer2 = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);

			const char* model1 = g_engfuncs.pfnInfoKeyValue(infobuffer1, "model");
			const char* model2 = g_engfuncs.pfnInfoKeyValue(infobuffer2, "model");

			return !FStrEq(model1, model2);
		}
	}
	break;
	case MOD_BG:
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		if (!HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
		{
			if (std::strcmp(szClassname, "func_breakable") == 0)
			{
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);
			}
		}
		return pEntity->v.flags & FL_CLIENT && GetTeam() != UTIL_GetTeam(pEntity);
	}
	case MOD_WW:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		if (pEntity->v.flags & FL_CLIENT)
		{
			if (!gBotGlobals.m_bTeamPlay)
				return true;

			const int player_team = UTIL_GetTeam(pEntity);
			const int bot_team = GetTeam();

			if (bot_team == player_team)
				return false;

			if (pEntity->v.playerclass == WWCLASS_ICE)
			{
				if (pEntity->v.rendermode == kRenderTransColor && pEntity->v.renderamt >= 240.0f)
					return false;

				if (pEntity->v.skin == pev->skin)
					return false;
			}

			return true;
		}

		if (pEntity->v.flags & FL_MONSTER)
		{
			if (gBotGlobals.m_bTeamPlay)
			{
				const int monster_team = UTIL_GetTeam(pEntity);
				const int bot_team = GetTeam();

				if (bot_team == monster_team)
					return false;
			}
			return true;
		}
	}
	break;
	case MOD_SI:
	{
		if (!EntityIsAlive(pEntity))
			return false;

		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));

		if (pEntity->v.flags & FL_CLIENT)
		{
			const int bot_team = GetTeam();
			const int player_team = UTIL_GetTeam(pEntity);

			return bot_team != player_team && bot_team >= 0 && player_team >= 0;
		}

		if (FStrEq(szClassname, "monster_scientist"))
		{
			if (m_iSICarryType != SI_CARRY_NONE)
				return false;

			const int bot_team = GetTeam();
			const int sci_team = pEntity->v.team - 1;

			return sci_team >= 0 && sci_team != bot_team;
		}

		if (std::strcmp(szClassname, "func_breakable") == 0)
		{
			const int bot_team = GetTeam();
			const int ent_team = pEntity->v.team - 1;

			if (ent_team >= 0 && ent_team != bot_team)
				return BotFunc_BreakableIsEnemy(pEntity, m_pEdict);

			return false;
		}
	}
	break;




































































































	}

	return false;
}


bool BotFunc_IsLongRangeWeapon(const int iId)
{
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		switch (static_cast<int>(iId))
		{
		case static_cast<int>(NSWeapon::CLAWS):
		case static_cast<int>(NSWeapon::SPIT):
		case static_cast<int>(NSWeapon::SPIKE):
		case static_cast<int>(NSWeapon::BITE):
		case static_cast<int>(NSWeapon::BITE2):
		case static_cast<int>(NSWeapon::SWIPE):
			return false;
		case static_cast<int>(NSWeapon::PISTOL):
		case static_cast<int>(NSWeapon::MG):
		case static_cast<int>(NSWeapon::SONIC):
		case static_cast<int>(NSWeapon::HMG):
		case static_cast<int>(NSWeapon::GRENADE_GUN):
		case static_cast<int>(NSWeapon::SPORES):
		case static_cast<int>(NSWeapon::METABOLIZE):
		case static_cast<int>(NSWeapon::PARASITE):
		case static_cast<int>(NSWeapon::DIVINEWIND):
		case static_cast<int>(NSWeapon::LEAP):
		case static_cast<int>(NSWeapon::UMBRA):
		case static_cast<int>(NSWeapon::PRIMALSCREAM):
		case static_cast<int>(NSWeapon::BILEBOMB):
		case static_cast<int>(NSWeapon::ACIDROCKET):
		case static_cast<int>(NSWeapon::HEALINGSPRAY):
		case static_cast<int>(NSWeapon::GRENADE):
		case static_cast<int>(NSWeapon::STOMP):
		case static_cast<int>(NSWeapon::DEVOUR):
			return true;
		default:
			return false;
		}
	case MOD_SI:
		switch (static_cast<int>(iId))
		{
		case static_cast<int>(SIWeapon::BRIEFCASE):
		case static_cast<int>(SIWeapon::VOMIT):
			return false;
		case static_cast<int>(SIWeapon::COLT):
		case static_cast<int>(SIWeapon::SHOTGUN):
		case static_cast<int>(SIWeapon::TOMMYGUN):
		case static_cast<int>(SIWeapon::SNUZI):
		case static_cast<int>(SIWeapon::CROSSBOW):
		case static_cast<int>(SIWeapon::GAUSS):
		case static_cast<int>(SIWeapon::EMPCANNON):
		case static_cast<int>(SIWeapon::ROCKETPISTOL):
			return true;
		default:
			return false;
		}
	default:
		return false;
	}

}










bool EntityIsBuildable(const edict_t* pEdict)
{
	if (pEdict->v.iuser3 == AVH_USER3_HIVE)
		return false;

	return pEdict->v.iuser4 & MASK_BUILDABLE;
}

bool CBot::CanBuild(const edict_t* pEdict, int* metal)
{
	if (gBotGlobals.IsNS())
	{
		return EntityIsBuildable(pEdict);
	}






















	return true;
}

bool EntityIsAlive(const edict_t* pEdict)
{
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (pEdict->v.iuser3 == AVH_USER3_HIVE)
			return !UTIL_CanBuildHive(&pEdict->v);
		break;
	default:
		break;
	}

	return pEdict->v.deadflag == DEAD_NO &&
		pEdict->v.health > 0;
}

void BugMessage(edict_t* pEntity, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	BotMessage(pEntity, 0, "%s%s%s%s", "BUG: ", string, " Report bugs to : ", BOT_AUTHOR);

	UTIL_LogPrintf("%s%s%s%s", "BUG: ", string, " Report bugs to : ", BOT_AUTHOR);
}

void AssertMessage(const bool bAssert, char* fmt, ...)
{
	if (!bAssert)
	{
		va_list argptr;
		static char string[1024];

		va_start(argptr, fmt);
		vsnprintf(string, sizeof(string), fmt, argptr);
		va_end(argptr);

		BugMessage(nullptr, "Assertion Failed : %s", string);
	}
}

void DebugMessage(const int iDebugLevel, edict_t* pEntity, const int errorlevel, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];
	char szDebugMsg[32];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	switch (iDebugLevel)
	{
	case BOT_DEBUG_TOUCH_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:TOUCH]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_THINK_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:THINK]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_HEAR_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:HEAR]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_MESSAGE_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:MESSAGE]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_BLOCK_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:BLOCK]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_MOVE_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:MOVE]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_AIM_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:AIM]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_NAV_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:NAV]=>", BOT_DEBUG_TAG);
		break;
	case BOT_DEBUG_SEE_LEVEL:
		snprintf(szDebugMsg, sizeof(szDebugMsg), "%s:SEE]=>", BOT_DEBUG_TAG);
		break;
	}

	BotMessage(pEntity, errorlevel, "%s%s", szDebugMsg, string);
}

void BotPrintTalkMessage(const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	edict_t* pPlayer;

	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		const CClient* pClient = gBotGlobals.m_Clients.GetClientByIndex(i);

		if (!pClient->IsUsed())
			continue;

		if ((pPlayer = pClient->GetPlayer()) == nullptr)
			continue;

		BotPrintTalkMessageOne(pPlayer, string);
	}
}

void BotPrintTalkMessageOne(edict_t* pClient, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	if (pClient == nullptr)
		return;

	if (pClient->v.flags & FL_FAKECLIENT)
		return;

	ClientPrint(pClient, HUD_PRINTTALK, string);
}

void BotFile_Write(const char* string)
{
	auto fileDeleter = [](std::FILE* file) {
		if (file) {
			std::fclose(file);
		}
	};

	const std::unique_ptr<std::FILE, decltype(fileDeleter)> fp(std::fopen(BOT_CRASHLOG_FILE, "a"), fileDeleter);

	if (fp)
	{
		char time_str[512];
		const time_t ltime = std::time(nullptr);
		const tm* today = std::localtime(&ltime);

		std::strftime(time_str, sizeof(time_str), "%m/%d/%Y %H:%M:%S", today);
		std::fprintf(fp.get(), "%s => ", time_str);
		std::fprintf(fp.get(), "%s\n", string);
	}
}

void BotMessage(edict_t* pEntity, const int errorlevel, const char* fmt, ...)
{
	va_list argptr;
	static char string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	if (pEntity != nullptr)
	{
		if (IS_DEDICATED_SERVER())
		{
			std::printf("%s%s Message : %s\n", BOT_DBG_MSG_TAG, STRING(pEntity->v.netname), string);
		}

		if (!gBotGlobals.m_bNetMessageStarted)
		{
			ClientPrint(pEntity, HUD_PRINTCONSOLE, BOT_DBG_MSG_TAG);
			ClientPrint(pEntity, HUD_PRINTCONSOLE, string);
			ClientPrint(pEntity, HUD_PRINTCONSOLE, "\n");
		}
		else
			ALERT(at_console, string);
	}
	else
	{
		if (errorlevel)
		{
			switch (errorlevel)
			{
			case 1:
			{
				UTIL_LogPrintf("!!!!ERROR : %s%s\n", BOT_DBG_MSG_TAG, string);

				ALERT(at_console, BOT_DBG_MSG_TAG);

				BotFile_Write(string);
				ALERT(at_error, string);

#ifndef __linux__
				MessageBox(nullptr, string, "RCBot Error", MB_OK);
#endif
				std::exit(0);
			}
			case 2:
				UTIL_LogPrintf("!!!!ERROR : %s%s\n", BOT_DBG_MSG_TAG, string);

				ALERT(at_console, BOT_DBG_MSG_TAG);

				BotFile_Write(string);
				ALERT(at_error, string);

#ifndef __linux__
				MessageBox(nullptr, string, "RCBot Error", MB_OK);
#endif
				std::exit(0);

			default:
				ALERT(at_console, "BotMessage() : errorlevel invalid\n");
			}
		}
		else
		{
			g_engfuncs.pfnServerPrint(BOT_DBG_MSG_TAG);
			g_engfuncs.pfnServerPrint(string);
			g_engfuncs.pfnServerPrint("\n");











		}




	}
}

bool CBotTask::operator == (const CBotTask& Task) const
{
	return m_Task == Task.Task() &&
		m_iInfo == Task.TaskInt() &&
		m_fInfo == Task.TaskFloat() &&
		m_vInfo == Task.TaskVector() &&
		TaskEdict() == Task.TaskEdict();
}

bool EntityIsSelectable(const edict_t* pEdict)
{
	return pEdict->v.iuser4 & MASK_SELECTABLE;
}

bool EntityIsCommander(const edict_t* pEdict)
{
	return pEdict == gBotGlobals.GetCommander();
}

bool EntityIsWeldable(edict_t* pEntity)
{
	if (EntityIsBuildable(pEntity))
		return false;
	if (EntityIsAlien(pEntity))
		return false;
	if (pEntity->v.iuser3 == AVH_USER3_WELD)
	{
		if (pEntity->v.fuser1 != -1000.0f && pEntity->v.fuser2 != 1000.0f)
			return true;
	}
	if (!EntityIsSelectable(pEntity))
		return false;
	if (EntityIsMarineStruct(pEntity) && pEntity->v.fuser2 < 1000.0f)
		return true;
	if (pEntity->v.iuser3 == AVH_USER3_MARINE_PLAYER)
	{
		if (EntityIsCommander(pEntity))
			return false;

		return pEntity->v.velocity.Length() < 1 && EntityIsAlive(pEntity) && pEntity->v.armorvalue < UTIL_NS_GetMaxArmour(pEntity);
	}

	if (std::strcmp("team_webstrand", STRING(pEntity->v.classname)) == 0)
		return true;

	return false;
}

void CBot::HearSound(const eSoundType iSound, const Vector& vOrigin, edict_t* pEdict)
{
	CBotTask TaskToAdd = CBotTask(BOT_TASK_NONE);

	switch (iSound)
	{
	case SOUND_UNKNOWN:
		break;
	case SOUND_PLAYER_PAIN:
	{
		const CBotTask* currentTask = m_Tasks.CurrentTask();

		if (currentTask && currentTask->TaskEdict())
		{
			if (currentTask->TaskEdict() == pEdict)
				UpdateCondition(BOT_CONDITION_TASK_EDICT_PAIN);
		}
	}
	break;
	case SOUND_PLAYER:
		if (IsEnemy(pEdict) && !m_pEnemy)
		{
			if (!m_CurrentTask || m_CurrentTask->Task() != BOT_TASK_HUMAN_TOWER)
				TaskToAdd = CBotTask(BOT_TASK_LISTEN_TO_SOUND, m_Tasks.GetNewScheduleId(), nullptr, 0, 0, EntityOrigin(pEdict));
		}
		break;
	case SOUND_DOOR:
		break;
	case SOUND_WEAPON:
		break;
	case SOUND_FOLLOW:
	case SOUND_NEEDBACKUP:
		if (!m_stSquad && !IsEnemy(pEdict))
		{
			m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pEdict, m_pEdict);
			if (m_stSquad)
				TaskToAdd = CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), pEdict);
		}
		break;
	case SOUND_NEEDHEALTH:
	{
		if (pEdict && pEdict != m_pEdict && IsInVisibleList(pEdict))
		{
			if (!m_pEnemy && !m_Tasks.HasTask(CBotTask(BOT_TASK_HEAL_PLAYER, 0, pEdict)))
			{
				bool bCanHeal = false;

				if (gBotGlobals.IsNS())
				{
					bCanHeal = IsGorge() && HasWeapon(static_cast<int>(NSWeapon::HEALINGSPRAY));
				}











				if (bCanHeal)
				{
					const int iNewScheduleId = m_Tasks.GetNewScheduleId();

					AddPriorityTask(CBotTask(BOT_TASK_HEAL_PLAYER, iNewScheduleId, pEdict));
					AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, pEdict));

					break;
				}
			}
		}
	}
	break;
	case SOUND_TAKE_COVER:
	{
		if (pEdict && pEdict != m_pEdict && IsInVisibleList(pEdict))
		{
			if (!m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER))
			{
				RunForCover(vOrigin);
				break;
			}
		}
	}
	break;
	case SOUND_NEEDAMMO:
		break;
	case SOUND_COVERING:
		break;
	case SOUND_TAUNT:
		break;
	case SOUND_INPOSITION:
		break;
	case SOUND_INCOMING:
		if (!IsEnemy(pEdict))
		{
			if (gBotGlobals.m_iCurrentMod != MOD_NS || !IsGorge())
				TaskToAdd = CBotTask(BOT_TASK_FIND_PATH, m_Tasks.GetNewScheduleId(), pEdict);
		}
		break;
	case SOUND_MOVEOUT:
		break;
	case SOUND_ALLCLEAR:
		break;
	case SOUND_HUD:
		break;
	case SOUND_BUTTON:
		break;
	case SOUND_TURRETS:
		break;
	case SOUND_MISC:
		break;
	case SOUND_ATTACK:
		break;
	case SOUND_BUILDINGHERE:
		break;
	}

	if (TaskToAdd.Task() != BOT_TASK_NONE)
		AddPriorityTask(TaskToAdd);
}

edict_t* BotFunc_FindNearestButton(const Vector& vOrigin, const entvars_t* pDoor, Vector* vFoundOrigin)
{
	float fNearest = 0.0f;

	edict_t* pBestTarget = nullptr;

	const char* szTargetname = const_cast<char*>(STRING(pDoor->targetname));

	TraceResult tr;

	edict_t* pTarget = gBotGlobals.m_Masters.GetButtonForEntity(ENT(pDoor), vOrigin);

	if (pTarget)
		return pTarget;

	while ((pTarget = UTIL_FindEntityByString(pTarget, "target", szTargetname)) != nullptr)
	{
		Vector vEntityOrigin = EntityOrigin(pTarget);

		const float fDist = (vEntityOrigin - vOrigin).Length();

		if (pBestTarget == nullptr || fDist < fNearest)
		{
			if (pTarget->v.solid != SOLID_TRIGGER)
			{
				UTIL_TraceLine(vOrigin, vEntityOrigin, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist;

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin;

					break;
				}

				UTIL_TraceLine(vOrigin, vEntityOrigin + pTarget->v.size, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist;

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin + pTarget->v.size;

					break;
				}

				UTIL_TraceLine(vOrigin, vEntityOrigin - pTarget->v.size, ignore_monsters, nullptr, &tr);

				if (tr.pHit == pTarget || tr.flFraction >= 1.0f)
				{
					pBestTarget = pTarget;
					fNearest = fDist;

					if (vFoundOrigin)
						*vFoundOrigin = vEntityOrigin - pTarget->v.size;

					break;
				}
			}
			else
			{
				pBestTarget = pTarget;
				fNearest = fDist;
			}
		}
	}

	if (pBestTarget)
	{
		if (!UTIL_IsButton(pBestTarget))
			return nullptr;
	}

	return pBestTarget;
}

bool CBot::SentryNeedsRepaired() const
{
	if (const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(m_pEdict))
	{
		const edict_t* pSentry = pClient->getTFCSentry();

		if (pSentry == nullptr)
		{
			return false;
		}

		return pSentry->v.health < pSentry->v.max_health * 0.75f;
	}
	return false;
}

bool CBot::HasUpgraded(const int iUpgrade) const
{
	switch (iUpgrade)
	{
	case BOT_UPGRADE_DEF:
		return pev->iuser4 & MASK_UPGRADE_1 ||
			pev->iuser4 & MASK_UPGRADE_2 ||
			pev->iuser4 & MASK_UPGRADE_3;
	case BOT_UPGRADE_SEN:
		return pev->iuser4 & MASK_UPGRADE_4 ||
			pev->iuser4 & MASK_UPGRADE_5 ||
			pev->iuser4 & MASK_UPGRADE_6;
	case BOT_UPGRADE_MOV:
		return pev->iuser4 & MASK_UPGRADE_7 ||
			pev->iuser4 & MASK_UPGRADE_8 ||
			pev->iuser4 & MASK_UPGRADE_9;
	default:
		break;
	}

	return false;
}

void CBot::DuckAndJump()
{
	m_fStartJumpTime = gpGlobals->time + 0.1f;
	m_fEndJumpTime = gpGlobals->time + 0.2f;

	m_fStartDuckTime = gpGlobals->time;
	m_fEndDuckTime = gpGlobals->time + 0.2f;
}

void CBot::JumpAndDuck()
{
	if (m_fEndJumpTime < gpGlobals->time)
	{





		m_fStartJumpTime = gpGlobals->time;
		m_fEndJumpTime = gpGlobals->time + 0.1f;
	}
	if (m_fEndDuckTime < gpGlobals->time)
	{
		m_fStartDuckTime = gpGlobals->time + 0.1f;
		m_fEndDuckTime = gpGlobals->time + 0.7f;
	}
}

bool CBot::HasVisitedResourceTower(const edict_t* pEdict) const
{
	const int iMax = m_iVisitedFuncResources;

	for (int i = 0; i < iMax; i++)
	{
		if (m_pVisitedFuncResources[i] == pEdict)
			return true;
	}

	return false;
}

void CBot::AddVisitedResourceTower(edict_t* pEdict)
{
	for (int i = 0; i < m_iVisitedFuncResources; i++)
	{
		if (m_pVisitedFuncResources[i] == pEdict)
		{
			return;
		}
	}

	if (m_iVisitedFuncResources < MAX_REMEMBER_POSITIONS)
	{
		m_pVisitedFuncResources[m_iVisitedFuncResources++] = pEdict;
	}
	else
	{
		const int randomIndex = RANDOM_LONG(0, MAX_REMEMBER_POSITIONS - 1);
		m_pVisitedFuncResources[randomIndex] = pEdict;
	}
}

void CBot::RememberPosition(const Vector& vOrigin, edict_t* pEntity, const int flags)
{
	m_vRememberedPositions.addPosition(vOrigin, pEntity, flags, pev->origin);
}

void CBot::AddTask(const CBotTask& Task)
{
	m_Tasks.AddTaskToEnd(Task);
}

void CBot::AddPriorityTask(const CBotTask& Task)
{
	m_Tasks.RemovePaths();
	m_Tasks.AddTaskToFront(Task);
}

void CBot::StopMoving()
{
	m_bMoveToIsValid = false;
}

void CBot::SetMoveVector(const Vector& vOrigin)
{
	m_vMoveToVector = vOrigin;
	m_bMoveToIsValid = true;
}

int BotFunc_GetBitSetOf(const int iId)
{
	int weapon_index = 0;
	int value = iId;

	while (value)
	{
		weapon_index++;
		value = value >> 1;
	}

	return weapon_index;
}

bool CBot::HasWeapon(const int iWeapon) const
{

	if (gBotGlobals.IsMod(MOD_TS))
	{
		const CBotWeapon* pWeapon = m_Weapons.GetWeapon(iWeapon);
		return pWeapon && pWeapon->HasWeapon(m_pEdict);
	}

	if (iWeapon >= 0 && iWeapon < 32)
	{
		return (m_iBotWeapons & (1 << iWeapon)) != 0;
	}

	return false;
}

void CBotSquads::ChangeLeader(CBotSquad* theSquad)
{
	theSquad->ChangeLeader();

	if (theSquad->IsLeader(nullptr))
	{
		for (CBot& m_Bot : gBotGlobals.m_Bots)
		{
			CBot* pBot = &m_Bot;

			if (pBot->InSquad(theSquad))
			{
				pBot->ClearSquad();
			}
		}

		m_theSquads.Remove(theSquad);
	}
}

Vector CBotSquad::GetFormationVector(edict_t* pEdict) const
{
	Vector vBase = Vector(0, 0, 0);

	edict_t* pLeader = GetLeader();

	const int iPosition = GetFormationPosition(pEdict);
	const Vector vLeaderOrigin = EntityOrigin(pLeader);

	const int iMod = iPosition % 2;

	UTIL_MakeVectors(m_vLeaderAngle);

	switch (m_theDesiredFormation)
	{
	case SQUAD_FORM_NONE:
	{
		break;
	}
	case SQUAD_FORM_VEE:
	{
		if (iMod)
			vBase = gpGlobals->v_forward - gpGlobals->v_right;
		else
			vBase = gpGlobals->v_forward + gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_WEDGE:
	{
		if (iMod)
			vBase = -(gpGlobals->v_forward - gpGlobals->v_right);
		else
			vBase = -(gpGlobals->v_forward + gpGlobals->v_right);
	}
	break;
	case SQUAD_FORM_LINE:
	{

		if (iMod)
			vBase = gpGlobals->v_right;
		else
			vBase = -gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_COLUMN:
	{
		vBase = -gpGlobals->v_forward;
	}
	break;
	case SQUAD_FORM_ECH_LEFT:
	{
		vBase = -gpGlobals->v_forward - gpGlobals->v_right;
	}
	break;
	case SQUAD_FORM_ECH_RIGHT:
	{
		vBase = -gpGlobals->v_forward + gpGlobals->v_right;
	}
	break;
	}

	vBase = vBase * m_fDesiredSpread * static_cast<float>(iPosition);

	TraceResult tr;

	UTIL_TraceLine(vLeaderOrigin, vLeaderOrigin + vBase, ignore_monsters, dont_ignore_glass, pLeader, &tr);

	vBase = tr.vecEndPos;

	if (tr.flFraction < 1.0f)
	{
		const float fDist = vBase.Length();
		vBase = vBase.Normalize();

		vBase = vBase * (fDist - 32);
	}

	return vBase;
}

CBotSquad* CBotSquads::AddSquadMember(edict_t* pLeader, edict_t* pMember)
{
	dataStack<CBotSquad*> tempStack = m_theSquads;
	CBotSquad* theSquad;
	CBot* pBot;

	char msg[120];

	if (!pLeader)
		return nullptr;

	if (UTIL_GetTeam(pLeader) != UTIL_GetTeam(pMember))
		return nullptr;

	if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pLeader))
	{
		pClient->AddNewToolTip(BOT_TOOL_TIP_SQUAD_HELP);
	}

	snprintf(msg, sizeof(msg), "%s %s has joined your squad", BOT_DBG_MSG_TAG, STRING(pMember->v.netname));
	ClientPrint(pLeader, HUD_PRINTTALK, msg);

	while (!tempStack.IsEmpty())
	{
		theSquad = tempStack.ChooseFromStack();

		if (theSquad->IsLeader(pLeader) || theSquad->IsMember(pLeader)) {
			theSquad->AddMember(pMember);
			tempStack.Init();
			return theSquad;
		}
	}


	theSquad = new CBotSquad(pLeader, pMember);

	m_theSquads.Push(theSquad);

	if ((pBot = UTIL_GetBotPointer(pLeader)) != nullptr)
	{
		pBot->SetSquad(theSquad);
	}

	return theSquad;
}

void CBot::AddToSquad(edict_t* pLeader)
{
	m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pLeader, m_pEdict);
	if (m_stSquad)
		AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, m_Tasks.GetNewScheduleId(), pLeader));
}

bool CBot::CanAddToSquad(edict_t* pLeader)
{
	return !m_stSquad && !IsEnemy(pLeader) && GetTeam() == UTIL_GetTeam(pLeader);
}

void CBotSquads::RemoveSquad(CBotSquad* pSquad)
{
	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (pBot->InSquad(pSquad))
			pBot->ClearSquad();
	}

	m_theSquads.Remove(pSquad);

	delete pSquad;
}

bool CBot::RemoveMySquad()
{
	if (!m_stSquad)
		return false;

	if (m_stSquad->IsLeader(m_pEdict))
	{
		gBotGlobals.m_Squads.RemoveSquad(m_stSquad);
		m_stSquad = nullptr;
		return true;
	}

	return false;
}

void CBot::FaceLadderWall() const
{
	TraceResult tr;
	const Vector v_src = pev->origin + pev->view_ofs;

	float f_min_dist = -1.0f;
	constexpr float EPSILON = 1e-6f;

	Vector v_best_plane_normal;

	for (int i = 0; i < 4; ++i)
	{
		constexpr float TRACE_DISTANCE = 32.0f;
		Vector v_dir;

		switch (i)
		{
		case 0: v_dir = gpGlobals->v_forward; break;
		case 1: v_dir = -gpGlobals->v_forward; break;
		case 2: v_dir = gpGlobals->v_right; break;
		case 3: v_dir = -gpGlobals->v_right; break;
		}
		Vector v_dest = v_src + v_dir * TRACE_DISTANCE;
		UTIL_TraceLine(v_src, v_dest, dont_ignore_monsters, pev->pContainingEntity, &tr);

		if (tr.flFraction < 1.0f && tr.pHit && std::strcmp("func_wall", STRING(tr.pHit->v.classname)) == 0)
		{
			const float f_dist = (tr.vecEndPos - v_src).Length();
			if (std::fabs(f_min_dist - (-1.0f)) < EPSILON || f_dist < f_min_dist)
			{
				f_min_dist = f_dist;
				v_best_plane_normal = tr.vecPlaneNormal;
			}
		}
	}

	if (std::fabs(f_min_dist - (-1.0f)) > EPSILON)
	{
		constexpr float FLIP_ANGLE = 180.0f;

		Vector view_angles = UTIL_VecToAngles(v_best_plane_normal);
		view_angles.y += FLIP_ANGLE;
		pev->ideal_yaw = view_angles.y;
		UTIL_FixFloatAngle(&pev->ideal_yaw);
	}
	else
	{
		pev->ideal_yaw = pev->v_angle.y;
		UTIL_FixFloatAngle(&pev->ideal_yaw);
	}
}

void CBot::BotOnLadder()
{
	if (m_siLadderDir == LADDER_UNKNOWN)
	{
		FaceLadderWall();
	}


	if (m_siLadderDir == LADDER_UP)
	{
		pev->v_angle.x = -80.0f;

	}
	else if (m_siLadderDir == LADDER_DOWN)
	{
		pev->v_angle.x = 80.0f;

	}
	else
	{
		pev->v_angle.x = -80.0f;
		m_siLadderDir = LADDER_UP;
	}

	pev->button |= IN_FORWARD;
}

eMasterType CMasterEntity::CanFire(edict_t* pActivator) const
{
	if (edict_t* pMaster = FIND_ENTITY_BY_TARGETNAME(nullptr, m_szMasterName))
	{
		if (CBaseEntity* pentMaster = static_cast<CBaseEntity*>(GET_PRIVATE(pMaster)))
		{
			if (CBaseEntity* pentActivator = static_cast<CBaseEntity*>(GET_PRIVATE(pActivator)))
			{
				if (!pentMaster->IsTriggered(pentActivator))
					return MASTER_NOT_TRIGGERED;

				return MASTER_TRIGGERED;
			}
		}
	}

	return MASTER_FAULT;
}

bool CBot::WantToFollowEnemy(const edict_t* pEnemy) const
{
	std::vector<ga_value> weights;














	weights.emplace_back(m_GASurvival->get(12));
	weights.emplace_back(m_GASurvival->get(13));
	weights.emplace_back(m_GASurvival->get(14));
	weights.emplace_back(m_GASurvival->get(15));

	std::vector<ga_value> inputs;

	dec_followEnemy->setWeights(weights);

	if (pEnemy == nullptr)
		return false;

	inputs.emplace_back(pev->health / pev->max_health);
	inputs.emplace_back(DistanceFromEdict(pEnemy) * 0.001f);
	inputs.emplace_back(pev->size.Length() / pEnemy->v.size.Length());

	dec_followEnemy->input(inputs);
	dec_followEnemy->execute();

	weights.clear();
	inputs.clear();


	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		if (IsGorge())
			return false;

		return true;




	case MOD_DMC:
		if (DMC_HasInvisibility() || DMC_HasInvulnerability())
			return true;
		break;















	}

	return pev->health > pev->max_health * 0.3f;
}

edict_t* CMasterEntity::FindButton(const Vector& vOrigin) const
{
	edict_t* pButton = nullptr;
	const edict_t* pStart = nullptr;


	edict_t* pNearestVis = nullptr;
	edict_t* pNearest = nullptr;

	float fNearestVisDist = 0.0f;
	float fNearestDist = 0.0f;

	TraceResult tr;

	while ((pButton = FIND_ENTITY_BY_TARGET(pButton, m_szMasterName)) != nullptr)
	{
		if (pStart == nullptr)
			pStart = pButton;
		else if (pButton == pStart)
			break;

		Vector vButtonOrigin = EntityOrigin(pButton);

		float fDist = (vOrigin - vButtonOrigin).Length();

		if (UTIL_IsButton(pButton))
		{
			UTIL_TraceLine(vOrigin, vButtonOrigin, ignore_monsters, dont_ignore_glass, nullptr, &tr);

			if (tr.flFraction >= 1.0f)
			{
				if (!pNearestVis || fDist < fNearestVisDist)
				{
					fNearestVisDist = fDist;
					pNearestVis = pButton;
				}
			}
			else
			{
				if (!pNearest || fDist < fNearestDist)
				{
					fNearestDist = fDist;
					pNearest = pButton;
				}
			}
		}
		else
		{
			const char* szRelayName = const_cast<char*>(STRING(pButton->v.targetname));

			edict_t* pButton2;
			const edict_t* pStart2 = nullptr;

			while ((pButton2 = FIND_ENTITY_BY_TARGET(pButton, szRelayName)) != nullptr)
			{
				if (pStart2 == nullptr)
					pStart2 = pButton2;
				else if (pButton2 == pStart2)
					break;

				vButtonOrigin = EntityOrigin(pButton2);

				fDist = (vOrigin - vButtonOrigin).Length();

				if (UTIL_IsButton(pButton2))
				{
					UTIL_TraceLine(vOrigin, vButtonOrigin, ignore_monsters, dont_ignore_glass, nullptr, &tr);

					if (tr.flFraction >= 1.0f)
					{
						if (!pNearestVis || fDist < fNearestVisDist)
						{
							fNearestVisDist = fDist;
							pNearestVis = pButton2;
						}
					}
					else
					{
						if (!pNearest || fDist < fNearestDist)
						{
							fNearestDist = fDist;
							pNearest = pButton2;
						}
					}
				}
			}
		}
	}

	if (pNearestVis)
		return pNearestVis;

	return pNearest;
}

edict_t* CBot::PlayerStandingOnMe() const
{
	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;

		if (!*STRING(pPlayer->v.netname))
			continue;

		if (pPlayer->v.groundentity == m_pEdict)
			return pPlayer;
	}

	return nullptr;
}

edict_t* CBot::StandingOnPlayer() const
{
	if (edict_t* pStandingOn = pev->groundentity)
	{
		if (pStandingOn->v.flags & FL_CLIENT)
			return pStandingOn;
	}

	return nullptr;
}

void BotFunc_MakeSquad(CClient* pClient)
{
	edict_t* pEntity = pClient->GetPlayer();

	if (pEntity == nullptr)
		return;

	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (!pBot->IsUsed())
			continue;
		if (pBot->DistanceFromEdict(pEntity) > 512)
			continue;

		if (pBot->CanAddToSquad(pEntity))
		{
			pBot->AddToSquad(pEntity);
		}
	}
}

void CBotSquad::ReturnAllToFormation()
{
	dataStack<MyEHandle> tempStack = this->m_theSquad;

	while (!tempStack.IsEmpty())
	{
		const edict_t* pMember = tempStack.ChooseFromStack().Get();

		if (pMember->v.flags & FL_FAKECLIENT)
		{
			if (CBot* pBot = UTIL_GetBotPointer(pMember))
			{
				pBot->m_Tasks.FlushTasks();
				pBot->AddPriorityTask(CBotTask(BOT_TASK_FOLLOW_LEADER, pBot->m_Tasks.GetNewScheduleId()));
				pBot->SetSquad(this);
			}
		}
	}
}

bool BotFunc_BreakableIsEnemy(const edict_t* pBreakable, const edict_t* pEdict)
{
	const entvars_t* pEnemypev = &pBreakable->v;
	if (!(pEnemypev->flags & FL_WORLDBRUSH) && !(pEnemypev->spawnflags & SF_BREAK_TRIGGER_ONLY))
	{
		const Vector* vSize = &pEnemypev->size;
		const Vector* vMySize = &pEdict->v.size;

		if (*STRING(pEnemypev->target) ||
			vSize->x >= vMySize->x ||
			vSize->y >= vMySize->y ||
			vSize->z >= vMySize->z / 2)
		{
			return pEnemypev->health < 1000 && !(pEnemypev->effects & EF_NODRAW);
		}
	}

	return false;
}

edict_t* BotFunc_FindRandomEntity(const char* szClassname)
{
	dataUnconstArray<edict_t*> theEntities;

	edict_t* pEntity = nullptr;

	while ((pEntity = UTIL_FindEntityByClassname(pEntity, szClassname)) != nullptr)
	{
		theEntities.Add(pEntity);
	}

	if (theEntities.IsEmpty())
		return nullptr;

	pEntity = theEntities.Random();

	theEntities.Clear();

	return pEntity;
}

bool BotFunc_GetStructuresToBuildForEntity(const AvHUser3 iBuildingType, int* iDefs, int* iOffs, int* iSens, int* iMovs)
{
	const CThingToBuild* theThingsToBuild = nullptr;

	switch (iBuildingType)
	{
	case AVH_USER3_HIVE:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forHive;
		break;
	case AVH_USER3_ALIENRESTOWER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forResTower;
		break;
	case AVH_USER3_OFFENSE_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forOffenseChamber;
		break;
	case AVH_USER3_DEFENSE_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forDefenseChamber;
		break;
	case AVH_USER3_MOVEMENT_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forMovementChamber;
		break;
	case AVH_USER3_SENSORY_CHAMBER:
		theThingsToBuild = &gBotGlobals.m_ThingsToBuild->m_forSensoryChamber;
		break;
	default:
		break;
	}

	if (theThingsToBuild)
		theThingsToBuild->GetThingsToBuild(iOffs, iDefs, iMovs, iSens);

	return *iOffs || *iDefs || *iSens || *iMovs;
}

void CBot::FlapWings()
{
	Jump();

	if (m_fEndJumpTime + m_pFlyGAVals->get(0) < gpGlobals->time)
	{
		m_fStartJumpTime = 0.0f;
		m_fEndJumpTime = gpGlobals->time + m_pFlyGAVals->get(1);
	}
}

int BotFunc_GetStructureForGorgeBuild(const entvars_t* pGorge, entvars_t* pEntitypev)
{
	int iDefs = 0;
	int iOffs = 0;
	int iMovs = 0;
	int iSens = 0;

	const AvHUser3 iBuildingType = static_cast<AvHUser3>(pEntitypev->iuser3);

	const Vector vOrigin = pEntitypev->origin;

	const float fRange = (vOrigin - pGorge->origin).Length2D();

	if (fRange > MAX_BUILD_RANGE)
		return 0;

	const bool bCanBuildNearby = BotFunc_GetStructuresToBuildForEntity(iBuildingType, &iDefs, &iOffs, &iSens, &iMovs);

	if (bCanBuildNearby)
	{
		if (pEntitypev->iuser3 == AVH_USER3_HIVE && UTIL_CanBuildHive(pEntitypev))
		{
			iDefs = iDefs / 2;
			iOffs = iOffs / 2;
			iMovs = iMovs / 2;
			iSens = iSens / 2;
		}
		UTIL_CountBuildingsInRange(pGorge->origin, fRange, &iDefs, &iOffs, &iSens, &iMovs);

		dataUnconstArray<int> iThingsToBuild;

		if (iOffs > 0)
		{
			while (iOffs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_OFFENSE_CHAMBER);
				iOffs--;
			}
		}
		if (gBotGlobals.m_bHasDefTech && iDefs > 0)
		{
			while (iDefs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_DEFENSE_CHAMBER);
				iDefs--;
			}
		}
		if (gBotGlobals.m_bHasMovTech && iMovs > 0)
		{
			while (iMovs > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_MOVEMENT_CHAMBER);
				iMovs--;
			}
		}
		if (gBotGlobals.m_bHasSensTech && iSens > 0)
		{
			while (iSens > 0)
			{
				iThingsToBuild.Add(ALIEN_BUILD_SENSORY_CHAMBER);
				iSens--;
			}
		}

		if (!iThingsToBuild.IsEmpty())
		{
			const int iToBuild = iThingsToBuild.Random();

			iThingsToBuild.Clear();

			return iToBuild;
		}
	}

	return 0;
}

void CBot::SayInPosition()
{
	if (!m_bSaidInPosition && m_fNextUseSayMessage < gpGlobals->time)
	{
		switch (gBotGlobals.m_iCurrentMod)
		{
		case MOD_NS:
			Impulse(SAYING_6);
			break;
		case MOD_AHL:
			break;
		default:
			FakeClientCommand(m_pEdict, "say_team \"In Position!\"");
			break;
		}

		m_bSaidInPosition = true;
		m_fNextUseSayMessage = gpGlobals->time + 5.0f;
	}
}





void CBot::RunForCover(const Vector& vOrigin, const bool bDoItNow, int iScheduleId)
{
	const bool bCovering = m_Tasks.HasSchedule(BOT_SCHED_RUN_FOR_COVER);

	if (bDoItNow || !bCovering)
	{
		if (bCovering)
			m_Tasks.FinishSchedule(BOT_SCHED_RUN_FOR_COVER);

		if (!iScheduleId)
			iScheduleId = m_Tasks.GetNewScheduleId();

		int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin, vOrigin, &m_FailedGoals);

		bool bReloading = false;


		AddPriorityTask(CBotTask(BOT_TASK_CROUCH, iScheduleId, nullptr, 0, RANDOM_FLOAT(1.0f, 2.0f)));

		if (iCoverWpt == -1)
		{

			iCoverWpt = WaypointLocations.NearestWaypoint(m_vLowestEnemyCostVec, 320.0f, -1);

			if (iCoverWpt == -1)
				return;
		}

		if (gBotGlobals.IsMod(MOD_BG))
		{
			AddPriorityTask(CBotTask(BOT_TASK_RELOAD, iScheduleId, nullptr, 1));
			bReloading = true;
		}

		if (m_iWaypointGoalIndex != iCoverWpt)
		{
			if (gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL) && gBotGlobals.m_pListenServerEdict)
				WaypointDrawBeam(gBotGlobals.m_pListenServerEdict, pev->origin, WaypointOrigin(iCoverWpt), 16, 5, 255, 0, 0, 127, 10);

			AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, nullptr, iCoverWpt, -2));
		}

		if (!bReloading)
		{
			if (m_pCurrentWeapon && m_pCurrentWeapon->NeedToReload())
			{
				AddPriorityTask(CBotTask(BOT_TASK_RELOAD, iScheduleId, nullptr, 1));
			}
		}

		m_Tasks.GiveSchedIdDescription(iScheduleId, BOT_SCHED_RUN_FOR_COVER);
		m_Tasks.SetTimeToCompleteSchedule(iScheduleId, RANDOM_FLOAT(5.0f, 10.0f));
	}
}

bool CBot::IsInReadyRoom() const { return gBotGlobals.IsNS() && GetTeam() == TEAM_NONE; }
bool CBot::IsCommander() const { return gBotGlobals.IsNS() && EntityIsCommander(m_pEdict); }
bool CBot::IsMarine() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_MARINE_PLAYER; }
bool CBot::IsGestating() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_EMBRYO; }
bool CBot::IsAlien() const { return gBotGlobals.IsNS() && GetTeam() == TEAM_ALIEN; }
bool CBot::IsSkulk() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER1; }
bool CBot::IsGorge() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER2; }
bool CBot::IsLerk() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER3; }
bool CBot::IsFade() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER4; }
bool CBot::IsOnos() const { return gBotGlobals.IsNS() && pev->iuser3 == AVH_USER3_ALIEN_PLAYER5; }





































































































edict_t* CBot::getSentry() const
{
	if (const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(m_pEdict))
		return pClient->getTFCSentry();

	return nullptr;
}
















































void CBot::DoTasks()
{
	m_CurrentTask = m_Tasks.CurrentTask();

	if (m_CurrentTask != nullptr)
	{
		if (m_CurrentTask->TimedOut())
		{
			m_Tasks.FinishSchedule(m_CurrentTask->GetScheduleId());
			m_CurrentTask = m_Tasks.CurrentTask();
		}
		else
		{
			m_Tasks.RemoveTimedOutSchedules();
			m_CurrentTask = m_Tasks.CurrentTask();
		}
	}

	if (m_CurrentTask != nullptr)
	{
		bool bDone = false;


		bool bPathFound = false;
		bool bTaskFailed = false;


		CBotTask TaskToAdd = CBotTask(BOT_TASK_NONE);
		eBotTask iTask = m_CurrentTask->Task();

		m_bLookForNewTasks = false;
		m_bHasAskedForOrder = false;

		RemoveCondition(BOT_CONDITION_TASKS_CORRUPTED);

		switch (iTask)
		{






















































































































































































































































































































































































































































































































		case BOT_TASK_PUSH_PUSHABLE:
		{
			int iState = m_CurrentTask->TaskInt();
			edict_t* pPushable = m_CurrentTask->TaskEdict();

			if (!pPushable || FNullEnt(pPushable))
			{
				bTaskFailed = true;
				break;
			}

			Vector vOrigin = m_CurrentTask->TaskVector();
			entvars_t* pPushablepev = &pPushable->v;
			float fSize = UTIL_GetBestPushableDistance(pPushable);

			if (UTIL_AcceptablePushableVector(pPushable, vOrigin))
			{
				bDone = true;
				break;
			}

			if (iState == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(6.0f, 8.0f));
				m_CurrentTask->SetInt(1);
			}
			else if (iState == 1)
			{
				Vector vDesiredPushOrigin;

				vDesiredPushOrigin = UTIL_GetDesiredPushableVector(vOrigin, pPushable);

				if (DistanceFrom(vDesiredPushOrigin) > fSize / 2)
				{
					SetMoveVector(vDesiredPushOrigin);
				}
				else
					m_CurrentTask->SetInt(2);
			}
			else if (iState == 2)
			{
				if (!UTIL_IsFacingEntity(pev, pPushablepev))
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
				}
				else
					m_CurrentTask->SetInt(3);

				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(6.0f, 8.0f));
			}
			else
			{
				if (RANDOM_LONG(0, 100))
					Use();

				SetMoveVector(vOrigin);
			}

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_FLAG:
			if (m_bHasFlag)
				bDone = true;
			if (DistanceFrom(m_CurrentTask->TaskVector()) > 128)
			{
				bTaskFailed = true;
				break;
			}

			StopMoving();
			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			Duck();
			break;
		case BOT_TASK_WAIT_FOR_LIFT:
		{
			edict_t* pLift = nullptr;

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
			StopMoving();

			while ((pLift = UTIL_FindEntityInSphere(pLift, m_CurrentTask->TaskVector(), 72)) != nullptr)
			{
				if (pLift->v.effects & EF_NODRAW)
					continue;
				if (pLift == m_pEdict)
					continue;
				if (std::strncmp("func_door", STRING(pLift->v.classname), 9) == 0)
				{
					bDone = true;
					break;
				}
				if (std::strncmp("func_plat", STRING(pLift->v.classname), 9) == 0)
				{
					bDone = true;
					break;
				}
				if (std::strncmp("func_train", STRING(pLift->v.classname), 10) == 0)
				{
					bDone = true;
					break;
				}
			}

			if (bDone == false)
			{
				if (m_CurrentTask->TaskInt() == 0)
				{
					m_CurrentTask->SetFloat(gpGlobals->time + 10.0f);
					m_CurrentTask->SetInt(1);
				}
				else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
				}
			}
		}
		break;
		case BOT_TASK_RELOAD:
			UpdateCondition(BOT_CONDITION_CANT_SHOOT);

			if (m_pCurrentWeapon == nullptr)
			{
				bTaskFailed = true;
			}
			else
			{
				if (m_pCurrentWeapon->HasWeapon(m_pEdict) == false)
				{
					bTaskFailed = true;
					m_pCurrentWeapon = nullptr;
					break;
				}

				if (m_pLastEnemy)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
					m_fSearchEnemyTime = gpGlobals->time + 0.5f;
				}

				if (RANDOM_LONG(0, 100) > 0)
					Reload();

				if (m_CurrentTask->TaskInt() == 0)
				{
					bool bSetTime = false;








if (gBotGlobals.IsMod(MOD_BG))
					{
						bSetTime = true;
						m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f));
					}

					if (!bSetTime)
						m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(0.5f, 1.5f));

					m_CurrentTask->SetInt(1);
				}
				else
				{
					if (m_CurrentTask->TaskFloat() < gpGlobals->time)
						bDone = true;
				}

				if (gBotGlobals.IsMod(MOD_BG))
				{
					pev->button &= ~IN_DUCK;
				}
			}

			break;
		case BOT_TASK_LISTEN_TO_SOUND:
		{
			float fSoundTime = m_CurrentTask->TaskFloat();
			int iState = m_CurrentTask->TaskInt();
			edict_t* pSound = m_CurrentTask->TaskEdict();
			Vector vOrigin;

			if ((m_pEnemy && HasCondition(BOT_CONDITION_SEE_ENEMY)) || IsOnLadder())
			{
				bTaskFailed = true;
				break;
			}
			if (m_iOrderType)
			{
				bTaskFailed = true;
				break;
			}

			if (pSound == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (iState == 0)
			{
				fSoundTime = gpGlobals->time + m_CurrentTask->TaskFloat();
				m_CurrentTask->SetFloat(fSoundTime);
				iState = 1;

				vOrigin = pSound->v.origin;
				m_CurrentTask->SetVector(vOrigin);
			}
			else if (iState == 1)
			{
				bool bIsGorge = gBotGlobals.IsNS() && IsGorge();
				vOrigin = pSound->v.origin;

				if (pSound->v.button & IN_ATTACK)
				{
					if (IsInVisibleList(pSound))
					{

						if (!IsEnemy(pSound))
						{
							iState = 2;
						}
					}
					else if (!bIsGorge && !m_bHasFlag && m_fInvestigateSoundTime < gpGlobals->time)
					{
						int iGotoWpt = -1;

						m_fInvestigateSoundTime = gpGlobals->time + RANDOM_FLOAT(8.0f, 16.0f);































							TaskToAdd = CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), pSound, iGotoWpt, -2);
					}
				}

				m_CurrentTask->SetVector(vOrigin);
			}
			else if (iState == 2)
			{
				UTIL_MakeVectors(pSound->v.v_angle);
				vOrigin = pSound->v.origin + pSound->v.view_ofs + gpGlobals->v_forward * 8192;
				m_CurrentTask->SetVector(vOrigin);
				iState = 3;
			}









			m_CurrentTask->SetInt(iState);
			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (fSoundTime <= gpGlobals->time)
			{
				bDone = true;

				if (gBotGlobals.IsMod(MOD_TS))
				{
					if (!m_Tasks.HasTask(BOT_TASK_USE))
						m_fListenToSoundTime = gpGlobals->time + m_fReactionTime * 4.0f;
					else
						m_fListenToSoundTime = gpGlobals->time + RANDOM_FLOAT(4.5f, 10.0f);
				}
				else
				{
					m_fListenToSoundTime = gpGlobals->time + RANDOM_FLOAT(3.0f, 5.0f);
				}

				break;
			}
		}
		break;















		case BOT_TASK_USE_TELEPORTER:
		{
			edict_t* pDestinationTeleporter = m_CurrentTask->TaskEdict();
			edict_t* pSourceTeleporter = reinterpret_cast<edict_t*>(m_CurrentTask->TaskInt());

			Vector vSourceTeleporter = m_CurrentTask->TaskVector();






			if (pDestinationTeleporter == nullptr || FNullEnt(pDestinationTeleporter) || pDestinationTeleporter->v.effects & EF_NODRAW)
			{
				bTaskFailed = true;
				break;
			}

			if (pSourceTeleporter == nullptr || FNullEnt(pSourceTeleporter) || pSourceTeleporter->v.effects & EF_NODRAW || pSourceTeleporter->v.origin != vSourceTeleporter)
			{
				bTaskFailed = true;
				break;
			}

			if (!FVisible(pSourceTeleporter))
			{
				bTaskFailed = true;
				break;
			}

			if (!RANDOM_LONG(0, 100) && UTIL_PlayerStandingOnEntity(pSourceTeleporter, m_iTeam, m_pEdict))
			{
				bTaskFailed = true;
				break;
			}

			float fDistTeleporterSrc = DistanceFrom(vSourceTeleporter, true);
			float fDistTeleporterDest = DistanceFrom(pDestinationTeleporter->v.origin);

			if (fDistTeleporterSrc > 50 || pev->groundentity != pSourceTeleporter)
			{
				if (fDistTeleporterDest < fDistTeleporterSrc)

				{
					if (gBotGlobals.IsNS())
					{
						if (pev->groundentity->v.iuser3 == AVH_USER3_PHASEGATE && pev->groundentity != pDestinationTeleporter)
							TaskToAdd = CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pev->groundentity);
					}

					SetMoveVector(vSourceTeleporter);

					if (fDistTeleporterSrc < 100)
						m_fIdealMoveSpeed = m_fMaxSpeed / 2;
				}
			}
			else
			{
				if (gBotGlobals.IsNS())
				{
					if (pev->groundentity->v.iuser3 == AVH_USER3_PHASEGATE)
						TaskToAdd = CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pev->groundentity);
					else
						bTaskFailed = true;
				}




			}

			break;
		}
		case BOT_TASK_WAIT_AND_FACE_VECTOR:

			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			StopMoving();

			if (m_CurrentTask->TaskInt() == 1)
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			break;
		case BOT_TASK_FACE_VECTOR:

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if (m_CurrentTask->TaskInt() == 1)
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			break;
		case BOT_TASK_FACE_EDICT:
		{
			if (!m_CurrentTask->TaskEdict())
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			if (m_CurrentTask->TaskInt() == 1)
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					bDone = true;
			}
			else
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			break;

		}
		case BOT_TASK_GOTO_OBJECT:































































			break;
		case BOT_TASK_FIND_ENEMY_PATH:

			m_fIdealMoveSpeed = m_fMaxSpeed / 2;

			UpdateCondition(BOT_CONDITION_CANT_SHOOT);

			break;
		case BOT_TASK_ALIEN_EVOLVE:
			if (m_CurrentTask->TaskInt() == 0)
			{
				bTaskFailed = true;
				break;
			}

			Impulse(m_CurrentTask->TaskInt());

			bDone = true;
			break;
		case BOT_TASK_FOLLOW_ENEMY:
			break;
		case BOT_TASK_AVOID_OBJECT:
		{
			int iState = m_CurrentTask->TaskInt();
			m_pAvoidEntity = m_CurrentTask->TaskEdict();

			if (m_pAvoidEntity == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (iState == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
			{
				bDone = true;
				break;
			}
		}
		break;
		case BOT_TASK_BUILD_ALIEN_STRUCTURE:
		{
			int iToBuild = m_CurrentTask->TaskInt();
			bool bBuild = true;

			if (!iToBuild)
			{
				bTaskFailed = true;
				break;
			}

			if (iToBuild == ALIEN_BUILD_HIVE)
			{
				edict_t* pHive = m_CurrentTask->TaskEdict();

				if (pHive == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				if (!UTIL_CanBuildHive(&pHive->v))
				{
					bDone = true;
					break;
				}

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				Vector vOrigin = EntityOrigin(pHive);

				if ((vOrigin - pev->origin).Length2D() > 320)
				{
					SetMoveVector(vOrigin);
					bBuild = false;
				}
				else
				{
					StopMoving();

					FakeClientCommand(m_pEdict, "say_team \"Building Hive\"");
				}
			}
			else if (iToBuild == ALIEN_BUILD_RESOURCES)
			{
				edict_t* pFuncResource = m_CurrentTask->TaskEdict();

				if (pFuncResource == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				if (UTIL_FuncResourceIsOccupied(pFuncResource))
				{
					bTaskFailed = true;
					break;
				}

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

				if (!UTIL_IsFacingEntity(pev, &pFuncResource->v))
				{
					bBuild = false;
				}
				else
				{
					Vector vOrigin = EntityOrigin(pFuncResource);
					TraceResult tr;

					UTIL_TraceLine(GetGunPosition(), vOrigin, dont_ignore_monsters, ignore_glass, m_pEdict, &tr);

					if (tr.pHit)
					{
						if (tr.pHit->v.iuser3 == AVH_USER3_RESTOWER ||
							tr.pHit->v.iuser3 == AVH_USER3_ALIENRESTOWER)
						{
							bBuild = false;
						}
					}

					if (bBuild)
					{
						AddVisitedResourceTower(pFuncResource);
						FakeClientCommand(m_pEdict, "say_team \"Building Resource Tower\"");
					}
				}
			}

			if (bBuild)
			{
				m_fNextBuildTime = gpGlobals->time + 1.0f;
				Impulse(iToBuild);
				m_Tasks.FinishedCurrentTask();

				if (iToBuild != ALIEN_BUILD_HIVE)
				{
					UTIL_MakeVectors(pev->v_angle);
					AddPriorityTask(CBotTask(BOT_TASK_FACE_VECTOR, 0, nullptr, 0, 0.75, pev->origin + gpGlobals->v_forward * 64));
				}
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_BOT_AT_WPT:
		{
			int iWpt = m_CurrentTask->TaskInt();
			edict_t* pBotEdict = m_CurrentTask->TaskEdict();

			if (iWpt == -1 || !pBotEdict)
			{
				bTaskFailed = true;
				break;
			}

			if (m_CurrentTask->TaskFloat() == 0.0f)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0f, 6.0f));
			}

			CBot* pBot = UTIL_GetBotPointer(pBotEdict);

			if (!pBot)
			{
				bTaskFailed = true;
				break;
			}

			Vector vWptOrigin = WaypointOrigin(iWpt);

			StopMoving();

			bDone = m_CurrentTask->TaskFloat() < gpGlobals->time || DistanceFrom(vWptOrigin) <= pBot->DistanceFrom(vWptOrigin);
		}
		break;
		case BOT_TASK_DROP_WEAPON:
			FakeClientCommand(m_pEdict, "drop");
			bDone = true;
			break;
		case BOT_TASK_ALIEN_UPGRADE:
		{
			int iDesiredUpgrade = m_CurrentTask->TaskInt();

			switch (iDesiredUpgrade)
			{
			case BOT_UPGRADE_DEF:
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_ONE), static_cast<int>(ALIEN_EVOLUTION_THREE)));
				break;
			case BOT_UPGRADE_MOV:
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_TEN), static_cast<int>(ALIEN_EVOLUTION_TWELVE)));
				break;
			case BOT_UPGRADE_SEN:
				Impulse(RANDOM_LONG(static_cast<int>(ALIEN_EVOLUTION_SEVEN), static_cast<int>(ALIEN_EVOLUTION_NINE)));
				break;
			}

			bDone = true;
		}
		break;
		case BOT_TASK_FOLLOW_LEADER:
		{
			Vector vLeaderOrigin;

			if (m_pSquadLeader == nullptr || m_stSquad == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			if (gBotGlobals.IsNS())
			{
				if (IsLerk())
				{
					if (!onGround())
					{
						m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;
					}
				}
				else if (IsGorge())
				{
					gBotGlobals.m_Squads.removeSquadMember(m_stSquad, m_pEdict);
					m_pSquadLeader = nullptr;
					bTaskFailed = true;
					break;
				}
			}

			vLeaderOrigin = EntityOrigin(m_pSquadLeader);

			if (HasCondition(BOT_CONDITION_SQUAD_LEADER_DEAD))
			{
				if (m_stSquad)
				{
					gBotGlobals.m_Squads.ChangeLeader(m_stSquad);
					m_CurrentTask->SetEdict(m_pSquadLeader);
				}
				else
				{
					bTaskFailed = true;
					break;
				}
			}
			else
			{
				bool bFindPath = false;
				Vector vMoveTo = m_stSquad->GetFormationVector(m_pEdict);

				if (gBotGlobals.m_pListenServerEdict && !IS_DEDICATED_SERVER() && gBotGlobals.IsDebugLevelOn(BOT_DEBUG_NAV_LEVEL))
				{
					WaypointDrawBeam(gBotGlobals.m_pListenServerEdict, m_pSquadLeader->v.origin, vMoveTo, 16, 0, 255, 255, 255, 255, 10);
				}

				if (DistanceFrom(vMoveTo, true) > m_stSquad->GetSpread())
					bFindPath = true;
				else
				{
					SayInPosition();

					StopMoving();
				}

				if (!bFindPath || HasCondition(BOT_CONDITION_SEE_SQUAD_LEADER))
				{
					if (bFindPath)
						SetMoveVector(vMoveTo);

					if (m_pSquadLeader->v.flags & FL_DUCKING)
						Duck();

					m_CurrentTask->SetPathInfo(false);

					m_iCurrentWaypointIndex = -1;
					m_iWaypointGoalIndex = -1;
					m_iPrevWaypointIndex = -1;
				}
				else if (bFindPath)
				{
					if (!m_CurrentTask->HasPath())
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), m_pSquadLeader, -1));
						m_CurrentTask->SetPathInfo(true);
					}
					else
						bTaskFailed = true;
				}
			}
		}
		break;
		case BOT_TASK_TYPE_MESSAGE:
		{
			m_CurrentLookTask = BOT_LOOK_TASK_NONE;

			StopMoving();

			if (m_CurrentTask->TaskFloat() != 0.0f)
			{
				if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
				{
					HumanizeString(m_szChatString);

					if (!gBotGlobals.IsMod(MOD_AHL))
					{
						if (m_CurrentTask->TaskInt() == 1)
							FakeClientCommand(m_pEdict, "say_team \"%s\"", m_szChatString);
						else
							FakeClientCommand(m_pEdict, "say \"%s\"", m_szChatString);
					}

					m_szChatString[0] = '\0';

					bDone = true;
				}
			}
			else
			{
				if (m_szChatString[0])
				{
					float fTimeToComplete = static_cast<float>(std::strlen(m_szChatString)) / BOT_CHAT_TYPE_SPEED_SEC;

					m_CurrentTask->SetFloat(gpGlobals->time + fTimeToComplete);
				}
				else
				{
					bTaskFailed = true;
				}
			}
		}
		break;
		case BOT_TASK_FIND_WEAPON:
			break;
		case BOT_TASK_THROW_GRENADE:
			switch (gBotGlobals.m_iCurrentMod)
			{






			case MOD_GEARBOX:

				if (HasWeapon(VALVE_WEAPON_HANDGRENADE))
				{
					if (IsCurrentWeapon(VALVE_WEAPON_HANDGRENADE))
					{
						if (m_CurrentTask->TaskInt() == 0)
						{
							Vector vOrigin, vAngle;

							vOrigin = m_CurrentTask->TaskVector();
							vAngle = UTIL_VecToAngles(vOrigin - GetGunPosition());
							vAngle.x -= RANDOM_FLOAT(20.0f, 30.0f);
							vAngle.x = std::max(vAngle.x, -89.0f);

							UTIL_FixAngles(&vAngle);

							UTIL_MakeVectors(vAngle);

							m_CurrentTask->SetInt(1);
							m_CurrentTask->SetVector(GetGunPosition() + gpGlobals->v_forward * 320);
							m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(0.5f, 1.0f));
						}
						else
						{
							UpdateCondition(BOT_CONDITION_CANT_SHOOT);

							if (m_CurrentTask->TaskFloat() < gpGlobals->time)
							{
								bDone = true;
								TaskToAdd = CBotTask(BOT_TASK_WAIT, m_CurrentTask->GetScheduleId(), nullptr, 0, RANDOM_FLOAT(2.1f, 3.5f));
							}
							else
							{
								PrimaryAttack();
							}
						}

						StopMoving();
					}
					else
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr,
							VALVE_WEAPON_HANDGRENADE, 0.0f, Vector(0, 0, 0),
							m_CurrentTask->TimeToComplete());

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
				}
				else
					bTaskFailed = true;

				break;
			default:
				bTaskFailed = true;
			}
			break;
		case BOT_TASK_RUN_PATH:
			break;
		case BOT_TASK_FIND_PATH:
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();

			m_fIdealMoveSpeed = m_fMaxSpeed;







			if (m_CurrentTask->HasPath() == false)
			{
				int iPathResult;
				if (m_stBotPaths.IsEmpty())
				{
					if (!m_bNotFollowingWaypoint)
					{
						StopMoving();
					}
				}


				if (m_CurrentTask->TaskFloat() == -3)
				{
					if (m_iCurrentWaypointIndex == -1)
						m_iCurrentWaypointIndex = NavCurrentPoint(this, WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iLastFailedWaypoint, true, false, true));

					if ((iPathResult = BotNavigate_AStarAlgo(this, m_iCurrentWaypointIndex, m_iWaypointGoalIndex, true)) < 0)
					{
						if (iPathResult == -1)
						{
							bTaskFailed = true;
						}
						else if (iPathResult == -2)
							break;

						break;
					}

					if (m_stBotPaths.IsEmpty() || *m_stBotPaths.GetHeadInfoPointer() != m_iCurrentWaypointIndex)
						m_stBotPaths.Push(m_iCurrentWaypointIndex);

					m_bMoveToIsValid = true;

					bPathFound = true;

					m_CurrentTask->SetPathInfo(true);
					m_FailedGoals.Destroy();

					if (m_CurrentTask->TaskFloat() == -2)
					{
						bDone = true;
					}

					m_CurrentTask->SetFloat(1.0f);
				}
				else if (m_CurrentTask->TaskFloat() == -2 || m_fFindPathTime < gpGlobals->time)
				{

					bool bFindPath = true;

					m_fFindPathTime = gpGlobals->time + 0.5f;

					if (m_CurrentTask->TaskFloat() == -1 && m_CurrentTask->TaskInt() == -1)
					{
						m_CurrentTask->SetInt(NavRoamGoal(this, WaypointFindRandomGoal(m_pEdict, m_iTeam, &m_FailedGoals)));

						m_iWaypointGoalIndex = m_CurrentTask->TaskInt();

						if (m_iWaypointGoalIndex != -1)
							m_CurrentTask->SetVector(WaypointOrigin(m_iWaypointGoalIndex));
						else
						{
							bTaskFailed = true;
							break;
						}
					}
					else
					{
						Vector vOrigin;
						if (pTaskEdict)
						{
							vOrigin = EntityOrigin(pTaskEdict);
							m_CurrentTask->SetVector(vOrigin);

							m_iWaypointGoalIndex = NearestWaypointToOrigin(vOrigin, m_iLastFailedWaypoint, &m_FailedGoals);
						}
						else if (m_CurrentTask->TaskFloat() == 0.0f)
						{
							m_CurrentTask->SetFloat(1.0f);

							vOrigin = m_CurrentTask->TaskVector();

							m_iWaypointGoalIndex = NearestWaypointToOrigin(vOrigin, m_iLastFailedWaypoint, &m_FailedGoals);
						}
						else
						{
							m_iWaypointGoalIndex = m_CurrentTask->TaskInt();
						}
					}

					if (m_iWaypointGoalIndex == -1)
					{
						bTaskFailed = true;
						break;
					}

					m_iCurrentWaypointIndex = NavCurrentPoint(this, WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iLastFailedWaypoint));

					m_CurrentTask->SetInt(m_iWaypointGoalIndex);

					if (m_iCurrentWaypointIndex == -1)
					{
						bTaskFailed = true;
						break;
					}




































































					if (bFindPath)
					{
						if (m_CurrentTask->TaskVector() == Vector(0, 0, 0))
							m_CurrentTask->SetVector(WaypointOrigin(m_iWaypointGoalIndex));

						m_vGoalOrigin.SetVector(m_CurrentTask->TaskVector());

						if (m_iWaypointGoalIndex == m_iCurrentWaypointIndex)
						{
							m_stBotPaths.Push(m_iCurrentWaypointIndex);

							m_bMoveToIsValid = true;

							bPathFound = true;


							break;
						}

						if ((iPathResult = BotNavigate_AStarAlgo(this, m_iCurrentWaypointIndex, m_iWaypointGoalIndex, false)) < 0)
						{
							if (iPathResult == -1)
								bTaskFailed = true;
							else if (iPathResult == -2)
							{
								m_CurrentTask->SetFloat(-3);
								break;
							}

							break;
						}
					}
					else
					{
						m_CurrentTask->SetPathInfo(true);
						m_FailedGoals.Destroy();
					}

					if (m_stBotPaths.IsEmpty() || *m_stBotPaths.GetHeadInfoPointer() != m_iCurrentWaypointIndex)
						m_stBotPaths.Push(m_iCurrentWaypointIndex);

					m_bMoveToIsValid = true;

					bPathFound = true;

					if (m_CurrentTask->TaskFloat() == -2)
					{
						bDone = true;
					}
				}
			}
			else
			{
				if (m_bNearestRememberPointVisible && !m_pEnemy && m_bLookingForEnemy)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS;
				}
				else if (m_pLastEnemy && EntityIsAlive(m_pLastEnemy) && m_fLastSeeEnemyTime + 6.0f > gpGlobals->time)
				{
					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;
					m_fSearchEnemyTime = gpGlobals->time + 0.5f;
				}
				else
					m_CurrentLookTask = BOT_LOOK_TASK_NEXT_WAYPOINT;

				if (m_iCurrentWaypointIndex == -1)
				{
					m_CurrentTask->SetPathInfo(false);

					break;
				}

				if (m_iWaypointGoalIndex != m_CurrentTask->TaskInt())
				{
					m_CurrentTask->SetPathInfo(false);
					break;
				}

				m_iWaypointGoalIndex = m_CurrentTask->TaskInt();

				if (m_iWaypointGoalIndex == -1)
				{
					m_CurrentTask->SetPathInfo(false);
					break;
				}

				if (pTaskEdict && m_iWaypointGoalIndex == m_iCurrentWaypointIndex)
				{
					float fDist = DistanceFrom(EntityOrigin(pTaskEdict));

					if (fDist < WaypointDistance(GetGunPosition(), m_iWaypointGoalIndex))
					{
						bDone = true;
					}
				}

				m_bMoveToIsValid = true;
			}
		}
		break;
		case BOT_TASK_HUMAN_TOWER:

		{
			Vector vTowerOrigin = m_CurrentTask->TaskVector();

			edict_t* pNearbyPlayer = nullptr;

			float fDist2d = DistanceFrom(vTowerOrigin, true);

			pNearbyPlayer = PlayerNearVector(vTowerOrigin, 36.0f);

			if (m_CurrentTask->TaskFloat() == 0.0f)
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(8.0f, 10.0f));
			else
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (fDist2d > 36.0f)
			{
				SetMoveVector(vTowerOrigin);

				if (fDist2d < 48.0f)
				{
					if (pNearbyPlayer != nullptr && pNearbyPlayer != m_pEdict)
					{
						if (m_fEndJumpTime < gpGlobals->time)
							JumpAndDuck();
					}
				}
			}
			else
			{
				edict_t* pStandingOnPlayer = nullptr;
				StopMoving();

				pStandingOnPlayer = StandingOnPlayer();

				if (pStandingOnPlayer)
				{
					if (m_vMoveToVector.z - pev->origin.z < MAX_JUMP_HEIGHT)
						bDone = true;
					else
						JumpAndDuck();
				}
				else
				{
					edict_t* pPlayerStandingOn = nullptr;
					int iState = m_CurrentTask->TaskInt();

					pPlayerStandingOn = PlayerStandingOnMe();

					if (pPlayerStandingOn)
					{
						pev->button &= ~IN_DUCK;

						m_CurrentTask->SetInt(1);
					}
					else if (iState == 1)
					{
						pev->button &= ~IN_DUCK;

						if (m_fEndJumpTime + 0.5f < gpGlobals->time)
							Jump();
						else
							m_CurrentTask->SetInt(0);
					}
					else
						Duck();
				}
			}










































































































































		}

		break;
		case BOT_TASK_MOVE_TO_VECTOR:
		{
			edict_t* pTaskEdict;
			Vector vOrigin;

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

			if ((pTaskEdict = m_CurrentTask->TaskEdict()) != nullptr)
			{
				float fDist;
				vOrigin = EntityOrigin(pTaskEdict);

				if ((fDist = (vOrigin - pev->origin).Length2D()) <= pTaskEdict->v.size.Length2D())
				{
					bDone = true;
					break;
				}

				if (fDist < DistanceFrom(m_CurrentTask->TaskVector()))
				{
					bDone = true;
					break;
				}
			}
			else
			{
				vOrigin = m_CurrentTask->TaskVector();

				if (DistanceFrom(vOrigin) < m_CurrentTask->TaskFloat())
				{
					bDone = true;
					break;
				}
			}

			if ((vOrigin - pev->origin).Length2D() <= 100)
			{
				StopMoving();

				bDone = true;
			}
			else if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT))
			{
				if (vOrigin.z > pev->origin.z + MAX_JUMP_HEIGHT)
				{
					bTaskFailed = true;
				}

				SetMoveVector(vOrigin);
			}
			else
				bTaskFailed = true;
		}

		break;
		case BOT_TASK_USE_AMMO_DISP:
		{

			edict_t* pAmmoDisp = m_CurrentTask->TaskEdict();
			int iWeaponId;

			if (m_CurrentTask->HasPath() == false)
			{
				bTaskFailed = true;
				break;
			}

			if (pAmmoDisp == nullptr)
			{
				bTaskFailed = false;
				break;
			}

			if (m_pCurrentWeapon == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if ((iWeaponId = m_CurrentTask->TaskInt()) == 0)
			{
				if (m_iPrimaryWeaponId)
					iWeaponId = m_iPrimaryWeaponId;
				else if (m_iSecondaryWeaponId)
					iWeaponId = m_iSecondaryWeaponId;

				if (iWeaponId)
				{
					m_CurrentTask->SetInt(iWeaponId);

					if (!IsCurrentWeapon(iWeaponId))
					{
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iWeaponId);
						break;
					}
				}
				else
					bDone = true;
			}
			else
			{
				CBotWeapon* pWeapon = m_Weapons.GetWeapon(iWeaponId);

				if (pWeapon == nullptr)
				{
					bTaskFailed = true;
					break;
				}

				if (!pWeapon->CanGetMorePrimaryAmmo())
				{
					if (iWeaponId == m_iPrimaryWeaponId)
					{
						iWeaponId = m_iSecondaryWeaponId;

						m_CurrentTask->SetInt(iWeaponId);
						TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iWeaponId, 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
					}
					else
						bDone = true;
				}
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			float fDistance = (EntityOrigin(pAmmoDisp) - pev->origin).Length2D();

			if (fDistance > pAmmoDisp->v.size.Length2D())
			{
				SetMoveVector(m_CurrentTask->TaskVector());
			}
			else
			{
				StopMoving();
				if (RANDOM_LONG(0, 100) > 1)
				{
					Use();
				}
			}

































		}
		break;
		case BOT_TASK_COMBAT_UPGRADE:
		{


































































			dataUnconstArray<int> m_iPossibleUpgrades;

			if (IsMarine())
			{
				if (BotWantsCombatItem(BOT_COMBAT_WANT_RESUPPLY) )
				{
					m_iPossibleUpgrades.Add(RESEARCH_RESUPPLY);
				}

				if (!HasUser4Mask(MASK_UPGRADE_1))
				{
					m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_ONE);
				}
				else
				{
					if (!HasWeapon(static_cast<int>(NSWeapon::SONIC)) && !HasWeapon(static_cast<int>(NSWeapon::GRENADE_GUN)) && !HasWeapon(static_cast<int>(NSWeapon::HMG)))
						m_iPossibleUpgrades.Add(BUILD_SHOTGUN);
					else
					{
						if (BotWantsCombatItem(BOT_COMBAT_WANT_GRENADE_GUN) && !HasWeapon(static_cast<int>(NSWeapon::GRENADE_GUN)))
							m_iPossibleUpgrades.Add(BUILD_GRENADE_GUN);
						if (BotWantsCombatItem(BOT_COMBAT_WANT_HMG) && !HasWeapon(static_cast<int>(NSWeapon::HMG)))
							m_iPossibleUpgrades.Add(BUILD_HMG);
					}

					if (BotWantsCombatItem(BOT_COMBAT_WANT_WELDER) && !HasWeapon(static_cast<int>(NSWeapon::WELDER)))
						m_iPossibleUpgrades.Add(BUILD_WELDER);

					if (BotWantsCombatItem(BOT_COMBAT_WANT_MINES) && !HasWeapon(static_cast<int>(NSWeapon::MINE)))
						m_iPossibleUpgrades.Add(BUILD_MINES);

					if (!HasUser4Mask(MASK_UPGRADE_2))
					{
						m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_TWO);
					}
					else
					{
						if (!HasUser4Mask(MASK_UPGRADE_3))
						{
							m_iPossibleUpgrades.Add(RESEARCH_WEAPONS_THREE);
						}
					}
				}

				if (!HasUser4Mask(MASK_UPGRADE_4))
				{
					m_iPossibleUpgrades.Add(RESEARCH_ARMOR_ONE);
				}
				else
				{
					if (!HasUser4Mask(MASK_UPGRADE_5))
					{
						m_iPossibleUpgrades.Add(RESEARCH_ARMOR_TWO);
					}
					else
					{
						if (BotWantsCombatItem(BOT_COMBAT_WANT_JETPACK) && !HasJetPack())
						{
							m_iPossibleUpgrades.Add(BUILD_JETPACK);
						}
						else if (BotWantsCombatItem(BOT_COMBAT_WANT_ARMOR) && !HasUser4Mask(MASK_UPGRADE_13))
						{
							m_iPossibleUpgrades.Add(BUILD_HEAVY);
						}
						else if (!HasUser4Mask(MASK_UPGRADE_6))
						{
							m_iPossibleUpgrades.Add(RESEARCH_ARMOR_THREE);
						}
					}
				}
			}
			else if (IsAlien())
			{
				if (IsSkulk())
				{
					if (BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE);

					else if (BotWantsCombatItem(BOT_COMBAT_WANT_FADE))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR);

					else
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_THREE);

					if (UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) == 0 || UTIL_SpeciesOnTeam(AVH_USER3_ALIEN_PLAYER2) < static_cast<int>(UTIL_PlayersOnTeam(TEAM_ALIEN) *
						gBotGlobals.m_fGorgeAmount / 2))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_TWO);
				}
				else if (IsFade())
				{
					if (BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
					{
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE);
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FIVE);
					}
				}
				else if (IsGorge())
				{
					if (BotWantsCombatItem(BOT_COMBAT_WANT_LERK))
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_THREE);
					else
					{
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR);
						m_iPossibleUpgrades.Add(ALIEN_LIFEFORM_FOUR);
					}
				}

				if (!IsSkulk())
				{
					m_iPossibleUpgrades.Add(118);

					if (!BotWantsCombatItem(BOT_COMBAT_WANT_ONOS))
						m_iPossibleUpgrades.Add(126);
				}

				if (!HasUser4Mask(MASK_UPGRADE_1) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ONE);
				if (!HasUser4Mask(MASK_UPGRADE_2) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWO);
				if (!HasUser4Mask(MASK_UPGRADE_3) && BotWantsCombatItem(BOT_COMBAT_WANT_DEFUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_THREE);

				if (!HasUser4Mask(MASK_UPGRADE_4) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_SEVEN);
				if (!HasUser4Mask(MASK_UPGRADE_5) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_EIGHT);
				if (!HasUser4Mask(MASK_UPGRADE_6) && BotWantsCombatItem(BOT_COMBAT_WANT_MOVUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_NINE);

				if (!HasUser4Mask(MASK_UPGRADE_7) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP1))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TEN);
				if (!HasUser4Mask(MASK_UPGRADE_8) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP2))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_ELEVEN);
				if (!HasUser4Mask(MASK_UPGRADE_9) && BotWantsCombatItem(BOT_COMBAT_WANT_SENUP3))
					m_iPossibleUpgrades.Add(ALIEN_EVOLUTION_TWELVE);
			}































			if (!m_iPossibleUpgrades.IsEmpty())
			{
				Impulse(m_iPossibleUpgrades.Random());
				m_iPossibleUpgrades.Clear();
				bDone = true;
			}
			else
				bTaskFailed = true;
		}
		break;
		case BOT_TASK_WELD_OBJECT:
		{
			edict_t* pWeld = m_CurrentTask->TaskEdict();

			if (pWeld == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (!EntityIsWeldable(pWeld))
				bDone = true;

			if (!bDone)
			{
				if (!HasWeapon(static_cast<int>(NSWeapon::WELDER)))
				{
					bTaskFailed = true;
				}
				else if (!IsCurrentWeapon(static_cast<int>(NSWeapon::WELDER)))
				{
					TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::WELDER));
				}
				else
				{
					Vector vOrigin = EntityOrigin(pWeld);

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

					if (DistanceFrom(vOrigin) < 100)
					{
						PrimaryAttack();
						StopMoving();
					}
					else
					{
						SetMoveVector(vOrigin);
					}
				}
			}
		}
		break;
		case BOT_TASK_PICKUP_ITEM:
		{
			if (m_CurrentTask->TaskInt() == 0)
			{
				m_pPickupEntity = m_CurrentTask->TaskEdict();
				m_CurrentTask->SetInt(1);
				m_CurrentTask->SetTimeToComplete(10.0f);
			}

			if (m_pPickupEntity == nullptr)
			{
				bTaskFailed = true;
			}
			else
			{
				if (!CanPickup(m_pPickupEntity))
					bTaskFailed = true;
				else
				{





					SetMoveVector(EntityOrigin(m_pPickupEntity));

					if (gBotGlobals.IsMod(MOD_TS))
					{
						if (DistanceFromEdict(m_pPickupEntity) < 64)
							Use();
					}
				}
			}
		}
		break;
		case BOT_TASK_GOTO_FLANK_POSITION:
			break;
		case BOT_TASK_CHANGE_WEAPON:

			UpdateCondition(BOT_CONDITION_CANT_SHOOT);












			if (!SwitchWeapon(m_CurrentTask->TaskInt()))
				bTaskFailed = true;
			else
			{
				if (gBotGlobals.IsMod(MOD_GEARBOX))
				{
					if (m_CurrentTask->TaskInt() == static_cast<int>(GearboxWeapon::EAGLE))
					{
						if (!m_bNeedToToggleLaser && m_fToggleLaserTime + 2.0f < gpGlobals->time)
						{
							UseWeaponLaser();
						}
					}
				}
			}

			bDone = true;
			break;
		case BOT_TASK_HEAL_PLAYER:
		{
			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pPlayer = m_CurrentTask->TaskEdict();

			if (pPlayer == nullptr)
			{
				bTaskFailed = true;
				break;
			}
			if (!EntityIsAlive(pPlayer))
				bDone = true;
			else if (pev->waterlevel > 1 || pPlayer->v.waterlevel > 1)
				bTaskFailed = true;
			else
			{
				switch (gBotGlobals.m_iCurrentMod)
				{




































































































































				case MOD_NS:
					if (pPlayer == m_pEdict)
					{
						if (!IsFade())
						{
							bTaskFailed = true;
							break;
						}
						if (!IsCurrentWeapon(static_cast<int>(NSWeapon::METABOLIZE)))
						{
							if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
								bTaskFailed = true;
							else
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::METABOLIZE), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
						}
						else
						{
							if (pev->health < pev->max_health)
							{
								if (RANDOM_LONG(0, 100) < 50)
									PrimaryAttack();
							}
							else
								bDone = true;
						}
					}
					else
					{
						if (!IsGorge() || IsEnemy(pPlayer)) {
							bTaskFailed = true;
							break;
						}

						if (!IsCurrentWeapon(static_cast<int>(NSWeapon::HEALINGSPRAY)))
						{
							if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
								bTaskFailed = true;
							else
								TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, static_cast<int>(NSWeapon::HEALINGSPRAY), 0.0f, Vector(0, 0, 0), m_CurrentTask->TimeToComplete());
						}
						else
						{
							float max_health = pPlayer->v.max_health * 0.95f;

							if (UTIL_EntityIsHive(pPlayer))
								max_health = pPlayer->v.max_health * 0.8f;

							if (pPlayer->v.health < max_health)
							{
								if (NS_AmountOfEnergy() > 45)
								{
									m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

									if (RANDOM_LONG(0, 100) < 50)
										PrimaryAttack();
								}
								else
									m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
							}
							else
								bDone = true;
						}
					}
					break;
				}
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_RESOURCES:
		{
			int iResources = m_CurrentTask->TaskInt();

			edict_t* pStructure = m_CurrentTask->TaskEdict();

			if (pStructure)
			{
				if (pStructure->v.iuser3 == AVH_USER3_HIVE)
				{
					if (!UTIL_CanBuildHive(&pStructure->v))
					{
						bDone = true;
						break;
					}
				}
				else if (pStructure->v.iuser3 == AVH_USER3_FUNC_RESOURCE)
				{
					if (UTIL_FuncResourceIsOccupied(pStructure))
					{
						bDone = true;
						break;
					}
				}
			}

			if (iResources > 100)
			{
				bTaskFailed = true;
				break;
			}

			if (iResources <= m_iResources)
				bDone = true;
			else
			{
				m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;
				StopMoving();
			}
		}
		break;
		case BOT_TASK_SENSE_ENEMY:
		{
			edict_t* pEnt = nullptr;

			if (m_pEnemy)
			{
				bDone = true;
				break;
			}

			if (!m_CurrentTask->TaskFloat())
			{
				m_CurrentTask->SetFloat(gpGlobals->time + 2.0f);
			}

			while ((pEnt = UTIL_FindEntityInSphere(pEnt, pev->origin, 512)) != nullptr)
			{
				if (pEnt == m_pEdict || pEnt->v.owner == m_pEdict || pEnt->free || !pEnt->v.classname || !*STRING(pEnt->v.classname))
					continue;

				if (pEnt->v.velocity.Length() > 100 || pEnt->v.button & IN_ATTACK)
				{
					if (IsEnemy(pEnt))
					{
						break;
					}
				}
			}

			bDone = m_CurrentTask->TaskFloat() < gpGlobals->time;

			if (pEnt)
			{
				m_Tasks.FinishedCurrentTask();
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, 0, pEnt));
				bDone = false;
			}
		}
		break;
		case BOT_TASK_RANGE_ATTACK:
			break;
		case BOT_TASK_NORMAL_ATTACK:

			m_pEnemy = m_CurrentTask->TaskEdict();













			if (m_pEnemy == nullptr)
			{
				m_pLastEnemy = nullptr;
				bDone = true;
				break;
			}

			if (!IsEnemy(m_CurrentTask->TaskEdict()))
			{





				m_pLastEnemy = nullptr;
				m_pEnemy = nullptr;

				bDone = true;

				EnemyDown(m_pEnemy);

				break;
			}

			if (m_CurrentTask->TaskFloat())
			{
				float fShootTime = m_CurrentTask->TaskFloat();

				StopMoving();

				if (fShootTime < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				Vector vEnemyOrigin = EntityOrigin(m_pEnemy);

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_ENEMY;

				float fEnemyDist = (vEnemyOrigin - GetGunPosition()).Length();

				m_pLastEnemy = m_pEnemy;
				m_vLastSeeEnemyPosition.SetVector(vEnemyOrigin);

				if (m_pCurrentWeapon && m_pCurrentWeapon->IsMelee())
				{
					if (pev->movetype == MOVETYPE_FLY)
					{
						if (RANDOM_LONG(0, 1))
							Jump();
					}
				}

				if (IsUsingTank())
				{
					edict_t* pUsingTank = GetUsingTank();

					if (pUsingTank)
					{
						if (RANDOM_LONG(0, 100))
							PrimaryAttack();

						break;
					}
				}

				switch (gBotGlobals.m_iCurrentMod)
				{
				case MOD_NS:
				{
					bool bChangeWeapon = false;

					if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->HasWeapon(m_pEdict) == false)
					{
						bChangeWeapon = true;
					}

					if (!bChangeWeapon)
					{
						if (m_CurrentTask->TaskInt() == 0)
						{
							int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy);

							if (iWeaponId != 0)
							{
								m_CurrentTask->SetInt(iWeaponId);
								bChangeWeapon = true;
							}
							else
							{
								m_iLastFailedWaypoint = m_iPrevWaypointIndex;

								if (WantToFollowEnemy(m_pEnemy))
								{
									int iScheduleId = m_CurrentTask->GetScheduleId();
									m_Tasks.FinishSchedule(iScheduleId);
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, m_pEnemy));
									break;
								}
								bTaskFailed = true;

								break;
							}
						}
						else if (m_pCurrentWeapon != nullptr && m_CurrentTask->TaskInt() != m_pCurrentWeapon->GetID())
						{
							bChangeWeapon = true;
						}
						else if (m_pCurrentWeapon != nullptr && !m_pCurrentWeapon->IsMelee() && !m_pCurrentWeapon->CanShootPrimary(m_pEdict, fEnemyDist, m_fDistanceFromWall))
						{
							m_CurrentTask->SetInt(m_Weapons.GetBestWeaponId(this, m_pEnemy));
							bChangeWeapon = true;
						}
					}

					if (bChangeWeapon)
					{
						if (!IsCurrentWeapon(m_CurrentTask->TaskInt()))
						{
							TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, m_CurrentTask->TaskInt());

							break;
						}
					}

					if (m_pCurrentWeapon != nullptr && m_pCurrentWeapon->IsMelee())
					{
						if (fEnemyDist > pev->size.Length2D())
						{
							SetMoveVector(vEnemyOrigin);
						}
						else
							StopMoving();

						if (IsSkulk() && HasWeapon(static_cast<int>(NSWeapon::LEAP)))
						{
							if (fEnemyDist > 200.0f && fEnemyDist < 600.0f
								&& pev->flags & FL_ONGROUND && NS_AmountOfEnergy() > 30)
							{
								Impulse(ALIEN_ABILITY_LEAP);
								Jump();
								PrimaryAttack();
							}
						}

						if (IsOnos() && HasWeapon(static_cast<int>(NSWeapon::DEVOUR))
							&& m_pEnemy && m_pEnemy->v.iuser3 == AVH_USER3_MARINE_PLAYER
							&& fEnemyDist < 90.0f && NS_AmountOfEnergy() > 40)
						{
							if (RANDOM_LONG(0, 100) < 60)
							{
								SecondaryAttack();
							}
						}

						decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);
					}
					else if (m_pCurrentWeapon != nullptr && m_pCurrentWeapon->PrimaryInRange(fEnemyDist) == -1)
					{
						if (fEnemyDist > m_pCurrentWeapon->PrimMinRange())
						{


							SetMoveVector(vEnemyOrigin);
						}
					}
					else if (IsMarine() && HasJetPack())
					{
						if (m_fEndJumpTime + 0.5f < gpGlobals->time)
						{
							m_fStartJumpTime = 0.0f;
							m_fEndJumpTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 3.0f);
						}
					}
					else if (IsLerk())
					{
						if (HasCondition(BOT_CONDITION_SEE_NEXT_WAYPOINT) && m_vMoveToVector.z + 128.0f > pev->origin.z)
						{
							if (NS_AmountOfEnergy() > 40)
								FlapWings();
						}
					}

					if (IsMarine())
					{
						if (m_pCurrentWeapon != nullptr && !m_pCurrentWeapon->IsMelee())
						{
							if (m_pCurrentWeapon->OutOfAmmo())
							{
								int iChangeWeaponTo;

								if ((iChangeWeaponTo = m_Weapons.GetBestWeaponId(this, m_pEnemy)) != 0)
								{
									TaskToAdd = CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, iChangeWeaponTo);
								}
							}
							else if (m_pCurrentWeapon->NeedToReload())
							{
								RunForCover(vEnemyOrigin);
							}
							else
							{
								if (fEnemyDist < 256.0f)
								{
									SetMoveVector(m_vLowestEnemyCostVec);
								}





							}
						}
					}












					pev->button &= ~IN_ATTACK;
					pev->button &= ~IN_ATTACK2;

					if (RANDOM_LONG(0, 100) < 50)
					{
						PrimaryAttack();
					}

				}
				break;
				case MOD_BUMPERCARS:
					if (fEnemyDist < REACHABLE_RANGE)
					{
						SetMoveVector(vEnemyOrigin);


						if (fEnemyDist < 150.0f)
						{
							if (pev->rendermode == 0 &&
								pev->renderamt == 30.0f &&
								pev->rendercolor == Vector(255, 255, 255) &&
								pev->renderfx == 19)
							{
								if (RANDOM_LONG(0, 1))
									PrimaryAttack();
							}
						}
					}
					else if (m_CurrentTask->HasPath() == false)
					{
						AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), m_pEnemy, -2, -2));
						m_CurrentTask->SetPathInfo(true);
					}
					else if (m_iWaypointGoalIndex == -1)
					{
						SetMoveVector(vEnemyOrigin);
					}
					else if (m_iCurrentWaypointIndex == m_iWaypointGoalIndex)
					{
						SetMoveVector(vEnemyOrigin);
					}

					break;
				case MOD_TS:
				{





















































































































					bool bMelee = false;

					float weap_id = 0.0f;
					int iweapid = 0;

					if (m_pCurrentWeapon)
						iweapid = m_pCurrentWeapon->GetID();

					weap_id = static_cast<float>(iweapid) / static_cast<float>(MAX_WEAPONS);

					if (!m_pCurrentWeapon || (m_pCurrentWeapon->GetID() == 34 || m_pCurrentWeapon->GetID() == 35 || m_pCurrentWeapon->GetID() == 36 || m_pCurrentWeapon->GetID() == 25))
					{




						if (!WaypointReachable(pev->origin, EntityOrigin(m_pEnemy), false))
						{
							SetMoveVector(m_vLowestEnemyCostVec);
						}
						else
							SetMoveVector(vEnemyOrigin);

						bMelee = true;

						SetMoveVector(vEnemyOrigin);

						if (fEnemyDist < 256.0f)
							decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);

						if (fEnemyDist < 72.0f)
						{
							if (RANDOM_LONG(0, 100) > 90)
								PrimaryAttack();
							else
							{
								SecondaryAttack();

								if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TS_DONT_STEAL_WEAPONS))
									Use();
							}
						}
					}

					if (!bMelee)
					{
						dec_stunt->setWeights(m_pTSWeaponSelect, 3, 5);

						std::vector<ga_value> inputs;

						inputs.emplace_back(static_cast<float>(m_iTS_State) / 2);
						inputs.emplace_back(pev->velocity.Length() / m_fMaxSpeed);
						inputs.emplace_back(m_pEnemy->v.velocity.Length() / m_pEnemy->v.maxspeed);
						inputs.emplace_back(UTIL_YawAngleBetweenOrigin(pev, vEnemyOrigin) / 180);
						inputs.emplace_back(weap_id);

						dec_stunt->input(inputs);
						dec_stunt->execute();

						if (dec_stunt->fired())
						{
							AltButton();
						}










						if (m_pCurrentWeapon && m_pCurrentWeapon->NeedToReload())
						{
							RunForCover(vEnemyOrigin);
							Reload();
						}
						else if (m_fHoldAttackTime > gpGlobals->time || RANDOM_LONG(0, 100) < 90)
						{

							PrimaryAttack();
						}

						if (fEnemyDist < 256.0f)
						{
							SetMoveVector(m_vLowestEnemyCostVec);
						}



					}
				}
				break;
				case MOD_RC:
				case MOD_RC2:
				case MOD_HL_DM:
				case MOD_GEARBOX:
				default:
				{
					bool bChangeWeapon = false;







					if (m_pCurrentWeapon == nullptr || !m_pCurrentWeapon->HasWeapon(m_pEdict)) {
						bChangeWeapon = true;
					}

					if (m_pCurrentWeapon == nullptr || m_CurrentTask->TaskInt() == 0 || m_CurrentTask->TaskInt() != m_pCurrentWeapon->GetID()) {
						bChangeWeapon = true;
					}

					else if (m_pCurrentWeapon->IsMelee()) {

						if (m_pCurrentWeapon->PrimaryInRange(fEnemyDist) != 0) {
							SetMoveVector(vEnemyOrigin);
						}

						if (pev->groundentity == m_pEnemy) {
							Duck();
						}

						else if (vEnemyOrigin.z > pev->origin.z + MAX_JUMP_HEIGHT) {
							bTaskFailed = true;
							break;
						}

						decideJumpDuckStrafe(fEnemyDist, vEnemyOrigin);
					}

					else if (m_pCurrentWeapon->NeedToReload()) {

						RunForCover(vEnemyOrigin);

						if (gBotGlobals.IsMod(MOD_BG) || gBotGlobals.IsMod(MOD_TS)) {
							TaskToAdd = CBotTask(BOT_TASK_RELOAD);
						}
					}

					else if (!m_pCurrentWeapon->CanShootPrimary(m_pEdict, fEnemyDist, m_fDistanceFromWall)) {

						if (int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy)) {
							m_CurrentTask->SetInt(iWeaponId);
							bChangeWeapon = true;
						}
						else {

							m_iLastFailedWaypoint = m_iPrevWaypointIndex;

							if (WantToFollowEnemy(m_pEnemy)) {
								int iScheduleId = m_CurrentTask->GetScheduleId();
								m_Tasks.FinishSchedule(iScheduleId);
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iScheduleId, m_pEnemy));
								break;
							}

							bTaskFailed = true;
							break;
						}
					}

					else if (fEnemyDist < 256.0f) {
						SetMoveVector(m_vLowestEnemyCostVec);
					}

					if (bChangeWeapon) {

						int iWeaponId = m_Weapons.GetBestWeaponId(this, m_pEnemy);

						m_CurrentTask->SetInt(iWeaponId);

						if (!IsCurrentWeapon(m_CurrentTask->TaskInt())) {
							AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, m_CurrentTask->GetScheduleId(), nullptr, m_CurrentTask->TaskInt()));
							break;
						}

						if (m_pCurrentWeapon && m_pCurrentWeapon->OutOfAmmo()) {
							bTaskFailed = true;
							break;
						}
					}
























					int iFirePercent = 75;
					bool bAttack = true;

					if (gBotGlobals.IsMod(MOD_DMC))
					{
						if (m_stBotPaths.IsEmpty() && !WantToFollowEnemy(m_pEnemy))
						{
							int iCoverWpt = WaypointLocations.GetCoverWaypoint(pev->origin, vEnemyOrigin, &m_FailedGoals);

							if (iCoverWpt != -1)
								AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, 0, nullptr, iCoverWpt, -2));
						}

						iFirePercent = 90;
					}







































































					if (gBotGlobals.IsMod(MOD_BG) && !m_pCurrentWeapon->IsMelee())
					{
						m_fEndDuckTime = gpGlobals->time + 2.0f;

						if (m_fFirstSeeEnemyTime + 0.5f < gpGlobals->time)
						{
							if (RANDOM_LONG(0, 1))
								PrimaryAttack();
						}
					}
					else
					{
						if (m_fHoldAttackTime > gpGlobals->time || RANDOM_LONG(0, 100) < iFirePercent)
						{

							if (bAttack)
							{
								PrimaryAttack();

								m_fNextShootButton = gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f);
							}
						}
						else if (m_pCurrentWeapon->SecondaryInRange(fEnemyDist) && m_pCurrentWeapon->CanShootSecondary() && RANDOM_LONG(0, 100) < 50)
						{
							SecondaryAttack();
						}
					}
				}
				break;
				}
			}
			else
			{
				if (HasSeenEnemy(m_pEnemy))
				{
					Vector vLastEnemyPosition;

					vLastEnemyPosition = m_vLastSeeEnemyPosition.GetVector();

					m_pLastEnemy = m_pEnemy;
					m_fSearchEnemyTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 10.0f);

					RememberPosition(vLastEnemyPosition, m_pEnemy, BOT_REMEMBER_LOST_ENEMY);
					if (FVisible(vLastEnemyPosition))
					{
						UpdateCondition(BOT_CONDITION_SEE_ENEMY);
						m_CurrentLookTask = BOT_LOOK_TASK_FACE_ENEMY;
					}
					else
					{
						if (!WantToFollowEnemy(m_pEnemy))
						{
							bTaskFailed = true;
						}
						else
						{
							if (DistanceFrom(vLastEnemyPosition) > 100)
							{
								m_Tasks.FinishedCurrentTask();

								int iNewScheduleId = this->m_Tasks.GetNewScheduleId();

								if (!m_Tasks.HasTask(BOT_TASK_SEARCH_FOR_ENEMY))
								{
									if (gBotGlobals.IsNS() && IsMarine() && HasWeapon(static_cast<int>(NSWeapon::MINE)))
										AddPriorityTask(CBotTask(BOT_TASK_DEPLOY_MINES, iNewScheduleId, nullptr, 0, 0, Vector(0, 0, 0), 10.0f));
									else if (IsGorge() && hasWeb())
										AddPriorityTask(CBotTask(BOT_TASK_WEB, iNewScheduleId));

									AddPriorityTask(CBotTask(BOT_TASK_SEARCH_FOR_ENEMY, iNewScheduleId, nullptr, 0, RANDOM_FLOAT(3.0f, 6.0f)));
									AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, iNewScheduleId, nullptr, 0, 0, vLastEnemyPosition, RANDOM_FLOAT(10.0f, 20.0f)));
								}
							}
							else
							{
								m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;
								bTaskFailed = true;
								break;
							}
						}

						if (bTaskFailed)
						{
							if (DistanceFrom(vLastEnemyPosition) < 400 && HasWeapon(VALVE_WEAPON_HANDGRENADE))
								TaskToAdd = CBotTask(BOT_TASK_THROW_GRENADE, m_Tasks.GetNewScheduleId(), nullptr, 0, 0, vLastEnemyPosition);
						}
					}
				}
				else
				{






					m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY;

					m_pEnemy = nullptr;
					m_pLastEnemy = nullptr;

					bDone = true;
				}
			}

			break;
		case BOT_TASK_ACCEPT_HEALTH:
		{
			edict_t* pSupplier = m_CurrentTask->TaskEdict();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f));
				m_CurrentTask->SetInt(pev->health);
			}

			int iPrevHealth = m_CurrentTask->TaskInt();

			if (pev->health > static_cast<float>(iPrevHealth))
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f));
				m_CurrentTask->SetVector(Vector(1.0f, 0, 0));
				m_CurrentTask->SetInt(pev->health);
			}

			if (pev->health >= pev->max_health || m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				if (m_CurrentTask->TaskVector().x == 1.0f)
					BotChat(BOT_CHAT_THANKS, pSupplier);

				m_bAcceptHealth = false;
				bDone = true;
			}
			else
			{
				StopMoving();
				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;















			}
		}
		break;
		case BOT_TASK_WAIT_FOR_ENTITY:
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();

			if (pTaskEdict != nullptr)
			{
				if (BotFunc_EntityIsMoving(&pTaskEdict->v))
				{
					StopMoving();
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
				}
				else
					bDone = true;
			}
			else
				bTaskFailed = true;
		}
		break;
		case BOT_TASK_HIDE:

			Duck();
			StopMoving();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else
			{
				bDone = m_CurrentTask->TaskFloat() < gpGlobals->time;
			}

			break;
		case BOT_TASK_ASSEMBLE_SQUAD:
		{
			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;

			if (gBotGlobals.IsNS())
			{
				if (IsGorge())
				{
					bTaskFailed = true;
					break;
				}
			}

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(4.0f, 6.0f));
				m_CurrentTask->SetInt(1);
			}
			else
			{
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					bDone = true;
					break;
				}
			}

			if (m_stSquad == nullptr)
			{
				int i;
				edict_t* pEntity;

				dataStack<edict_t*> theTeamList;

				for (i = 1; i <= gpGlobals->maxClients; i++)
				{
					pEntity = INDEXENT(i);

					if (pEntity == nullptr)
						continue;
					if (pEntity == m_pEdict)
						continue;
					if (!EntityIsAlive(pEntity))
						continue;
					if (UTIL_GetTeam(pEntity) != GetTeam())
						continue;

					if (IsInVisibleList(pEntity))
					{
						if (!IsEnemy(pEntity))
						{
							if (gBotGlobals.IsNS() && gBotGlobals.IsCombatMap())
							{
								if (!IsGorge() && pEntity->v.iuser3 == AVH_USER3_ALIEN_PLAYER2)
									continue;
							}

							theTeamList.Push(pEntity);
						}
					}
				}

				if (!theTeamList.IsEmpty())
				{
					dataStack <edict_t*> tempStack = theTeamList;
					edict_t* pBest = nullptr;
					float fFactor;
					float fBestFactor = 0;

					while (!tempStack.IsEmpty())
					{
						pEntity = tempStack.ChooseFromStack();

						fFactor = DistanceFromEdict(pEntity);

						if (!pBest || fFactor < fBestFactor)
						{
							pBest = pEntity;
							fBestFactor = fFactor;
						}
					}

					if (pBest != nullptr)
						m_stSquad = gBotGlobals.m_Squads.AddSquadMember(pBest, m_pEdict);

					theTeamList.Destroy();
				}
			}
		}
		break;
		case BOT_TASK_CROUCH:
		{
			Duck();

			if (!m_CurrentTask->TaskInt())
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}
			else if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				bDone = true;
			}
		}
		break;
		case BOT_TASK_WAIT_FOR_ORDERS:
			if (m_bHasOrder || EntityIsCommander(nullptr))
				bDone = true;

			m_CurrentLookTask = BOT_LOOK_TASK_LOOK_AROUND;


			StopMoving();

			break;
		case BOT_TASK_SOLO_RUN:
			break;
		case BOT_TASK_BLINK:
		{
			if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_BLINKING))
			{
				bTaskFailed = true;
				break;
			}

			if (IsOnLadder() || !hasBlink())
			{
				bTaskFailed = true;
				break;
			}
			if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->GetID() != static_cast<int>(NSWeapon::BLINK))
			{
				if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
				{
					bTaskFailed = true;
					break;
				}

				AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::BLINK)));

				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
			m_CurrentTask->SetVector(m_vMoveToVector + Vector(0, 0, pev->size.z / 2));

			bDone = DistanceFrom(m_vMoveToVector, true) < std::pow(pev->size.x + pev->size.y, 0.5f) && m_vMoveToVector.z < pev->origin.z;

			PrimaryAttack();

			if (!onGround())
				Duck();
		}
		break;
		case BOT_TASK_BUILD:
		{
			edict_t* pTaskEdict = m_CurrentTask->TaskEdict();


			if (pTaskEdict == nullptr)
			{
				bTaskFailed = true;
				break;
			}
			if (EntityIsBuildable(pTaskEdict))
			{
				Vector vPlayer = pev->origin;
				Vector vBuilding = EntityOrigin(pTaskEdict);
				float fDistance = (vBuilding - vPlayer).Length2D();
				float fSize = pTaskEdict->v.size.Length2D();

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;


				if (fDistance < fSize)
				{
					if (RANDOM_LONG(0, 100) > 0)
						Use();

					StopMoving();






				}
				else
				{
					SetMoveVector(vBuilding);
				}

			}
			else
				bDone = true;

		}
		break;
		case BOT_TASK_USE_DOOR_BUTTON:
		{
			edict_t* pDoor = m_CurrentTask->TaskEdict();

			if (pDoor == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pButton = BotFunc_FindNearestButton(pev->origin, &pDoor->v);

			if (pButton != nullptr)
			{
				m_Tasks.FinishedCurrentTask();
				AddPriorityTask(CBotTask(BOT_TASK_USE, m_CurrentTask->GetScheduleId(), pButton));
				AddPriorityTask(CBotTask(BOT_TASK_FIND_PATH, m_CurrentTask->GetScheduleId(), pButton));
			}
			else
			{
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_USE:
		{
			int iState = m_CurrentTask->TaskInt();

			if (iState != -2 && iState != -1 && !m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pToUse = m_CurrentTask->TaskEdict();

			if (pToUse == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			if (gBotGlobals.IsMod(MOD_DMC) && pToUse->v.health > 0)
			{
				m_Tasks.FinishedCurrentTask();
				UpdateCondition(BOT_CONDITION_SEE_ENEMY);
				AddPriorityTask(CBotTask(BOT_TASK_NORMAL_ATTACK, 0, pToUse, 0, gpGlobals->time + 2.0f));
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;
			StopMoving();

			if (iState == 1)
			{
				float fUseTime = m_CurrentTask->TaskVector().x;

				if (fUseTime == 0.0f)
				{
					fUseTime = gpGlobals->time + m_CurrentTask->TaskFloat();

					m_CurrentTask->SetVector(Vector(fUseTime, 0, 0));
				}

				Use();

				if (fUseTime > gpGlobals->time)
				{
					if (!std::strncmp(STRING(pToUse->v.classname), "momentary", 9))
					{
						bDone = true;

						if (*STRING(pToUse->v.target))
						{
							edict_t* pDoor = nullptr;

							while ((pDoor = UTIL_FindEntityByTargetname(pDoor, STRING(pToUse->v.target))) != nullptr)
							{
								if (BotFunc_EntityIsMoving(&pDoor->v))
								{
									bDone = false;
									break;
								}
							}
						}
					}
				}
				else
					bDone = fUseTime <= gpGlobals->time;
			}
			else
			{
				bool bUse = false;

				if (pToUse)
				{





					Vector vEntityOrigin = EntityOrigin(pToUse);

					float fDistance2d = (vEntityOrigin - pev->origin).Length2D();

					if (fDistance2d < 24)
					{
						float fzComp = std::fabs(vEntityOrigin.z - pev->origin.z);

						if (fzComp > MAX_JUMP_HEIGHT)
						{
							bTaskFailed = true;
							break;
						}
					}


					if (iState == -1 || DistanceFrom(vEntityOrigin) < 72)
					{
						if (UTIL_IsFacingEntity(pev, &pToUse->v))
						{
							if (m_CurrentTask->TaskInt() == -1)
							{
								if (RANDOM_LONG(0, 1))
								{
									Use();
									bDone = true;
								}
								break;
							}
							bUse = true;
						}
					}
					else
						SetMoveVector(vEntityOrigin);
				}
				else
					bUse = true;

				if (bUse)
				{
					m_CurrentTask->SetInt(1);
					Use();
				}
			}
		}
		break;
		case BOT_TASK_USE_HEV_CHARGER:
		{
			if (!m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pCharger = m_CurrentTask->TaskEdict();

			if (pCharger == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			bDone = pev->armorvalue >= VALVE_MAX_NORMAL_BATTERY || pCharger->v.frame != 0.0f;

			if (bDone == false)
			{
				Vector vOrigin = EntityOrigin(pCharger);

				if (DistanceFrom(vOrigin) > 72)
				{
					SetMoveVector(vOrigin);
				}
				else
				{
					if (RANDOM_LONG(0, 100))
						Use();

					StopMoving();
				}
			}
		}
		break;
		case BOT_TASK_USE_HEALTH_CHARGER:
		{
			if (!m_CurrentTask->HasPath())
			{
				bTaskFailed = true;
				break;
			}

			edict_t* pCharger = m_CurrentTask->TaskEdict();

			if (pCharger == nullptr)
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

			bDone = pev->health >= pev->max_health || pCharger->v.frame != 0.0f;

			if (bDone == false)
			{
				Vector vOrigin = EntityOrigin(pCharger);

				if (RANDOM_LONG(0, 100))
					Use();

				if (DistanceFrom(vOrigin) > 72)
				{
					SetMoveVector(vOrigin);
				}
				else
				{
					if (RANDOM_LONG(0, 100))
						Use();

					StopMoving();
				}
			}
		}
		break;
		case BOT_TASK_DEFEND:

			if (m_CurrentTask->TaskFloat() == 0.0f)
				m_CurrentTask->SetFloat(gpGlobals->time + RANDOM_FLOAT(20.0f, 80.0f));

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				bDone = true;

			if (gBotGlobals.IsMod(MOD_TS))
			{
				if (m_iTS_State != TS_State_Stunt)
					AltButton();
				else
					StopMoving();
			}
			else
				StopMoving();

			break;
		case BOT_TASK_USE_TANK:
		{
			edict_t* pTank = m_CurrentTask->TaskEdict();

			if (pTank != nullptr)
			{
				float fDist;

				fDist = DistanceFromEdict(pTank);

				if (!CanUseTank(pTank))
				{
					bTaskFailed = true;
					break;
				}

				if (!IsUsingTank())
				{
					UpdateCondition(BOT_CONDITION_CANT_SHOOT);

					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_EDICT;

					if (pev->origin.x < pTank->v.absmin.x || pev->origin.x > pTank->v.absmax.x ||
						(pev->origin.y < pTank->v.absmin.y || pev->origin.y > pTank->v.absmax.y) ||
						(pev->origin.z < pTank->v.absmin.z || pev->origin.z > pTank->v.absmax.z))
					{
						SetMoveVector(EntityOrigin(pTank));
					}
					else
					{
						if (UTIL_IsFacingEntity(pev, &pTank->v))
						{
							if (RANDOM_LONG(0, 1))
							{
								Use();
								m_pTank = pTank;
							}
						}
					}
				}
				else
				{
					m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;

					if (m_CurrentTask->TaskInt() == 0)
					{
						pTank = nullptr;

						while ((pTank = UTIL_FindEntityInSphere(pTank, pev->origin, 72)) != nullptr)
						{
							if (std::strcmp("func_tank", STRING(pTank->v.classname)) == 0 ||
								std::strcmp("func_tankmortar", STRING(pTank->v.classname)) == 0 ||
								std::strcmp("func_tankrocket", STRING(pTank->v.classname)) == 0)
							{
								break;
							}
						}

						m_fNextUseTank = m_CurrentTask->TaskFloat() + RANDOM_FLOAT(5.0f, 20.0f);

						if (pTank == nullptr)
						{
							bTaskFailed = true;
							break;
						}

						m_CurrentTask->SetVector(pev->origin + (AbsOrigin(pTank) - pev->origin).Normalize() * 256);

						m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
						m_CurrentTask->SetInt(1);

					}

					StopMoving();

					if (m_CurrentTask->TaskFloat() < gpGlobals->time)
					{
						bDone = true;
						break;
					}
				}
			}
			else
			{
				bTaskFailed = true;
				break;
			}
		}
		break;
		case BOT_TASK_WAIT:

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_CurrentTask->SetInt(1);
			}

			if (m_CurrentTask->TaskFloat() < gpGlobals->time)
			{
				bDone = true;
				break;
			}

			StopMoving();

		break;
		case BOT_TASK_WEB:
		{
			if (!hasWeb() || m_iCurrentWaypointIndex == -1 || m_iPrevWaypointIndex == -1 || m_iCurrentWaypointIndex == m_iPrevWaypointIndex)
			{
				if (m_iLastFailedTask != BOT_TASK_WEB && hasWeb())
				{
					m_iCurrentWaypointIndex = NavCurrentPoint(this, WaypointLocations.NearestWaypoint(pev->origin, REACHABLE_RANGE, m_iPrevWaypointIndex, true, false, true));
					m_iLastFailedTask = BOT_TASK_WEB;
					break;
				}

				bTaskFailed = true;
				break;
			}

			if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon->GetID() != static_cast<int>(NSWeapon::WEBSPINNER))
			{
				if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
				{
					bTaskFailed = true;
					break;
				}

				AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::WEBSPINNER)));

				break;
			}

			StopMoving();

			switch (m_CurrentTask->TaskInt())
			{
			case 0:
			{
				Vector wallLeft = CrossProduct((WaypointOrigin(m_iCurrentWaypointIndex) - WaypointOrigin(m_iPrevWaypointIndex)).Normalize(), Vector(0, 0, 1));

				m_CurrentTask->SetVector(pev->origin + wallLeft * 512.0f);

				m_CurrentTask->SetFloat(gpGlobals->time + 1.5f);
				m_CurrentTask->SetInt(1);
			}
			break;
			case 1:
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					Vector wallRight = CrossProduct((WaypointOrigin(m_iCurrentWaypointIndex) - WaypointOrigin(m_iPrevWaypointIndex)).Normalize(), Vector(0, 0, 1));

					PrimaryAttack();

					m_CurrentTask->SetVector(pev->origin - wallRight * 512.0f);

					m_CurrentTask->SetFloat(gpGlobals->time + 1.5f);
					m_CurrentTask->SetInt(2);
				}
				break;
			case 2:
				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					PrimaryAttack();

					bDone = true;
				}
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_FACE_TASK_VECTOR;
		}
		break;
		case BOT_TASK_DEPLOY_MINES:
			if (m_pEnemy != nullptr)
			{
				bDone = true;
				break;
			}

			if (gBotGlobals.IsNS())
			{
				CBotWeapon* pMines = m_Weapons.GetWeapon(static_cast<int>(NSWeapon::MINE));

				if (m_CurrentTask->TaskFloat() == 0.0f)
					m_CurrentTask->SetFloat(gpGlobals->time + 0.5f);

				if (!HasWeapon(static_cast<int>(NSWeapon::MINE)))
				{
					bDone = true;
					break;
				}

				if (pMines->OutOfAmmo())
				{
					bDone = true;
					break;
				}

				if (!pMines->HasWeapon(m_pEdict))
				{
					bDone = true;
					break;
				}

				if (m_pCurrentWeapon == nullptr || m_pCurrentWeapon != pMines)
				{
					if (m_iLastFailedTask == BOT_TASK_CHANGE_WEAPON)
					{
						bTaskFailed = true;
						break;
					}

					AddPriorityTask(CBotTask(BOT_TASK_CHANGE_WEAPON, 0, nullptr, static_cast<int>(NSWeapon::MINE)));

					break;
				}

				m_CurrentLookTask = BOT_LOOK_TASK_FACE_GROUND;

				if (m_CurrentTask->TaskFloat() < gpGlobals->time)
				{
					PrimaryAttack();
					m_CurrentTask->SetFloat(gpGlobals->time + 0.75f);

					if (m_CurrentTask->TaskInt() > 3)
						bDone = true;

					m_CurrentTask->SetInt(m_CurrentTask->TaskInt() + 1);
				}
				else if (m_CurrentTask->TaskFloat() + 10.0f < gpGlobals->time)
				{
					bTaskFailed = true;
					break;
				}
			}
			else
				bTaskFailed = true;
			break;
		case BOT_TASK_SEARCH_FOR_ENEMY:
			if (m_pEnemy || HasCondition(BOT_CONDITION_SEE_ENEMY))
			{
				bTaskFailed = true;
				break;
			}

			m_CurrentLookTask = BOT_LOOK_TASK_SEARCH_FOR_ENEMY;

			StopMoving();

			if (m_CurrentTask->TaskInt() == 0)
			{
				m_CurrentTask->SetFloat(gpGlobals->time + m_CurrentTask->TaskFloat());
				m_fSearchEnemyTime = m_CurrentTask->TaskFloat();
				m_CurrentTask->SetInt(1);
			}
			else
			{
				if (m_CurrentTask->TaskFloat() <= gpGlobals->time)
					bDone = true;
			}

			break;
		default:
			break;
		}

		m_CurrentTask = m_Tasks.CurrentTask();

		if (m_CurrentTask)
		{
			if (bTaskFailed)
			{
				BotEvent(BOT_EVENT_FAIL_TASK);

				if (m_CurrentTask->Task() == BOT_TASK_FIND_PATH)
				{
					m_iLastFailedWaypoint = -1;
				}

				m_iLastFailedTask = m_CurrentTask->Task();
				m_iLastFailedSchedule = m_CurrentTask->GetScheduleDesc();
				m_fFailedTaskTime = gpGlobals->time;

				bDone = true;
			}

			if (m_CurrentTask->Task() == BOT_TASK_FIND_PATH)
			{
				if (!m_Tasks.NoTasksLeft())
				{
					if (m_CurrentTask->HasPath() == false)
					{
						if (bPathFound)
						{
							m_bMoveToIsValid = true;
						}

						m_CurrentTask->SetPathInfo(bPathFound);
					}
				}
			}

			if (bDone)
			{
				CBotTask LastTask = *m_CurrentTask;

				BotEvent(BOT_EVENT_COMPLETE_TASK);

				m_iLastFailedTask = BOT_TASK_NONE;

				m_iLastBotTask = m_CurrentTask->Task();

				m_Tasks.FinishedCurrentTask(bTaskFailed);

				if (LastTask.Task() == BOT_TASK_NORMAL_ATTACK)
					m_pEnemy = nullptr;
			}
		}

		if (TaskToAdd.Task() != BOT_TASK_NONE)
			AddPriorityTask(TaskToAdd);

	}
}

bool CBot::CanFly() const
{
	return IsLerk() || (IsMarine() && HasJetPack())
		|| ((gBotGlobals.IsMod(MOD_GEARBOX) && HasWeapon(static_cast<int>(GearboxWeapon::GRAPPLE)))
			|| gBotGlobals.IsMod(MOD_DMC));
}

bool CBot::PrimaryAttack() const
{



	if (pev->button & IN_RELOAD)
		return false;

	if (m_pCurrentWeapon && gBotGlobals.IsNS())
	{
		switch (m_pCurrentWeapon->GetID())
		{
		case static_cast<int>(NSWeapon::LEAP):
			Impulse(ALIEN_ABILITY_LEAP);
			break;
		case static_cast<int>(NSWeapon::BLINK):
			Impulse(ALIEN_ABILITY_BLINK);
			break;
		case static_cast<int>(NSWeapon::CHARGE):
			Impulse(ALIEN_ABILITY_CHARGE);
			break;
		default:
			break;
		}
	}

	pev->button |= IN_ATTACK;

	return true;
}

void CBot::CheckStuck()
{
	const eClimbType iCurrentClimbState = GetClimbType();

	bool bCheckIfStuck = false;


	if (constexpr float epsilon = 0.00001f; std::abs(gBotGlobals.m_fBotStuckSpeed - -1.0f) > epsilon)
	{
		m_CurrentTask = m_Tasks.CurrentTask();

		bCheckIfStuck = m_fIdealMoveSpeed > 0 && m_bMoveToIsValid && pev->waterlevel < 3 &&
			(!m_CurrentTask || (m_CurrentTask->Task() == BOT_TASK_FIND_PATH || m_CurrentTask->Task() == BOT_TASK_MOVE_TO_VECTOR));

		if (bCheckIfStuck)
		{
			switch (gBotGlobals.m_iCurrentMod)
			{
			case MOD_NS:
				if (IsAlien())
				{
					bCheckIfStuck = !IsGestating();
				}
				else if (IsMarine())
				{
					if (!m_CurrentTask)
					{
						bCheckIfStuck = EntityIsCommander(nullptr);
					}
					if (bCheckIfStuck)
					{
						bCheckIfStuck = (pev->flags & MASK_DIGESTING) == 0;
					}
				}
				break;
			default:
				break;
			}
		}
	}

	if (bCheckIfStuck)
	{
		if (pev->pContainingEntity != m_pEdict)
			m_bKill = true;
		if (m_fLastNoMove == 0.0f)
		{
			if (m_f3dVelocity <= gBotGlobals.m_fBotStuckSpeed)
				m_fLastNoMove = gpGlobals->time;
		}
		else
		{
			if (m_f3dVelocity > gBotGlobals.m_fBotStuckSpeed)
				m_fLastNoMove = 0.0f;
			else if (m_fLastNoMove + 8.0f < gpGlobals->time)
			{
				m_fLastNoMove = 0.0f;
				m_bKill = true;
			}
		}
	}
	else
		m_fLastNoMove = 0.0f;

	if (m_fStuckTime == 0.0f)
	{
		if (pev->waterlevel != 3)
		{
			if (iCurrentClimbState != BOT_CLIMB_NONE)
			{
				const int iLadderDir = GetLadderDir();

				pev->button &= ~IN_JUMP;

				if (iLadderDir == 1)
				{
					if (pev->velocity.z < BOT_STUCK_CLIMB_SPEED)
						m_fStuckTime = gpGlobals->time;
				}
				else if (iLadderDir == -1)
				{
					if (pev->velocity.z > -BOT_STUCK_CLIMB_SPEED)
						m_fStuckTime = gpGlobals->time;
				}
			}
			else if (pev->flags & FL_DUCKING)
			{
				if (m_f2dVelocity < m_fMoveSpeed / 4)
					m_fStuckTime = gpGlobals->time;
			}
			else if (m_f2dVelocity < m_fMoveSpeed / 2)
				m_fStuckTime = gpGlobals->time;
		}
		else
		{
			if (m_f3dVelocity < BOT_STUCK_SWIM_SPEED)
			{
				m_fStuckTime = gpGlobals->time;
			}
		}
	}
	else if (m_fStuckTime + 2.0f < gpGlobals->time)
	{
		if (pev->waterlevel == 3)
		{
			TraceResult tr;

			m_fUpTime = gpGlobals->time + RANDOM_FLOAT(2.0f, 3.0f);

			UTIL_TraceLine(GetGunPosition(), GetGunPosition() + Vector(0, 0, 64.0f), ignore_monsters, dont_ignore_glass, m_pEdict, &tr);

			if (tr.flFraction < 1.0f)
				m_fUpSpeed = -m_fMaxSpeed;
			else
				m_fUpSpeed = m_fMaxSpeed;
		}
		else
		{
			if (iCurrentClimbState != BOT_CLIMB_NONE)
			{
				if (m_fStuckTime + 4.0f < gpGlobals->time)
					UnSetLadderAngleAndMovement();
				else
					return;
			}
			else
				JumpAndDuck();

			if (IsSkulk())
				pev->button |= IN_FORWARD;

			m_iLastFailedWaypoint = m_iCurrentWaypointIndex;

			NavLinkFailed(this, m_iPrevWaypointIndex, m_iCurrentWaypointIndex);

			if (m_iCurrentWaypointIndex != -1 && m_iPrevWaypointIndex != -1)
			{
				bool m_bFailPath = true;

				if (gBotGlobals.IsNS() && (IsMarine() && m_iOrderType != ORDERTYPE_UNDEFINED))
					m_bFailPath = false;

				if (m_bFailPath)
				{
					PATH* pPath = BotNavigate_FindPathFromTo(m_iPrevWaypointIndex, m_iCurrentWaypointIndex, m_iTeam);

					if (pPath)
						m_stFailedPaths.AddFailedPath(pPath);
				}
			}

			m_CurrentTask = m_Tasks.CurrentTask();

			if (m_CurrentTask)
				m_CurrentTask->SetPathInfo(false);

			if (m_fStrafeTime < gpGlobals->time)
			{
				if (BotCheckWallOnLeft(this))
				{
					m_fStrafeTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 2.5f);
					m_fStrafeSpeed = m_fMaxSpeed;
				}
				else if (BotCheckWallOnRight(this))
				{
					m_fStrafeTime = gpGlobals->time + RANDOM_FLOAT(1.5f, 2.5f);
					m_fStrafeSpeed = -m_fMaxSpeed;
				}
			}
		}

		m_fStuckTime = 0.0f;
	}
	else if (m_fStuckTime + 1.0f < gpGlobals->time)
	{
		if (iCurrentClimbState == BOT_CLIMB_NONE)
			JumpAndDuck();

		gotStuck();
	}
	else
	{
		if (pev->waterlevel == 3)
		{
			if (m_f3dVelocity >= BOT_STUCK_SWIM_SPEED)
			{
				m_fStuckTime = 0.0f;
			}
		}
		else if (iCurrentClimbState != BOT_CLIMB_NONE)
		{
			const int iLadderDir = GetLadderDir();

			if (iLadderDir == 1)
			{
				if (pev->velocity.z >= BOT_STUCK_CLIMB_SPEED)
					m_fStuckTime = 0.0f;
			}
			else if (iLadderDir == -1)
			{
				if (pev->velocity.z <= -BOT_STUCK_CLIMB_SPEED)
					m_fStuckTime = 0.0f;
			}
		}
		else if (pev->flags & FL_DUCKING)
		{
			if (m_f2dVelocity >= m_fMoveSpeed / 4)
				m_fStuckTime = 0.0f;
		}
		else if (m_f2dVelocity >= m_fMoveSpeed / 2)
			m_fStuckTime = 0.0f;
	}

}

void CBotReputation::printRep(const CBot* forBot, edict_t* pPrintTo) const
{
	const CClient* pClient = gBotGlobals.m_Clients.GetClientByRepId(m_iPlayerRepId);
	const char* szName = STRING(pClient->GetPlayer()->v.netname);
	char* szBotName = forBot->m_szBotName;

	switch (m_iRep)
	{
	case 0:
		BotMessage(pPrintTo, 0, "%s really hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 1:
		BotMessage(pPrintTo, 0, "%s hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 2:
		BotMessage(pPrintTo, 0, "%s kind of hates %s (%d)", szBotName, szName, m_iRep);
		break;
	case 3:
		BotMessage(pPrintTo, 0, "%s doesn't like %s (%d)", szBotName, szName, m_iRep);
		break;
	case 4:
	case 5:
	case 6:
		BotMessage(pPrintTo, 0, "%s likes %s (%d)", szBotName, szName, m_iRep);
		break;
	case 7:
		BotMessage(pPrintTo, 0, "%s really likes %s (%d)", szBotName, szName, m_iRep);
		break;
	case 8:
		BotMessage(pPrintTo, 0, "%s loves %s (%d)", szBotName, szName, m_iRep);
		break;
	case 9:
		BotMessage(pPrintTo, 0, "%s really loves %s (%d)", szBotName, szName, m_iRep);
		break;
	case 10:
		BotMessage(pPrintTo, 0, "%s LURRVESS %s !!! (%d)", szBotName, szName, m_iRep);
		break;
	}
}

void CBot::UseTank(edict_t* pTank)
{
	const int iSchedId = m_Tasks.GetNewScheduleId();

	m_pTank = pTank;

	AddPriorityTask(CBotTask(BOT_TASK_USE_TANK, iSchedId, pTank, 0, RANDOM_FLOAT(12.0f, 22.0f)));


	m_Tasks.GiveSchedIdDescription(iSchedId, BOT_SCHED_USE_TANK);
}

bool CBot::IsUsingTank() const
{
	if (m_pTank)
	{
		if (std::strcmp(STRING(m_pTank->v.netname), STRING(m_pEdict->v.netname)) == 0)
		{
			return true;
		}
	}

	return false;
}

void CBot::workEnemyCosts(edict_t* pEntity, const Vector& vOrigin, const float fDistance)
{
	if (m_fNextWorkRangeCosts > gpGlobals->time)
		return;

	if (fDistance > 768.0f)
		return;

	constexpr int mid = BOT_COST_BUCKETS / 2;
	int enemyState;

	if (isInAnimate(pEntity))
		enemyState = 2;
	else if (IsEnemy(pEntity))
		enemyState = 1;
	else
	{
		const char* szClassname = const_cast<char*>(STRING(pEntity->v.classname));
		if ((pEntity->v.deadflag != DEAD_NO && std::strcmp(szClassname, "monster_robogrunt") == 0) ||
			UTIL_IsGrenadeRocket(pEntity))
			enemyState = 3;
		else if (EntityIsAlive(pEntity))
			enemyState = 0;
		else
			enemyState = 2;
	}

	for (int x = 0; x < BOT_COST_BUCKETS; x++)
	{
		const int posx = x - mid;

		for (int y = 0; y < BOT_COST_BUCKETS; y++)
		{
			const int posy = y - mid;

			float fCost = fRangeCosts[x][y];

			fCost += m_GASurvival->get(enemyState) / (fDistance * fDistance) * (pEntity->v.size.Length() / pev->size.Length());

			fRangeCosts[x][y] = fCost;

			if (fCost < m_fLowestEnemyCost)
			{
				Vector pos = Vector(static_cast<float>(posx) * BOT_COST_RANGE, static_cast<float>(posy) * BOT_COST_RANGE, pev->origin.z);

				m_fLowestEnemyCost = fCost;
				m_vLowestEnemyCostVec = pev->origin + pos;
			}
		}
	}
}

void CBot::decideJumpDuckStrafe(const float fEnemyDist, const Vector& vEnemyOrigin)
{
	std::vector<ga_value> inputs;

	dec_jump->setWeights(m_pPersonalGAVals, 0, 5);
	dec_duck->setWeights(m_pPersonalGAVals, 5, 5);
	dec_strafe->setWeights(m_pPersonalGAVals, 10, 5);

	inputs.emplace_back(pev->velocity.Length() / pev->size.Length());
	inputs.emplace_back(fEnemyDist * 0.01f);
	inputs.emplace_back((vEnemyOrigin.z - pev->origin.z) * 0.1f);
	if (m_pEnemy)
		inputs.emplace_back(pev->size.Length() / m_pEnemy->v.size.Length());
	else
		inputs.emplace_back(1);

	inputs.emplace_back(pev->flags & FL_ONGROUND && pev->movetype == MOVETYPE_WALK);

	dec_jump->input(inputs);
	dec_duck->input(inputs);
	dec_strafe->input(inputs);

	dec_jump->execute();
	dec_duck->execute();
	dec_strafe->execute();

	if (dec_jump->fired())
		Jump();
	if (dec_duck->fired())
		JumpAndDuck();
	if (m_fStrafeTime + 0.75f < gpGlobals->time)
	{
		const float fout = dec_strafe->getOutput();

		if (fout >= 0.75f || fout <= 0.25f)
			m_fStrafeSpeed = fout * m_fMaxSpeed;
	}

	inputs.clear();

	m_bUsedMelee = true;
}

bool CBot::hasWeb() const
{
	return m_Weapons.HasWeapon(m_pEdict, static_cast<int>(NSWeapon::WEBSPINNER));
}

bool CBot::isInAnimate(const edict_t* pEntity)
{
	return (pEntity->v.flags & (FL_WORLDBRUSH | FL_DORMANT | FL_KILLME)) > 0;
}

bool CBot::isFriendly(const edict_t* pEntity) const
{
	if (pEntity->v.team == m_pEdict->v.team)
		return true;

	if (pEntity->v.team == 0 && pEntity->v.health > 0)
		return true;

	return false;
}

void CBot::clearEnemyCosts()
{
	std::memset(fRangeCosts, 0, sizeof(float) * (BOT_COST_BUCKETS * BOT_COST_BUCKETS));

	m_fLowestEnemyCost = 99999.0f;
	m_vLowestEnemyCostVec = pev->origin;

	if (WantToFindEnemy())
	{
		edict_t* pOldEnemy = m_pEnemy;
		m_pEnemy = FindEnemy();

		if (pOldEnemy != m_pEnemy)
		{
			if (pOldEnemy)
				EnemyDown(pOldEnemy);
			if (m_pEnemy)
				EnemyFound(m_pEnemy);
		}
	}
	else
		m_pEnemy = nullptr;
}