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







#ifndef __BOT_H__
#define __BOT_H__

#include "generic_class.h"
#include "bot_const.h"
#include "bot_menu.h"
#include "bot_weapons.h"
#include "bot_client.h"
#include "megahal.h"
#include "bot_ga.h"
#include "bits.h"
#include "nn.h"

#include <vector>
#include <queue>

#ifdef _WIN32
#define strcmpi _strcmpi
#endif

#ifndef RCBOT_META_BUILD


#ifndef linux
typedef int (FAR* GETENTITYAPI)(DLL_FUNCTIONS*, int);
typedef int (FAR* GETNEWDLLFUNCTIONS)(NEW_DLL_FUNCTIONS*, int*);
typedef void (DLLEXPORT* GIVEFNPTRSTODLL)(enginefuncs_t*, globalvars_t*);
typedef void (FAR* LINK_ENTITY_FUNC)(entvars_t*);
#else

#include <dlfcn.h>
#define GetProcAddress dlsym

typedef int bool;

typedef int (*GETENTITYAPI)(DLL_FUNCTIONS*, int);
typedef int (*GETNEWDLLFUNCTIONS)(NEW_DLL_FUNCTIONS*, int*);
typedef void (*GIVEFNPTRSTODLL)(enginefuncs_t*, globalvars_t*);
typedef void (*LINK_ENTITY_FUNC)(entvars_t*);

#endif

#endif

class AvHBaseBuildable;

typedef void (*CONSTRUCT_USE)(AvHBaseBuildable*, CBaseEntity*, int);

void safefree(void** p);
int GetMessageID(const char* szMsg);

#ifdef RCBOT_META_BUILD
void GetGameDirectory(char* szDir);
#endif


int GetPlayerRepId(const char* szPlayerName);
int GetPlayerEdictRepId(edict_t* pEdict);

void BotFunc_ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate);
bool UTIL_FriendlyHatesPlayer(edict_t* pEntity, edict_t* pPlayer);
edict_t* UTIL_getEntityInFront(edict_t* pEntity);
void ExplosionCreate(const Vector& center, const Vector& angles, edict_t* pOwner, float magnitude, bool doDamage);
Vector UTIL_GetGroundVector(edict_t* pEdict);
bool UTIL_EntityIsHive(const edict_t* pEdict);
int UTIL_CountEntitiesInRange(const char* classname, const Vector& vOrigin, float fRange);
int UTIL_SentryLevel(const edict_t* pEntity);
void RadiusDamage(Vector vecSrc, entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, float flRadius, int iClassIgnore, int bitsDamageType);
void UTIL_BotScreenShake(const Vector& center, float amplitude, float frequency, float duration, float radius);
edict_t* UTIL_GetPlayerByPlayerId(int id);
Vector UTIL_FurthestVectorAroundYaw(CBot* pBot);
int UTIL_ClassOnTeam(int iClass, int iTeam);
bool UTIL_EntityHasClassname(const edict_t* pEntity, const char* classname);
bool IsCarryEnt(const edict_t* pEntity);
float UTIL_GetPlayerEnergy(const entvars_t* pev);
int UTIL_NS_GetMaxArmour(const edict_t* pEntity);
edict_t* UTIL_GetCommander();
int UTIL_CountEntities(const char* classname);
edict_t* BotFunc_FindRandomEntity(const char* szClassname);
bool UTIL_IsGrenadeRocket(const edict_t* pEntity);
bool BotFunc_IsLongRangeWeapon(int iId);
bool BotFunc_IncreaseRep(int iRep, float fInfo = 0.0f, float fSkill = 0.0f);
bool BotFunc_DecreaseRep(int iRep, float fInfo = 0.0f, float fSkill = 0.0f);
int BotFunc_GetRepArrayNum(int iRep);
void BotFunc_TraceToss(edict_t* ent, edict_t* ignore, TraceResult* tr);

CBaseEntity* CreateEnt(char* szName, const Vector& vecOrigin, const Vector& vecAngles, edict_t* pentOwner);

bool UTIL_PlayerStandingOnEntity(edict_t* pEntity, int team, edict_t* pIgnore = nullptr);

bool BotFunc_FillString(char* string, const char* fill_point, const char* fill_with, size_t max_len);

bool	EntityIsBuildable(const edict_t* pEdict);
bool    EntityIsWeldable(edict_t* pEntity);
bool	EntityIsAlive(const edict_t* pEdict);
bool	EntityIsMarine(edict_t* pEdict);
bool	EntityIsAlien(edict_t* pEdict);
bool    EntityIsCommander(const edict_t* pEdict);
bool    EntityIsSelectable(const edict_t* pEdict);
bool	EntityIsMarineStruct(const edict_t* pEdict);
bool	EntityIsAlienStruct(const edict_t* pEdict);

edict_t* BotFunc_NS_MarineBuild(int iUser3, const char* szClassname, Vector vOrigin, edict_t* pEntityUser = nullptr, bool bBuilt = false);
edict_t* BotFunc_NS_CommanderBuild(int iUser3, const char* szClassname, const Vector& vOrigin);
bool UTIL_IsResourceFountainUsed(const edict_t* pFountain);

#ifndef RCBOT_META_BUILD
unsigned short FixedUnsigned16(float value, float scale);
short FixedSigned16(float value, float scale);
#endif
Vector AbsOrigin(const edict_t* pEdict);
bool UTIL_TankUsed(const edict_t* pTank);
void UTIL_BotHudMessageAll(const hudtextparms_t& textparms, const char* pMessage);
void UTIL_BotHudMessage(edict_t* pEntity, const hudtextparms_t& textparms, const char* pMessage);
void UTIL_BotToolTip(edict_t* pEntity, eLanguage iLang, eToolTip iTooltip);

int strpos(char* pos, char* start);
void ReadMapConfig();
int RoundToNearestInteger(float fVal);
int Ceiling(float fVal);
bool UTIL_IsButton(const edict_t* pButton);
bool UTIL_CanStand(const Vector& origin, Vector* v_floor);

void UTIL_GetArgFromString(char** szString, char* szArg);

void UTIL_GetArgsFromString(char* szString, char* szArg1, char* szArg2, char* szArg3, char* szArg4);

edict_t* UTIL_FindEntityInSphere(edict_t* pentStart, const Vector& vecCenter,
	float flRadius);

edict_t* UTIL_FindEntityByString(edict_t* pentStart, const char* szKeyword,
	const char* szValue);

bool UTIL_AcceptablePushableVector(const edict_t* pPushable, const Vector& vOrigin);
float UTIL_EntityDistance(const entvars_t* pev, const Vector& vOrigin);
float UTIL_EntityDistance2D(const entvars_t* pev, const Vector& vOrigin);
float UTIL_GetBestPushableDistance(const edict_t* pPushable);
Vector UTIL_GetDesiredPushableVector(const Vector& vOrigin, const edict_t* pPushable);


void UTIL_PlaySoundToAll(const char* szSound);
void UTIL_PlaySound(edict_t* pPlayer, const char* szSound);

void BotPrintTalkMessageOne(edict_t* pClient, const char* fmt, ...);

bool UTIL_FuncResourceIsOccupied(const edict_t* pFuncResource);
int NS_GetPlayerLevel(int exp);
int UTIL_GetNumClients(bool bReport = false);
edict_t* UTIL_FindEntityByTarget(edict_t* pentStart, const char* szName);
edict_t* UTIL_FindEntityByClassname(edict_t* pentStart, const char* szName);
edict_t* UTIL_FindEntityByTargetname(edict_t* pentStart, const char* szName);
void		UTIL_SayText(const char* pText, edict_t* pEdict);
void		UTIL_HostSay(edict_t* pEntity, int teamonly, char* message);
int		UTIL_GetTeam(edict_t* pEntity);
int	    UTIL_GetClass(edict_t* pEntity);
int		UTIL_GetBotIndex(const edict_t* pEdict);
int		UTIL_MasterTriggered(string_t sMaster, const CBaseEntity* pActivator);
void		UTIL_ShowMenu(edict_t* pEdict, int slots, int displaytime, bool needmore, const char* pText);
void		UTIL_BuildFileName(char* filename, const char* arg1, const char* arg2 = nullptr);

edict_t* UTIL_FacingEnt(edict_t* pPlayer, bool any = false);

void     UTIL_FixAngles(Vector* vAngles);
void     UTIL_FixFloatAngle(float* fAngle);
bool		UTIL_CanBuildHive(const entvars_t* pev);

float UTIL_EntityAnglesToVector2D(const entvars_t* pev, const Vector* pOrigin);
float UTIL_EntityAnglesToVector3D(const entvars_t* pev, const Vector* pOrigin);
edict_t* UTIL_FindNearestEntity(char** szClassnames, int iNames, const Vector& vOrigin, float fRange, bool bVisible, edict_t* pIgnore = nullptr);

Vector UTIL_LengthFromVector(const Vector& relation, float length);

bool	BotFunc_FInViewCone(const Vector* pOrigin, const edict_t* pEdict);
bool	BotFunc_FVisible(const Vector& vecOrigin, edict_t* pEdict);
Vector	Center(edict_t* pEdict);
Vector	GetGunPosition(const edict_t* pEdict);
Vector	EntityOrigin(const edict_t* pEdict);

edict_t* UTIL_CheckTeleEntrance(const Vector& vOrigin, edict_t* pExit, edict_t* pOwner);
edict_t* UTIL_CheckTeleExit(const Vector& vOrigin, edict_t* pOwner, edict_t* pEntrance);

Vector UTIL_AngleBetweenOrigin(const entvars_t* pev, const Vector& vOrigin);
bool UTIL_OnGround(const entvars_t* pev);
void	ClientPrint(edict_t* pEdict, int msg_dest, const char* msg_name);
float   UTIL_YawAngleBetweenOrigin(const entvars_t* pev, const Vector& vOrigin);
bool	UTIL_IsFacingEntity(const entvars_t* pev, const entvars_t* pevEntity);
float   UTIL_AngleBetweenVectors(const Vector& vec1, const Vector& vec2);
float	UTIL_AnglesBetweenEdictOrigin(const edict_t* pEdict, const Vector& origin);

int		UTIL_PlayersOnTeam(int iTeam);
int		UTIL_SpeciesOnTeam(int iSpecies, bool bIgnoreEmbryos = false);
int		UTIL_GetNumHives();
int		UTIL_CountBuiltEntities(const char* classname);
edict_t* UTIL_GetRandomUnbuiltHive();
edict_t* UTIL_FindRandomUnusedFuncResource(const CBot* pBot);
edict_t* UTIL_UpdateSounds(const entvars_t* pev);
edict_t* UTIL_FindPlayerByTruncName(const char* name);
void strlow(char* str);
void strhigh(char* str);
void UTIL_CountBuildingsInRange(const Vector& vOrigin, float fRange, int* iDefs, int* iOffs, int* iSens, int* iMovs);
float BotFunc_DistanceBetweenEdicts(const edict_t* pEdict1, const edict_t* pEdict2);


void BotPrintTalkMessage(const char* fmt, ...);

int BotFunc_GetBitSetOf(int iId);
void BotFile_Write(const char* string);















typedef struct
{
	unsigned short	amplitude;
	unsigned short 	duration;
	unsigned short	frequency;
} ScreenShake;


class CBotReputation
{
public:
	CBotReputation()
	{
		m_iRep = 5;
		m_iPlayerRepId = -1;
	}

	CBotReputation(int iPlayerRepId, int iRep);

	bool operator == (CBotReputation Rep) const
	{
		return Rep.IsForPlayer(m_iPlayerRepId);
	}

	void UpdateRep(const int iRep)
	{
		m_iRep = iRep;
	}

	int CurrentRep() const
	{
		return m_iRep;
	}

	int GetRepId() const
	{
		return m_iPlayerRepId;
	}

	bool IsForPlayer(const int iPlayerRepId) const
	{
		return m_iPlayerRepId == iPlayerRepId;
	}

	void printRep(const CBot* forBot, edict_t* pPrintTo) const;

private:
	int m_iPlayerRepId;
	int m_iRep;
};

class CBotReputations
{
public:

	void printReps(CBot* forBot, edict_t* pPrintTo) const
	{
		dataStack<CBotReputation> tempStack = m_RepList;

		while (!tempStack.IsEmpty())
		{
			const CBotReputation* pRep = tempStack.ChoosePointerFromStack();

			if (!pRep)
				continue;

			pRep->printRep(forBot, pPrintTo);
		}
	}

	void Destroy()
	{
		m_RepList.Destroy();
	}

	CClient* GetRandomClient(int iRep) const;

	static void WriteToFile(int iBotProfile, CBotReputation* pRep);

	void RemoveSaveRep(int iBotProfile, int iPlayerRepId);

	void SaveAllRep(int iBotProfile) const;

	void AddLoadRep(int iBotProfile, int iPlayerRepId);

	void NewRep(const int iPlayerRepId)
	{
		AddRep(iPlayerRepId, BOT_MID_REP);
	}

	int AverageRepOnServer()
	{
		int iTotal = 0;
		int iNum = 0;

		if (m_RepList.IsEmpty())
			return 0;

		dataStack<CBotReputation> tempStack = m_RepList;

		while (!tempStack.IsEmpty())
		{
			const CBotReputation* pRep = tempStack.ChoosePointerFromStack();

			if (!pRep)
				continue;

			iTotal += pRep->CurrentRep();
			iNum++;
		}

		if (iNum == 0)
			return 0;

		return iTotal / iNum;
	}

	void AddRep(const int iPlayerRepId, const int iRep)
	{
		const CBotReputation* l_Rep = GetRep(iPlayerRepId);

		if (l_Rep == nullptr)
			m_RepList.Push(CBotReputation(iPlayerRepId, iRep));
	}

	CBotReputation* GetCreateRep(const int iPlayerRepId)
	{
		dataStack<CBotReputation> tempStack = m_RepList;

		while (!tempStack.IsEmpty())
		{
			CBotReputation* l_Rep = tempStack.ChoosePointerFromStack();

			if (!l_Rep)
				continue;

			if (l_Rep->IsForPlayer(iPlayerRepId))
			{
				tempStack.Init();

				return l_Rep;
			}
		}

		m_RepList.Push(CBotReputation(iPlayerRepId, BOT_MID_REP));

		return m_RepList.GetHeadInfoPointer();
	}

	CBotReputation* GetRep(const int iPlayerRepId) const
	{
		dataStack<CBotReputation> tempStack = m_RepList;

		while (!tempStack.IsEmpty())
		{
			CBotReputation* l_Rep = tempStack.ChoosePointerFromStack();

			if (!l_Rep)
				continue;

			if (l_Rep->IsForPlayer(iPlayerRepId))
			{
				tempStack.Init();

				return l_Rep;
			}
		}

		return nullptr;
	}

	int GetClientRep(const CClient* pClient) const;

	void IncreaseRep(const int iPlayerRepId) const
	{
		if (iPlayerRepId == -1)
			return;

		if (CBotReputation* l_Rep = GetRep(iPlayerRepId))
		{
			const int iNewRep = l_Rep->CurrentRep() + 1;

			if (iNewRep > BOT_MAX_REP)
				return;

			l_Rep->UpdateRep(iNewRep);
		}
		else
		{

			BugMessage(nullptr, "bad rep data... (try deleting all botprofiles/*.rcr files :-( )");
		}
	}

	void DecreaseRep(const int iPlayerRepId) const
	{
		if (iPlayerRepId == -1)
			return;

		if (CBotReputation* l_Rep = GetRep(iPlayerRepId))
		{
			const int iNewRep = l_Rep->CurrentRep() - 1;

			if (iNewRep < BOT_MIN_REP)
				return;

			l_Rep->UpdateRep(iNewRep);
		}
		else
		{

			BugMessage(nullptr, "bad rep data... (try deleting all botprofiles/*.rcr files :-( )");
		}
	}

	void Init()
	{
		m_RepList.Init();
	}

private:

	dataStack<CBotReputation> m_RepList;
};












































































































































class MyEHandle
{
private:
	int m_iSerialNumber = 0;
	edict_t* m_pEdict = nullptr;
public:
	edict_t* Get() const
	{
		try
		{
			if (m_pEdict)
			{
				if (m_iSerialNumber == m_pEdict->serialnumber)
					return m_pEdict;
			}
		}

		catch (...)
		{
			return nullptr;
		}

		return nullptr;
	}

	void Set(edict_t* pEdict)
	{
		try
		{
			m_pEdict = pEdict;

			if (pEdict)
			{
				m_iSerialNumber = m_pEdict->serialnumber;
			}
			else
				m_iSerialNumber = 0;
		}

		catch (...)
		{
			m_pEdict = nullptr;
			m_iSerialNumber = 0;
		}
	}
};

class CBotTask
{
public:

	CBotTask()
	{
		std::memset(this, 0, sizeof(CBotTask));
	}

	CBotTask(const eBotTask iTask, const int iScheduleId = 0, edict_t* pInfo = nullptr, const int iInfo = 0, const float fInfo = 0.0f,
		const Vector& vInfo = Vector(0, 0, 0), const float fTimeToComplete = -1.0f) : m_vInfo(vInfo)
	{
		m_iScheduleId = iScheduleId;

		m_Task = iTask;
		m_iInfo = iInfo;
		m_pInfo.Set(pInfo);
		m_fInfo = fInfo;
		m_bFoundPath = false;

		m_iScheduleDescription = BOT_SCHED_NONE;

		if (fTimeToComplete == -1.0f)
			m_fTimeToComplete = -1.0f;
		else
			m_fTimeToComplete = gpGlobals->time + fTimeToComplete;
	}

	bool TimedOut() const
	{
		if (m_fTimeToComplete != -1.0f)
		{
			return m_fTimeToComplete < gpGlobals->time;
		}

		return false;
	}

	float TimeToComplete() const
	{
		return m_fTimeToComplete - gpGlobals->time;
	}

	void SetVector(const Vector& vNewVector)
	{
		m_vInfo = vNewVector;
	}

	void SetFloat(const float fNewFloat)
	{
		m_fInfo = fNewFloat;
	}

	void ChangeScheduleDesc(eScheduleDesc iSchedDesc)
	{
		m_iScheduleDescription = iSchedDesc;
	}

	bool IsOfSchedule(eScheduleDesc iSchedDesc) const
	{
		return m_iScheduleDescription == iSchedDesc;
	}

	void SetInt(const int iNewInt)
	{
		m_iInfo = iNewInt;
	}

	eBotTask Task() const
	{
		return m_Task;
	}

	edict_t* TaskEdict() const
	{
		return m_pInfo.Get();
	}

	void SetEdict(edict_t* pEdict)
	{
		m_pInfo.Set(pEdict);
	}

	Vector TaskVector() const
	{
		return m_vInfo;
	}

	int TaskInt() const
	{
		return m_iInfo;
	}

	float TaskFloat() const
	{
		return m_fInfo;
	}

	bool HasPath() const
	{
		return m_bFoundPath;
	}

	void SetPathInfo(const bool bPathFound)
	{
		m_bFoundPath = bPathFound;
	}

	void SetScheduleId(const int iScheduleId)
	{
		m_iScheduleId = iScheduleId;
	}

	int GetScheduleId() const
	{
		return m_iScheduleId;
	}

	void SetTimeToComplete(const float fTime)
	{
		m_fTimeToComplete = gpGlobals->time + fTime;
	}

	bool operator == (const CBotTask& Task) const;

	const char* getTaskDescription() const
	{
		return _getTaskDescription(m_Task);
	}

	static const char* _getTaskDescription(eBotTask itask)
	{
		switch (itask)
		{
		case BOT_TASK_NONE:
			return "BOT_TASK_NONE";
		case BOT_TASK_USE_TANK:
			return "BOT_TASK_USE_TANK";
		case BOT_TASK_WAIT_FOR_LIFT:
			return "BOT_TASK_WAIT_FOR_LIFT";
		case BOT_TASK_RELOAD:
			return "BOT_TASK_RELOAD";
		case BOT_TASK_LISTEN_TO_SOUND:
			return "BOT_TASK_LISTEN_TO_SOUND";
		case BOT_TASK_FIND_ENEMY_PATH:
			return "BOT_TASK_FIND_ENEMY_PATH";
		case BOT_TASK_FOLLOW_ENEMY:
			return "BOT_TASK_FOLLOW_ENEMY";
		case BOT_TASK_FOLLOW_LEADER:
			return "BOT_TASK_FOLLOW_LEADER";
		case BOT_TASK_FIND_WEAPON:
			return "BOT_TASK_FIND_WEAPON";
		case BOT_TASK_FIND_PATH:
			return "BOT_TASK_FIND_PATH";
		case BOT_TASK_RUN_PATH:
			return "BOT_TASK_RUN_PATH";
		case BOT_TASK_PICKUP_ITEM:
			return "BOT_TASK_PICKUP_ITEM";
		case BOT_TASK_WAIT_FOR_RESOURCES:
			return "BOT_TASK_WAIT_FOR_RESOURCES";
		case BOT_TASK_GOTO_FLANK_POSITION:
			return "BOT_TASK_GOTO_FLANK_POSITION";
		case BOT_TASK_RANGE_ATTACK:
			return "BOT_TASK_RANGE_ATTACK";
		case BOT_TASK_NORMAL_ATTACK:
			return "BOT_TASK_NORMAL_ATTACK";
		case BOT_TASK_HIDE:
			return "BOT_TASK_HIDE";
		case BOT_TASK_ASSEMBLE_SQUAD:
			return "BOT_TASK_ASSEMBLE_SQUAD";
		case BOT_TASK_WAIT_FOR_ORDERS:
			return "BOT_TASK_WAIT_FOR_ORDERS";
		case BOT_TASK_SOLO_RUN:
			return "BOT_TASK_SOLO_RUN";
		case BOT_TASK_ATTACK_ENEMY:
			return "BOT_TASK_ATTACK_ENEMY";
		case BOT_TASK_CHANGE_WEAPON:
			return "BOT_TASK_CHANGE_WEAPON";
		case BOT_TASK_MOVE_TO_VECTOR:
			return "BOT_TASK_MOVE_TO_VECTOR";
		case BOT_TASK_WELD_OBJECT:
			return "BOT_TASK_WELD_OBJECT";
		case BOT_TASK_GOTO_OBJECT:
			return "BOT_TASK_GOTO_OBJECT";
		case BOT_TASK_HEAL_PLAYER:
			return "BOT_TASK_HEAL_PLAYER";
		case BOT_TASK_ALIEN_UPGRADE:
			return "BOT_TASK_ALIEN_UPGRADE";
		case BOT_TASK_BUILD_ALIEN_STRUCTURE:
			return "BOT_TASK_BUILD_ALIEN_STRUCTURE";
		case BOT_TASK_FACE_VECTOR:
			return "BOT_TASK_FACE_VECTOR";
		case BOT_TASK_FACE_EDICT:
			return "BOT_TASK_FACE_EDICT";
		case BOT_TASK_WAIT_AND_FACE_VECTOR:
			return "BOT_TASK_WAIT_AND_FACE_VECTOR";
		case BOT_TASK_AVOID_OBJECT:
			return "BOT_TASK_AVOID_OBJECT";
		case BOT_TASK_BUILD:
			return "BOT_TASK_BUILD";
		case BOT_TASK_USE:
			return "BOT_TASK_USE";
		case BOT_TASK_DEFEND:
			return "BOT_TASK_DEFEND";
		case BOT_TASK_WAIT:
			return "BOT_TASK_WAIT";
		case BOT_TASK_DEPLOY_MINES:
			return "BOT_TASK_DEPLOY_MINES";
		case BOT_TASK_USE_AMMO_DISP:
			return "BOT_TASK_USE_AMMO_DISP";
		case BOT_TASK_WALK_PATH:
			return "BOT_TASK_WALK_PATH";
		case BOT_TASK_TYPE_MESSAGE:
			return "BOT_TASK_TYPE_MESSAGE";
		case BOT_TASK_WAIT_FOR_ENTITY:
			return "BOT_TASK_WAIT_FOR_ENTITY";
		case BOT_TASK_USE_DOOR_BUTTON:
			return "BOT_TASK_USE_DOOR_BUTTON";
		case BOT_TASK_SEARCH_FOR_ENEMY:
			return "BOT_TASK_SEARCH_FOR_ENEMY";
		case BOT_TASK_ALIEN_EVOLVE:
			return "BOT_TASK_ALIEN_EVOLVE";
		case BOT_TASK_USE_HEV_CHARGER:
			return "BOT_TASK_USE_HEV_CHARGER";
		case BOT_TASK_USE_HEALTH_CHARGER:
			return "BOT_TASK_USE_HEALTH_CHARGER";
		case BOT_TASK_HUMAN_TOWER:
			return "BOT_TASK_HUMAN_TOWER";
		case BOT_TASK_THROW_GRENADE:
			return "BOT_TASK_THROW_GRENADE";
		case BOT_TASK_PUSH_PUSHABLE:
			return "BOT_TASK_PUSH_PUSHABLE";
		case BOT_TASK_SECONDARY_ATTACK:
			return "BOT_TASK_SECONDARY_ATTACK";
		case BOT_COMMAND_TASK_MOVE_TO_VECTOR:
			return "BOT_COMMAND_TASK_MOVE_TO_VECTOR";
		case BOT_COMMAND_TASK_SELECT_PLAYERS:
			return "BOT_COMMAND_TASK_SELECT_PLAYERS";
		case BOT_COMMAND_TASK_BUILD_OBJECT:
			return "BOT_COMMAND_TASK_BUILD_OBJECT";
		case BOT_COMMAND_TASK_ISSUE_ORDER:
			return "BOT_COMMAND_TASK_ISSUE_ORDER";
		case BOT_COMMAND_TASK_SELECT_POINT:
			return "BOT_COMMAND_TASK_SELECT_POINT";
		case BOT_COMMAND_TASK_SELECT_AREA:
			return "BOT_COMMAND_TASK_SELECT_AREA";
		case BOT_COMMAND_TASK_ISSUE_COMMAND:
			return "BOT_COMMAND_TASK_ISSUE_COMMAND";

































		case BOT_TASK_FIND_COVER_POS:
			return "BOT_TASK_FIND_COVER_POS";
		case BOT_TASK_USE_TELEPORT:
			return "BOT_TASK_USE_TELEPORT";
		case BOT_TASK_COMBAT_UPGRADE:
			return "BOT_TASK_COMBAT_UPGRADE";
		case BOT_TASK_CROUCH:
			return "BOT_TASK_CROUCH";
		case BOT_TASK_ACCEPT_HEALTH:
			return "BOT_TASK_ACCEPT_HEALTH";
		case BOT_TASK_BLINK:
			return "BOT_TASK_BLINK";
		case BOT_TASK_WEB:
			return "BOT_TASK_WEB";
		case BOT_TASK_WAIT_FOR_FLAG:
			return "BOT_TASK_WAIT_FOR_FLAG";
		case BOT_TASK_USE_TELEPORTER:
			return "BOT_TASK_USE_TELEPORTER";
		case BOT_TASK_WAIT_FOR_BOT_AT_WPT:
			return "BOT_TASK_WAIT_FOR_BOT_AT_WPT";
		case BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD:
			return "BOT_TASK_WAIT_FOR_RESOURCE_TOWER_BUILD";
		case BOT_TASK_IMPULSE:
			return "BOT_TASK_IMPULSE";
		case BOT_TASK_DROP_WEAPON:
			return "BOT_TASK_DROP_WEAPON";
		case BOT_TASK_SENSE_ENEMY:
			return "BOT_TASK_SENSE_ENEMY";
		}

		return "Unknown";
	}

	eScheduleDesc GetScheduleDesc() const
	{
		return m_iScheduleDescription;
	}

	const char* getScheduleDescription() const
	{
		switch (m_iScheduleDescription)
		{
		case BOT_SCHED_NONE:
			return "BOT_SCHED_NONE";
		case BOT_SCHED_USE_LIFT:
			return "BOT_SCHED_USE_LIFT";
		case BOT_SCHED_WELD:
			return "BOT_SCHED_WELD";
		case BOT_SCHED_BUILD:
			return "BOT_SCHED_BUILD";
		case BOT_SCHED_NS_CHECK_STRUCTURE:
			return "BOT_SCHED_NS_CHECK_STRUCTURE";
		case BOT_SCHED_NS_CHECK_HIVE:
			return "BOT_SCHED_NS_CHECK_HIVE";
		case BOT_SCHED_RUN_FOR_COVER:
			return "BOT_SCHED_RUN_FOR_COVER";
		case BOT_SCHED_LOOK_FOR_WEAPON:
			return "BOT_SCHED_LOOK_FOR_WEAPON";
		case BOT_SCHED_USE_TANK:
			return "BOT_SCHED_USE_TANK";
		case BOT_SCHED_FOLLOW_LEADER:
			return "BOT_SCHED_FOLLOW_LEADER";
		case BOT_SCHED_USING_SCIENTIST:
			return "BOT_SCHED_USING_SCIENTIST";
		case BOT_SCHED_USING_BARNEY:
			return "BOT_SCHED_USING_BARNEY";
		case BOT_SCHED_PICKUP_FLAG:
			return "BOT_SCHED_PICKUP_FLAG";
		case BOT_SCHED_USE_TELEPORTER:
			return "BOT_SCHED_USE_TELEPORTER";
		case BOT_SCHED_MAKE_NEW_TELE_EXIT:
			return "BOT_SCHED_MAKE_NEW_TELE_EXIT";
		}

		return "Unknown";
	}

private:
	eBotTask	m_Task;

	int			m_iInfo;
	float		m_fInfo;
	Vector		m_vInfo;
	MyEHandle	m_pInfo;

	int			m_iScheduleId;
	eScheduleDesc m_iScheduleDescription;

	bool        m_bFoundPath;

	float       m_fTimeToComplete;
};

class CBotTasks
{
public:

	void SetTimeToCompleteSchedule(const int iScheduleId, float fTime) const
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		fTime += gpGlobals->time;

		while (!tempStack.IsEmpty())
		{
			CBotTask* tempTask = tempStack.ChoosePointerFrom();

			if (!tempTask)
				continue;

			if (tempTask->GetScheduleId() == iScheduleId)
			{
				tempTask->SetTimeToComplete(fTime);
			}
		}
	}

	void AddNewSchedule(eScheduleDesc iScheduleDescription, CBotTask* pTasks, const int iNumTasks)
	{
		const int iNewScheduleId = GetNewScheduleId();

		for (int i = iNumTasks - 1; i >= 0; i--)
		{
			pTasks[i].SetScheduleId(iNewScheduleId);
			pTasks[i].ChangeScheduleDesc(iScheduleDescription);

			AddTaskToFront(pTasks[i]);
		}
	}

	void RemoveTimedOutSchedules()
	{
		const CBotTask* pCurrentTask = this->CurrentTask();

		if (pCurrentTask == nullptr)
			return;

		const int iSchedIgnore = pCurrentTask->GetScheduleId();

		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* tempTask = tempStack.ChoosePointerFrom();

			if (!tempTask)
				continue;

			const int iFailSchedule = tempTask->GetScheduleId();

			if (tempTask->TimedOut())
			{
				if (iFailSchedule != iSchedIgnore)
				{
					if (FinishSchedule(tempTask->GetScheduleId()))
					{
						tempStack = m_Tasks;
					}
				}
			}
		}
	}

	void GiveSchedIdDescription(const int iSchedId, eScheduleDesc iSchedDesc) const
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			CBotTask* tempTask = tempStack.ChoosePointerFrom();

			if (!tempTask)
				continue;

			if (tempTask->GetScheduleId() == iSchedId)
			{
				tempTask->ChangeScheduleDesc(iSchedDesc);
			}
		}
	}


	bool HasSchedule(eScheduleDesc iSchedDesc) const
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* tempTask = tempStack.ChoosePointerFrom();

			if (!tempTask)
				continue;

			if (tempTask->IsOfSchedule(iSchedDesc))
			{
				tempStack.Init();
				return true;
			}
		}

		return false;
	}































	void RemoveSameTask(const CBotTask& Task)
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			try
			{
				const CBotTask* pTask = tempStack.ChoosePointerFrom();

				if (!pTask)
					continue;

				if (*pTask == Task)
				{
					tempStack.Init();

					const int iScheduleId = pTask->GetScheduleId();

					m_Tasks.RemoveByPointer(pTask);

					if (iScheduleId)
					{
						FinishSchedule(iScheduleId);
					}

					tempStack = m_Tasks;
				}
			}
			catch (...)
			{
				tempStack.Init();
			}
		}
	}

	void RemoveSimilarTask(const eBotTask iTask)
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* pTask = tempStack.ChoosePointerFrom();

			if (!pTask)
				continue;

			if (pTask->Task() == iTask)
			{
				tempStack.Init();

				const int iScheduleId = pTask->GetScheduleId();

				m_Tasks.RemoveByPointer(pTask);

				if (iScheduleId)
				{
					FinishSchedule(iScheduleId);
				}

				tempStack = m_Tasks;
			}
		}
	}




	void FlushTasks()
	{
		m_Tasks.Destroy();
	}

	bool HasTask(eBotTask iTask)
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* tempTask = tempStack.ChoosePointerFrom();

			if (!tempTask)
				continue;

			if (tempTask->Task() == iTask)
			{
				tempStack.Init();

				return true;
			}
		}

		return false;
	}

	void GetTask(eBotTask iTask, CBotTask* GotTask) const
	{
		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* pTask = tempStack.ChoosePointerFrom();

			if (!pTask)
				continue;

			if (pTask->Task() == iTask)
			{
				*GotTask = *pTask;
				tempStack.Init();
				return;
			}
		}

		*GotTask = CBotTask(BOT_TASK_NONE);
	}

	bool HasTask(const CBotTask& Task)
	{
		return m_Tasks.IsMember(Task);
	}

	CBotTask* CurrentTask()
	{
		return m_Tasks.GetFrontPointer();
	}

	void AddTaskToEnd(const CBotTask& Task)
	{

		m_Tasks.Add(Task);
	}

	void AddTaskToFront(const CBotTask& Task)
	{
		RemoveSameTask(Task);

		m_Tasks.AddFront(Task);
	}

	int GetNewScheduleId() const
	{
		int iScheduleId = 1;

		dataQueue<CBotTask> tempStack = m_Tasks;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* pTask = tempStack.ChoosePointerFrom();

			if (!pTask)
				continue;

			if (iScheduleId == pTask->GetScheduleId())
			{
				tempStack = m_Tasks;
				iScheduleId++;
			}
		}

		return iScheduleId;
	}

	bool FinishSchedule(const int iScheduleId)
	{
		dataQueue<CBotTask> tempStack = m_Tasks;
		bool bRemoved = false;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* pTask = tempStack.ChoosePointerFrom();

			if (!pTask)
				continue;

			if (pTask->GetScheduleId() == iScheduleId)
			{
				m_Tasks.RemoveByPointer(pTask);
				bRemoved = true;
				tempStack = m_Tasks;
			}
		}

		return bRemoved;
	}

	bool FinishSchedule(eScheduleDesc iSchedDesc)
	{
		dataQueue<CBotTask> tempStack = m_Tasks;
		bool bRemoved = false;

		while (!tempStack.IsEmpty())
		{
			const CBotTask* pTask = tempStack.ChoosePointerFrom();

			if (!pTask)
				continue;

			if (pTask->IsOfSchedule(iSchedDesc))
			{
				m_Tasks.RemoveByPointer(pTask);
				bRemoved = true;
				tempStack = m_Tasks;
			}
		}

		return bRemoved;
	}

	void FinishedCurrentTask(bool bFailed = false)
	{
		CBotTask* pTask = CurrentTask();

		if (pTask == nullptr)
			return;

		const eBotTask iTask = pTask->Task();
		const bool bPathInfo = pTask->HasPath();
		const int iScheduleId = pTask->GetScheduleId();

		m_Tasks.RemoveFront();

		if (bFailed && iScheduleId)
		{
			FinishSchedule(iScheduleId);
		}

		if (iTask == BOT_TASK_FIND_PATH)
		{
			if (!NoTasksLeft())
			{
				this->RemovePaths();
				pTask = CurrentTask();
				pTask->SetPathInfo(bPathInfo);
			}
		}
	}

	bool NoTasksLeft()
	{
		return m_Tasks.IsEmpty();
	}

	void RemovePaths() const
	{

		dataQueue<CBotTask> tempStack = m_Tasks;

		if (tempStack.IsEmpty())
			return;

		if (tempStack.ChoosePointerFrom())
		{
			while (!tempStack.IsEmpty())
			{
				if (CBotTask* pPrevTask = tempStack.ChoosePointerFrom())
				{
					pPrevTask->SetPathInfo(false);
				}
			}
		}
	}

private:
	dataQueue<CBotTask> m_Tasks;
};

typedef struct path {
	short index[MAX_PATH_INDEX];
	path* next;
} PATH;

typedef struct bot_profile_s
{
	int m_iProfileId = 0;

	int m_iFavMod = 0;
	int m_iFavTeam = 0;
	int m_iSkill = 0;

	const char* m_szFavMap = nullptr;
	const char* m_szSpray = nullptr;
	const char* m_szBotName = nullptr;


	int m_GorgePercent = 0;
	int m_LerkPercent = 0;
	int m_FadePercent = 0;
	int m_OnosPercent = 0;

	int m_iNumGames = 0;

	int m_iBottomColour = 0;
	int m_iTopColour = 0;

	float m_fAimSpeed = 0.0f;
	float m_fAimSkill = 0.0f;
	float m_fAimTime = 0.0f;

	int m_iPathRevs = 0;
	int m_iVisionRevs = 0;
	float m_fVisionTime = 0.0f;

	char* m_szHAL_PreTrainFile = nullptr;
	char* m_szHAL_AuxFile = nullptr;
	char* m_szHAL_BanFile = nullptr;
	char* m_szHAL_SwapFile = nullptr;

	HAL_bot_t* m_HAL = nullptr;

	CBotReputations m_Rep;

	int m_iClass = 0;

	char* m_szModel = nullptr;
}bot_profile_t;

class CBotFailedPath
{
public:

	CBotFailedPath()
	{
		m_pPath = nullptr;
		m_bViolated = true;
	}

	CBotFailedPath(PATH* pPath)
	{
		m_pPath = pPath;
		m_bViolated = false;
	}

	bool IsForPath(PATH* pPath) const
	{
		return m_pPath == pPath;
	}

	void Violate()
	{
		m_bViolated = true;
	}

	bool IsViolated() const
	{
		return m_bViolated;
	}

private:
	PATH* m_pPath;
	bool m_bViolated;
};

class CBotFailedPaths
{
public:

	bool Violate(PATH* pPath) const
	{
		dataStack<CBotFailedPath> tempStack = m_FailedPaths;

		while (!tempStack.IsEmpty())
		{
			CBotFailedPath* pFailedPath = tempStack.ChoosePointerFromStack();

			if (!pFailedPath)
				continue;

			if (pFailedPath->IsForPath(pPath))
			{
				pFailedPath->Violate();

				tempStack.Init();

				return true;
			}
		}

		return false;
	}

	bool ClearViolatedPaths()
	{
		dataStack<CBotFailedPath> tempStack = m_FailedPaths;

		bool bRemoved = false;

		while (!tempStack.IsEmpty())
		{
			const CBotFailedPath* pFailedPath = tempStack.ChoosePointerFromStack();

			if (!pFailedPath)
				continue;

			if (pFailedPath->IsViolated())
			{
				m_FailedPaths.RemoveByPointer(pFailedPath);

				bRemoved = true;

				tempStack = m_FailedPaths;
			}
		}

		return bRemoved;
	}

	void AddFailedPath(PATH* pPath)
	{
		dataStack<CBotFailedPath> tempStack = m_FailedPaths;

		while (!tempStack.IsEmpty())
		{
			const CBotFailedPath* pFailedPath = tempStack.ChoosePointerFromStack();

			if (!pFailedPath)
				continue;

			if (pFailedPath->IsForPath(pPath))
			{
				tempStack.Init();
				return;
			}
		}

		m_FailedPaths.Push(pPath);
	}

	void ClearFailedPaths()
	{
		m_FailedPaths.Destroy();
	}

private:
	dataStack<CBotFailedPath> m_FailedPaths;
};

template <class T>
class CTypeVector
{
public:

	CTypeVector()
	{
		std::memset(this, 0, sizeof(CTypeVector<T>));
	}

	void SetVector(const Vector& vVec)
	{
		m_x = static_cast<T>(vVec.x);
		m_y = static_cast<T>(vVec.y);
		m_z = static_cast<T>(vVec.z);

		m_bVectorSet = true;
	}

	Vector GetVector() const
	{
		return { static_cast<float>(m_x), static_cast<float>(m_y), static_cast<float>(m_z) };
	}

	bool IsVectorSet() const
	{
		return m_bVectorSet;
	}

	void UnSet()
	{
		m_bVectorSet = false;
	}
protected:
	T m_x, m_y, m_z;

	bool m_bVectorSet;
};

class CAutoWaypointCheck : public CTypeVector<float>
{
public:
	void SetPoint(const Vector& vec, const int iFlags)
	{
		m_iFlags = iFlags;

		SetVector(vec);
	}

	int getFlags() const
	{
		return m_iFlags;
	}

	void UnSetPoint()
	{
		m_bVectorSet = false;
		m_iFlags = 0;
	}
private:
	int m_iFlags = 0;
};

enum : std::uint8_t
{
	BOT_REMEMBER_POSITION = 0,
	BOT_REMEMBER_SENTRY = (1 << 0),
	BOT_REMEMBER_LOST_ENEMY = (1 << 1),
	BOT_REMEMBER_SOUND = (1 << 2),
	BOT_REMEMBER_1ST_SEE_ENEMY = (1 << 3)
};

class CRememberPosition
{
public:

	CRememberPosition()
	{
		std::memset(this, 0, sizeof(CRememberPosition));
	}

	CRememberPosition(const Vector& vOrigin, edict_t* pEntity)
		: m_vOrigin(vOrigin), m_iFlags(0)
	{
		setEntity(pEntity);
	}

	void setFlags(const int flags)
	{
		m_iFlags = flags;
	}

	bool hasFlags(const int flags) const
	{
		return (m_iFlags & flags) > 0;
	}

	void setEntity(edict_t* pEntity)
	{
		m_pEntity.Set(pEntity);
	}

	edict_t* getEntity() const
	{
		return m_pEntity.Get();
	}

	bool isEntity(edict_t* pEntity) const
	{
		if (pEntity == nullptr)
			return false;

		return pEntity == getEntity();
	}

	Vector getVector()
	{
		return m_vOrigin;
	}

	void setVisibleOrigin(const Vector& vVis)
	{
		m_vVisibleOrigin = vVis;
	}

	Vector getVisibleOrigin()
	{
		return m_vVisibleOrigin;
	}

	bool operator == (const CRememberPosition& other) const
	{
		return other.getEntity() == getEntity();
	}

private:
	Vector m_vOrigin;
	Vector m_vVisibleOrigin;
	MyEHandle m_pEntity;
	int m_iFlags;
};

class CRememberedPositions
{
public:

	CRememberedPositions()
	{
		Init();
	}

	void Init()
	{
		std::memset(this, 0, sizeof(CRememberedPositions));

	}














































































	void addPosition(const Vector& vOrigin, edict_t* pEntity, const int flags, const Vector& vVisibleOrigin)
	{
		CRememberPosition newPosition = CRememberPosition(vOrigin, pEntity);
		newPosition.setFlags(flags);
		newPosition.setVisibleOrigin(vVisibleOrigin);

		m_Positions.getExisting(newPosition);

		if (const int index = m_Positions.getExistingIndex(newPosition); index != -1)
			m_Positions.RemoveByIndex(index);
		else if (m_Positions.Size() > MAX_REMEMBER_POSITIONS)
			m_Positions.RemoveByIndex(0);

		m_Positions.Add(newPosition);





















































	}

	CRememberPosition* getLatestWFlags(const int flags)
	{
		for (int i = 0; i < m_Positions.Size(); i++)
		{
			if (m_Positions[i].hasFlags(flags))
				return &m_Positions[i];
		}

		return nullptr;
	}

	void removePosition(edict_t* pEntity)
	{

		for (int i = 0; i < m_Positions.Size(); i++)
		{
			if (m_Positions[i].isEntity(pEntity))
			{
				m_Positions.Remove(m_Positions[i]);















				return;
			}
		}
	}

	CRememberPosition* getSentryPosition()
	{
		for (int i = 0; i < m_Positions.Size(); i++)
		{
			if (m_Positions[i].hasFlags(BOT_REMEMBER_SENTRY))
				return &m_Positions[i];
		}

		return nullptr;
	}

	bool gotPosition() const
	{
		return !m_Positions.IsEmpty();
	}

	CRememberPosition* getNewest()
	{
		return &m_Positions[m_Positions.Size() - 1];
	}

	CRememberPosition* positionNearest(const Vector& vOrigin, const Vector& vFrom)
	{
		CRememberPosition* nearest = nullptr;
		float fNearest = 0;

		for (int i = 0; i < m_Positions.Size(); i++)
		{
			const float fDistance = (m_Positions[i].getVector() - vOrigin).Length() + (m_Positions[i].getVector() - vFrom).Length();

			if (!nearest || fDistance < fNearest)
			{
				nearest = &m_Positions[i];
				fNearest = fDistance;
			}
		}

		return nearest;
	}

private:
	dataUnconstArray<CRememberPosition> m_Positions;




};























































#define SQUAD_DEFAULT_SPREAD 50.0f

enum eSquadForm : std::uint8_t
{
	SQUAD_FORM_NONE = 0,
	SQUAD_FORM_WEDGE,
	SQUAD_FORM_LINE,
	SQUAD_FORM_ECH_LEFT,
	SQUAD_FORM_ECH_RIGHT,
	SQUAD_FORM_COLUMN,
	SQUAD_FORM_VEE
};

enum eCombatType : std::uint8_t
{
	COMBAT_NONE = 0,
	COMBAT_STEALTH,
	COMBAT_COMBAT,
	COMBAT_CROUCH,
	COMBAT_PRONE
};

class CBotSquad
{
public:

	CBotSquad(edict_t* pLeader, edict_t* pMember)
	{
		SetLeader(pLeader);
		AddMember(pMember);

		Init();
	}

	~CBotSquad()
	{
		m_theSquad.Destroy();
	}

	void Init()
	{
		edict_t* pLeader;

		m_theDesiredFormation = SQUAD_FORM_WEDGE;
		m_fDesiredSpread = SQUAD_DEFAULT_SPREAD;

		m_CombatType = COMBAT_COMBAT;

		bCanFire = true;

		if ((pLeader = GetLeader()) != nullptr)
			m_vLeaderAngle = pLeader->v.angles;
	}

	void ReturnAllToFormation();

	void SetLeader(edict_t* pLeader)
	{
		m_pLeader.Set(pLeader);
	}

	void ToggleFireMode()
	{
		bCanFire = !bCanFire;

		if (bCanFire)
			BotPrintTalkMessageOne(m_pLeader.Get(), "Squad can now OPEN FIRE");
		else
			BotPrintTalkMessageOne(m_pLeader.Get(), "Squad is now HOLDING FIRE");
	}

	bool SquadCanShoot() const
	{
		return bCanFire;
	}

	bool IsStealthMode() const
	{
		return m_CombatType == COMBAT_STEALTH;
	}

	bool IsProneMode() const
	{
		return m_CombatType == COMBAT_PRONE;
	}

	bool IsCrouchMode() const
	{
		return m_CombatType == COMBAT_CROUCH;
	}

	edict_t* GetLeader() const
	{
		return m_pLeader.Get();
	}

	void SetCombatType(eCombatType iCombatType)
	{
		edict_t* pLeader = GetLeader();

		m_CombatType = iCombatType;

		if (!pLeader )
			return;

		char szCombatType[16];

		szCombatType[0] = 0;

		switch (m_CombatType)
		{
		case COMBAT_STEALTH:
			std::strcpy(szCombatType, "STEALTH");
			break;
		case COMBAT_PRONE:
			std::strcpy(szCombatType, "PRONE");
			break;
		case COMBAT_CROUCH:
			std::strcpy(szCombatType, "CROUCH");
			break;
		case COMBAT_NONE:
		case COMBAT_COMBAT:
			std::strcpy(szCombatType, "NORMAL");
			break;
		}

		BotPrintTalkMessageOne(pLeader, "Combat mode is now %s\n", szCombatType);
	}

	void ChangeLeader()
	{
		if (m_theSquad.IsEmpty())
		{
			SetLeader(nullptr);
		}
		else
		{
			m_pLeader = m_theSquad.Pop();

			if (m_theSquad.IsEmpty())
				SetLeader(nullptr);
			else
			{
				Init();
			}
		}
	}

	void removeMember(edict_t* pMember)
	{
		dataStack<MyEHandle> tempStack = m_theSquad;

		while (!tempStack.IsEmpty())
		{
			const MyEHandle* temp = tempStack.ChoosePointerFromStack();

			if (!temp)
				continue;

			if (temp->Get() == pMember)
			{
				m_theSquad.RemoveByPointer(temp);
				tempStack.Init();
				return;
			}
		}
	}

	bool IsLeader(edict_t* pLeader) const
	{
		return GetLeader() == pLeader;
	}

	void AddMember(edict_t* pEdict)
	{
		if (!IsMember(pEdict))
		{
			MyEHandle newh;

			newh.Set(pEdict);

			m_theSquad.Push(newh);
		}
	}

	int numMembers() const
	{
		int num = 0;

		dataStack<MyEHandle> tempStack = m_theSquad;

		while (!tempStack.IsEmpty())
		{
			tempStack.ChooseFromStack();

			num++;
		}

		return num;
	}

	bool IsMember(edict_t* pEdict) const
	{
		dataStack<MyEHandle> tempStack = m_theSquad;

		while (!tempStack.IsEmpty())
		{
			MyEHandle temp = tempStack.ChooseFromStack();

			if (temp.Get() == pEdict)
			{
				tempStack.Init();
				return true;
			}
		}

		return false;
	}

	bool isFormation(eSquadForm theFormation) const
	{
		return m_theDesiredFormation == theFormation;
	}

	void ChangeFormation(eSquadForm theNewFormation)
	{
		m_theDesiredFormation = theNewFormation;
	}

	float GetSpread() const
	{
		return m_fDesiredSpread;
	}

	void ChangeSpread(const float fNewSpread)
	{
		m_fDesiredSpread = fNewSpread;
	}

	int GetFormationPosition(edict_t* pEdict) const
	{
		int iPosition = 0;

		dataStack<MyEHandle> tempStack = m_theSquad;

		while (!tempStack.IsEmpty())
		{
			iPosition++;

			if (pEdict == tempStack.ChooseFromStack().Get())
			{
				tempStack.Init();
				return iPosition;
			}
		}

		return 0;
	}

	Vector GetFormationVector(edict_t* pEdict) const;

	void UpdateAngles()
	{
		const edict_t* pLeader = GetLeader();

		if (pLeader && pLeader->v.velocity.Length2D() != 0.0f)
		{
			m_vLeaderAngle = UTIL_VecToAngles(pLeader->v.velocity);
		}
	}

private:
	MyEHandle m_pLeader;
	dataStack<MyEHandle> m_theSquad;

	eSquadForm m_theDesiredFormation;
	float m_fDesiredSpread;
	bool bCanFire;

	eCombatType m_CombatType;

	Vector m_vLeaderAngle;
};





























































































































































constexpr int LEARNED_FILE_VER = 1;

class CLearnedHeader
{
public:
	CLearnedHeader(int iId);

	bool operator == (const CLearnedHeader& other) const;
	bool operator != (const CLearnedHeader& other) const
	{
		return !(*this == other);
	}

	char szBotVersion[32];
	int iProfileId;
	int iDataVersion;
};

class CBotSquads
{
public:

	void FreeMemory()
	{
		dataStack<CBotSquad*> tempStack = m_theSquads;

		while (!tempStack.IsEmpty())
		{
			const CBotSquad* pSquad = tempStack.ChooseFromStack();

			delete pSquad;
			pSquad = nullptr;
		}

		m_theSquads.Destroy();
	}

	void removeSquadMember(CBotSquad* pSquad, edict_t* pMember)
	{
		pSquad->removeMember(pMember);

		if (pSquad->numMembers() <= 1)
		{
			RemoveSquad(pSquad);
		}
	}

	CBotSquad* AddSquadMember(edict_t* pLeader, edict_t* pMember);

	CBotSquad* FindSquadByLeader(edict_t* pLeader) const
	{
		dataStack<CBotSquad*> tempStack = m_theSquads;

		while (!tempStack.IsEmpty())
		{
			CBotSquad* pSquad = tempStack.ChooseFromStack();

			if (pSquad->IsLeader(pLeader))
			{
				tempStack.Init();
				return pSquad;
			}
		}

		return nullptr;
	}

	void RemoveSquad(CBotSquad* pSquad);

	void UpdateAngles()
	{
		dataStack<CBotSquad*> tempStack = m_theSquads;

		CBotSquad* pSquad = nullptr;

		while (!tempStack.IsEmpty())
		{
			try
			{
				pSquad = tempStack.ChooseFromStack();

				pSquad->UpdateAngles();
			}

			catch (...)
			{

				m_theSquads.Remove(pSquad);
				tempStack = m_theSquads;
			}
		}
	}

	void ChangeLeader(CBotSquad* theSquad);

private:
	dataStack<CBotSquad*> m_theSquads;
};

class CBotGAValues;
class CPerceptron;

class CBotVisibles;

constexpr int BOT_COST_RANGE = 64;
constexpr int BOT_COST_BUCKETS = 7;

class TSObjective
{
public:
	TSObjective()
	{
		m_iId = 0;
		m_vOrigin = Vector(0, 0, 0);
		m_szName = nullptr;
	}

	TSObjective(const int id, const Vector& origin, char* name)
		: m_iId(id), m_vOrigin(origin), m_szName(name)
	{
	}

	bool operator ==(const TSObjective& comp) const
	{
		return m_iId == comp.m_iId;
	}

	int getID() const { return m_iId; }

	Vector getOrigin() { return m_vOrigin; }
private:
	int m_iId;
	Vector m_vOrigin;
	char* m_szName;
};









class CBot
{
private:


	CBotVisibles* m_pVisibles;

	CTypeVector<short>  m_vNearestRememberPoint;
	bool m_bNearestRememberPointVisible;
	bool m_bLookingForEnemy;
	CPerceptron* dec_runForCover;
	CPerceptron* dec_faceHurtOrigin;
	CPerceptron* dec_followEnemy;
	CPerceptron* dec_flapWings;

	float m_fRespawnTime = 0.0f;

	bool m_bFlappedWings;
	bool m_bZoom;

	float m_fNextShootButton;

	CPerceptron* dec_jump;
	CPerceptron* dec_duck;
	CPerceptron* dec_strafe;

	NNGATrained* m_pAiming;










	CBotGAValues* m_pTSWeaponSelect;

	CBotGAValues* m_pPersonalGAVals;
	CGA* m_personalGA;
	CGA* m_pFlyGA;

	CBotGAValues* m_pFlyGAVals;

	float m_fPrevFlyHeight;
	float m_fStartFlyHeight;

	float m_fLastPlaceDetpack;
public:
	dataUnconstArray<int> iDetPackWaypoints;
	float m_fPrevHealth;
	int m_iCombatTeam;
	float m_fCombatFitness;
	int m_iNumDeaths;
	CIntGAValues* m_pCombatBits;
private:
	float m_fNextUpdateHealth;
	int m_iPrevTeamScore;
	float m_fNextCheckFeignTime;

	bool m_bNeedToToggleLaser = false;
	float m_fToggleLaserTime = 0.0f;
	float m_fLaserPressTime = 0.0f;

	bool m_bUsedMelee;
	CBotWeapon m_weapon;

	unsigned char m_iBoredom;

	CTypeVector<short> m_seenFlagPos;

	void decideJumpDuckStrafe(float fEnemyDist, const Vector& vEnemyOrigin);


	void SawSpy(edict_t* pPlayer)
	{
		m_pSpySpotted = pPlayer;
		m_fSeeSpyTime = gpGlobals->time + RANDOM_FLOAT(4.0f, 8.0f);
	}

	CBotGAValues* m_GASurvival;
	float m_fLowestEnemyCost;
	Vector m_vLowestEnemyCostVec;

	float fRangeCosts[BOT_COST_BUCKETS][BOT_COST_BUCKETS];

	void clearEnemyCosts();

	void workEnemyCosts(edict_t* pEntity, const Vector& vOrigin, float fDistance);

	float m_fNextWorkRangeCosts;

	bool m_bPlacedPipes;
	Vector m_vPipeLocation;

	edict_t* m_pSpySpotted;
	float m_fSeeSpyTime;


	edict_t* m_pTank;
	float m_fGrenadePrimeTime;
	int m_iGrenadeHolding;

	float m_fUpdateFlagTime;
	bool m_bHasFlag;
	edict_t* m_pFlag;

	bool m_bCommInit;
	float m_fNextUseScientist;
	float m_fNextUseBarney;

	float m_fNextGetEnemyTime;
	float m_fUpgradeTime;


	int m_ibBotConditions;

	float m_fLastUpdateConditions;

	int m_iVisUpdateRevs;

	float m_fNextUseTank;

	CBotTask* m_CurrentTask;

	char m_szChatString[BOT_CHAT_MESSAGE_LENGTH];



	bool m_bSelectedCar;


	int m_iGear;

	float m_fSurvivalTime;
	float m_fSpawnTime;
	int m_iNumFragsSinceDeath;


	void loadLearnedData() const;

	float m_fReactionTime;

	float m_fThinkTime;

	int m_iLastSpecies;

	float m_fInvestigateSoundTime;

	float m_fLastThinkTime;

	float m_fNextBuildTime;

	float m_fUpdateWaypointTime;

	float m_fListenToSoundTime;

	float m_fUseButtonTime;

	float m_fAttemptEvolveTime;

	float m_fLookForSquadTime;

	float m_fUpdateLadderAngleTime;

	bool m_bStartedGame;
	bool m_bChoseClass;


	bool m_bHasLongJump;

	int m_iLastButtons;

	bool m_bSaidInPosition;
	bool m_bSaidMoveOut;
	bool m_bSaidAllClear;

	int m_iLadderButtons;

	float m_fNextUseVGUI;

	CTypeVector<short>  m_vLastSeeEnemyPosition;

	float m_fNextUseSayMessage;
	float m_fNextCheckCover;

	float m_fChatMessageTime;

	float m_fSearchEnemyTime;

	float m_fSayGreetingsTime;

	int m_iVguiMenu;

	CBotSquad* m_stSquad;

	short m_iWeaponsNeeded[MAX_WEAPONS];


	CRememberedPositions m_vRememberedPositions;

	edict_t* m_pVisitedFuncResources[MAX_REMEMBER_POSITIONS];
	unsigned char m_iVisitedFuncResources;

	bool m_bLadderAnglesSet;
	Vector m_vLadderAngles;

	float m_fLastNoMove;





	float m_fHoldAttackTime;

	void FlapWings();

	bool m_bBuiltDispenser;
	bool m_bIsDisguised;

	float m_fUseTeleporterTime;


	bool SentryNeedsRepaired() const;


	bool m_bLookForNewTasks;

	void DoTasks();

	float m_f3dVelocity;
	float m_f2dVelocity;

	CTypeVector<short> m_vSpawnPosition;

	void CheckStuck();


	dataUnconstArray<edict_t*> m_pTeleportersUsed;

	bool hasUsedTeleporter(edict_t* pTeleport)
	{
		return m_pTeleportersUsed.IsMember(pTeleport);
	}

	void usedTeleporter(edict_t* pTeleport)
	{
		m_pTeleportersUsed.Add(pTeleport);
	}

	void clearUsedTeleporters()
	{
		m_pTeleportersUsed.Clear();
	}

public:

	eTS_State m_iTS_State;
	float m_fLastBulletFired;
	dataUnconstArray<TSObjective> m_TSObjectives;

	void saveLearnedData() const;
	void touchedWpt();
	void gotStuck();

	bool hasFlag() const
	{
		return m_bHasFlag && m_pFlag;
	}

	edict_t* getSentry() const;

	static bool CanBuild(const edict_t* pEdict, int* metal = nullptr);

	const char* getLookTaskDescription() const
	{
		switch (m_CurrentLookTask)
		{
		case BOT_LOOK_TASK_NONE:
			return "BOT_LOOK_TASK_NONE";
		case BOT_LOOK_TASK_NEXT_WAYPOINT:
			return "BOT_LOOK_TASK_NEXT_WAYPOINT";
		case BOT_LOOK_TASK_SEARCH_FOR_ENEMY:
			return "BOT_LOOK_TASK_SEARCH_FOR_ENEMY";
		case BOT_LOOK_TASK_FACE_ENEMY:
			return "BOT_LOOK_TASK_FACE_ENEMY";
		case BOT_LOOK_TASK_FACE_TEAMMATE:
			return "BOT_LOOK_TASK_FACE_TEAMMATE";
		case BOT_LOOK_TASK_FACE_GOAL_OBJECT:
			return "BOT_LOOK_TASK_FACE_GOAL_OBJECT";
		case BOT_LOOK_TASK_FACE_ENTITY:
			return "BOT_LOOK_TASK_FACE_ENTITY";
		case BOT_LOOK_TASK_FACE_TASK_VECTOR:
			return "BOT_LOOK_TASK_FACE_TASK_VECTOR";
		case BOT_LOOK_TASK_FACE_TASK_EDICT:
			return "BOT_LOOK_TASK_FACE_TASK_EDICT";
		case BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY:
			return "BOT_LOOK_TASK_SEARCH_FOR_LAST_ENEMY";
		case BOT_LOOK_TASK_LOOK_AROUND:
			return "BOT_LOOK_TASK_LOOK_AROUND";
		case BOT_LOOK_TASK_FACE_GROUND:
			return "BOT_LOOK_TASK_FACE_GROUND";
		case BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS:
			return "BOT_LOOK_TASK_FACE_NEAREST_REMEMBER_POS";
		case BOT_LOOK_TASK_FACE_HURT_ORIGIN:
			return "BOT_LOOK_TASK_FACE_HURT_ORIGIN";
		}

		return "Unknown";
	}

	void setupDataStructures();
	void SeedFlyGAValues() const;
	void SeedTSWeaponSelectValues() const;

	CPerceptron* dec_attackElectrified;
	CPerceptron* dec_stunt;
	edict_t* m_pElectricEnemy;

	static bool isInAnimate(const edict_t* pEntity);

	bool isFriendly(const edict_t* pEntity) const;

	CBotSquad* getSquad() const
	{
		return m_stSquad;
	}

	bool onGround() const
	{
		return UTIL_OnGround(pev);
	}

	void printBoredoms(edict_t* pEdictTo) const
	{
		BotMessage(pEdictTo, 0, "%s's boredom = %d (%0.1f percent)", m_szBotName, m_iBoredom, static_cast<float>(m_iBoredom) / 255);
	}

	void havingFun()
	{
		if (m_iBoredom < 255)
			m_iBoredom++;
	}

	void gettingBored()
	{
		if (m_iBoredom > 0)
			m_iBoredom--;
	}

	bool WantToLeaveGame() const;

	bool WantToFindEnemy() const;

	void PlayerDead(edict_t* pPlayer)
	{
		if (pPlayer == m_pSpySpotted)
			m_pSpySpotted = nullptr;
	}

	void LookForNewTasks();
























	void ThrowGrenade(const edict_t* pEnemy, int preference = 0, bool bDontPrime = false);

	bool ThrowingGrenade() const;





















	void CantBuildHere()
	{
		m_fNextBuildTime = gpGlobals->time + RANDOM_FLOAT(1.0f, 2.0f);
	}

	void StoppedBuilding()
	{
		UpdateCondition(BOT_CONDITION_STOPPED_BUILDING);
	}







	bool builtTeleporterEntrance() const;

	bool builtTeleporterExit() const;

	edict_t* getTeleporterExit() const;


















	edict_t* m_pSentryToKill;


	bool m_bAcceptHealth;

	Vector m_vAvoidMoveTo;
	float m_fAvoidTime;

	edict_t* m_MegaHALTalkEdict;

	void SayInPosition();

	bool IsUsingTank() const;

	edict_t* GetUsingTank() const
	{
		if (m_pTank)
			return m_pTank;

		return nullptr;
	}

	bool CanUseTank(edict_t* pTank) const
	{
		if (m_fNextUseTank > gpGlobals->time)
			return false;
		if (IsUsingTank())
			return false;
		if (UTIL_TankUsed(pTank))
			return false;
		return true;
	}

	void UseWeaponLaser();

	void ProcessLaserToggle();

	bool IsSquadLeader() const
	{
		return !m_pSquadLeader && m_stSquad;
	}


	void SetWeaponsNeeded(short* iArray)
	{
		std::memcpy(m_iWeaponsNeeded, iArray, sizeof(short) * MAX_WEAPONS);
	}

	edict_t* PlayerStandingOnMe() const;

	edict_t* StandingOnPlayer() const;

	void SetLadderMovement(const int iButtons)
	{
		m_iLadderButtons = iButtons;
	}

	bool RemoveMySquad();

	void AddToSquad(edict_t* pLeader);

	bool CanAddToSquad(edict_t* pLeader);

	bool IsUsed() const
	{
		return m_bIsUsed && m_pEdict;
	}

	bool InSquad(CBotSquad* theSquad) const
	{
		return theSquad == m_stSquad;
	}

	void ClearSquad()
	{
		m_stSquad = nullptr;
		m_pSquadLeader = nullptr;
	}

	void SetSquad(CBotSquad* theSquad)
	{
		ClearSquad();
		m_stSquad = theSquad;
	}

	void SetVGUIState(const int iVguiMenu)
	{
		m_iVguiMenu = iVguiMenu;
	}

	bool BotWantsCombatItem(const int iCombatItem) const
	{
		return (m_iCombatInfo & iCombatItem) > 0;
	}

	void SetWantCombatItem(const int iCombatItem, const bool bSet)
	{
		if (bSet)
			m_iCombatInfo |= iCombatItem;
		else
			m_iCombatInfo &= ~iCombatItem;
	}

	entvars_s* pev;

	bool HasVisitedResourceTower(const edict_t* pEdict) const;

	void AddVisitedResourceTower(edict_t* pEdict);

	void RememberPosition(const Vector& vOrigin, edict_t* pEntity, int flags = 0);

	void AddTask(const CBotTask& Task);

	void AddPriorityTask(const CBotTask& Task);

	void StopMoving();

	void SetMoveVector(const Vector& vOrigin);

	CBotTask m_OrderTask;

	CTypeVector<short> m_vGoalOrigin;

	bool m_bNotFollowingWaypoint;

	CBotWeapons m_Weapons;
	CBotWeapon* m_pCurrentWeapon;


	dataUnconstArray<AStarNode*> sOpenList;
	AStarNode aPathsFound[MAX_WAYPOINTS];

	edict_t* m_pNearestBuildable;

	unsigned m_iSaidGreetingsTo;

	float m_fKickTime;

	edict_t* m_pEdict;

	edict_t* m_pPickupEntity;
	float m_fPickupItemTime;

	int	m_iBotWeapons;

	bool m_bIsUsed;

	char* m_szBotName;

	bot_profile_t m_Profile;

	int m_iTeam;

	bool m_bKill;
	bool m_bKick;


	bool m_bCanUseAmmoDispenser;

	bool m_bHasGestated;


	Vector m_vCurrentLookDir;
	float m_fLastLookTime;



	Vector m_vMoveToVector;
	bool m_bMoveToIsValid;


	int m_iRespawnState;


	int GetNextWaypoint() const
	{
		dataStack<int> tempStack = m_stBotPaths;
		int iNextWaypoint = m_iCurrentWaypointIndex;

		while (!tempStack.IsEmpty() && iNextWaypoint == m_iCurrentWaypointIndex)
		{
			iNextWaypoint = tempStack.ChooseFromStack();
		}

		tempStack.Init();

		return iNextWaypoint;
	}

	void SetLadderAngles(const Vector& vAngles)
	{
		m_vLadderAngles = vAngles;
		m_bLadderAnglesSet = true;
	}

	void UnSetLadderAngleAndMovement()
	{
		m_bLadderAnglesSet = false;
		m_iLadderButtons = 0;
	}

	Vector GetLadderAngles()
	{
		return m_vLadderAngles;
	}

	bool LadderAnglesSet() const
	{
		return m_bLadderAnglesSet;
	}

	bool LadderMovementSet() const
	{
		return m_iLadderButtons != 0;
	}


	int m_iQuakeItems;

	bool DMC_HasInvulnerability() const
	{
		return (m_iQuakeItems & 1 << static_cast<int>(DMCWeapon::INVULNERABILITY)) > 0;
	}
	bool DMC_HasInvisibility() const
	{
		return (m_iQuakeItems & 1 << static_cast<int>(DMCWeapon::INVISIBILITY)) > 0;
	}

	int m_iExperience;
	int m_iLevel;


	float m_fNextClearFailedGoals;

	short m_siLadderDir;

	int m_iWaypointGoalIndex;

	int m_iCurrentWaypointIndex;

	int m_iPrevWaypointIndex;

	int m_iCurrentWaypointFlags;

	float m_fPrevWaypointDist;

	float m_fLastSeeWaypoint;

	edict_t* m_pAvoidEntity;

	float m_fStuckTime;

	float m_fMoveSpeed;
	float m_fMaxSpeed;
	float m_fIdealMoveSpeed;

	float m_fUpSpeed;
	float m_fUpTime;

	float m_fStrafeSpeed;
	float m_fStrafeTime;

	float m_fTurnSpeed;

	float m_fStartJumpTime;
	float m_fEndJumpTime;

	float m_fStartDuckTime;
	float m_fEndDuckTime;

	float m_fFindPathTime;

	float m_fWallAtLeftTime;
	float m_fWallAtRightTime;

	float m_fUpdateVisiblesTime;

	float m_fLookForBuildableTime;

	float m_fLastCallRunPlayerMove;
	unsigned char m_iMsecVal;
	float m_fMsecDel;
	float m_fSecDelTime;


	short m_iResources;


	edict_t* m_pLaughEdict;
	edict_t* m_pKilledEdict;
	edict_t* m_pKillerEdict;
	edict_t* m_pHurtEdict;
	Vector m_vHurtOrigin;
	float m_fHurtTime;

	bool m_bSaidGreetings;



	eBotTask m_iLastBotTask;
	eBotTask m_iLastFailedTask;
	eScheduleDesc m_iLastFailedSchedule;

	bool m_bHasOrder;

	AvHOrderType m_iOrderType;

	bool m_bHasAskedForOrder;

	float m_fFailedTaskTime;



	edict_t* m_pEnemy;

	float	 m_fAimFactor;
	float    m_fFirstSeeEnemyTime;
	float    m_fLastSeeEnemyTime;
	float    m_fGetAimVectorTime;
	Vector   m_vOffsetVector;
	edict_t* m_pLastEnemy;

	CBotReputation* m_pEnemyRep;

	int m_iPrimaryWeaponId;
	int m_iSecondaryWeaponId;


	int m_iCombatInfo;

	edict_t* m_pSquadLeader;
	float    m_fFollowSquadTime;
	Vector m_vTeleporter;
	float m_fNextCheckTeleporterExitTime;

	bool     m_bNeedToInit;

	float    m_fJoinServerTime;
	float    m_fJoinGameTime;
	float    m_fDistanceFromWall;

	int      m_iNumGamesOnServer;

	float m_fLeaveTime;

	CBotTasks m_Tasks;

	eBotLookTask m_CurrentLookTask;


	CBotFailedPaths m_stFailedPaths;
	int m_iLastFailedWaypoint;
	dataStack<int> m_FailedGoals;

	dataStack<int>   m_stBotPaths;

	CBot()
	{
		Init();
	}

	CBot(edict_t* newpEdict)
	{
		SetEdict(newpEdict);
	}

	void BotSquadLeaderThink();

	void SetEdict(edict_t* pSetEdict);

	void RunPlayerMove();

	void Init();


	void WorkViewAngles();
	void WorkMoveDirection();
	void SetViewAngles(const Vector& pOrigin);


	void EnemyDown(edict_t* pEnemy);
	bool IsEnemy(edict_t* pEntity);

	void FreeLocalMemory();

	int GetLadderDir(bool bCheckWaypoint = false) const;

	bool NotStartedGame();

	void StartGame();

	void ReplyToMessage(char* szMessage, edict_t* pSender, int iTeamOnly);

	void FreeGlobalMemory()
	{
		this->FreeLocalMemory();

		Init();
	}

	void DuckAndJump();
	void JumpAndDuck();

	CBotTask* currentTask() const
	{
		return m_CurrentTask;
	}

	void ClearTasks()
	{

		m_OrderTask = CBotTask(BOT_TASK_NONE);

		m_CurrentTask = nullptr;

		m_Tasks.FlushTasks();

	}

	void BotCommand();

	void UpdateMsec();


	void FaceLadderWall() const;
	void BotOnLadder();

	void UseTank(edict_t* pTank);

	bool IsInVisibleList(edict_t* pEntity) const;

	bool HasUpgraded(int iUpgrade) const;

	bool FVisible(const edict_t* pEntity);

	bool FVisible(const Vector& vecOrigin) const;

	bool FInViewCone(Vector* pOrigin) const;

	float DotProductFromOrigin(const Vector* pOrigin) const;

	Vector GetGunPosition() const
	{
		return pev->origin + pev->view_ofs;
	}

	bool     IsAlive() const
	{
		return pev->deadflag == DEAD_NO && pev->health > 0;
	}

	bool     SwitchWeapon(byte iId);

	bool     IsCurrentWeapon(const int iId) const
	{
		if (m_pCurrentWeapon == nullptr)
			return false;
		return m_pCurrentWeapon->GetID() == iId;
	}

	bool     FlashlightIsOn() const
	{
		return (pev->effects & EF_DIMLIGHT) == EF_DIMLIGHT;
	}

	void     FlashlightTurnOn() const
	{
		if (!FlashlightIsOn())
		{
			pev->impulse = 100;
		}
	}

	void     FlashlightTurnOff() const
	{
		if (FlashlightIsOn())
		{
			pev->impulse = 100;
		}
	}

	bool CanAvoid(edict_t* pEntity, float fDistanceToEntity, float fAvoidDistance) const;

	static void ChangeAngles(float* fSpeed, const float* fIdeal, float* fCurrent, float* fUpdate);

	bool IsOnLadder() const
	{
		return pev->movetype == MOVETYPE_FLY;
	}

	void Jump() const
	{
		pev->button |= IN_JUMP;
	}

	bool CanFly() const;



	void     Duck() const
	{
		pev->button |= IN_DUCK;
	}

	eClimbType GetClimbType() const;

	bool     PrimaryAttack() const;

	bool     SecondaryAttack() const
	{
		pev->button |= IN_ATTACK2;

		if (pev->button & IN_RELOAD)
			return false;

		return true;
	}

	void Use() const
	{
		pev->button |= IN_USE;
	}

	void AltButton() const
	{
		pev->button |= IN_ALT1;
	}

	void Reload() const
	{
		pev->button |= IN_RELOAD;
	}


	void     UpdateCondition(const int iCondition)
	{
		m_ibBotConditions |= iCondition;
	}

	bool     HasCondition(const int iCondition) const
	{
		return (m_ibBotConditions & iCondition) == iCondition;
	}

	void     RemoveCondition(const int iCondition)
	{
		m_ibBotConditions &= ~iCondition;
	}

	void     UpdateConditions();



	bool     WantToFollowEnemy(const edict_t* pEnemy) const;

	bool	 FacingIdeal() const;

	bool     CanPickup(const edict_t* pPickup) const;

	void     HearSound(eSoundType iSound, const Vector& vOrigin, edict_t* pEdict);

	void     Think();

	bool     Touch(edict_t* pentTouched);

	void     Blocked(const edict_t* pentBlocked);

	int      GetTeam() const;

	void     BotEvent(eBotEvent iEvent, edict_t* pInfo = nullptr, edict_t* pExtInfo = nullptr, float* pFloatInfo = nullptr);

	void     SpawnInit(bool bInit);

	edict_t* FindEnemy();


	void     EnemyFound(edict_t* pEnemy);

	bool     HasSeenEnemy(const edict_t* pEnemy) const;

	Vector   GetAimVector(const edict_t* pBotEnemy);

	float    DistanceFrom(const Vector& vOrigin, bool twoD = false) const;

	void     BotEvent_Leaving();
	void     BotEvent_TaskFail() const;
	void     BotEvent_TaskComplete() const;
	void     BotEvent_HearTeammateDie(edict_t* pInfo);
	void     BotEvent_SeeTeammateDie(edict_t* pInfo, edict_t* pExtInfo);
	void     BotEvent_KillSelf();
	void     BotEvent_SeePlayerDie(edict_t* pInfo, edict_t* pExtInfo);
	void     BotEvent_SeeEnemyKill(edict_t* pInfo, edict_t* pExtInfo);
	void     BotEvent_Kill(edict_t* pInfo);
	void     BotEvent_Died(edict_t* pInfo);

	void	 RunForCover(const Vector& vOrigin, bool bDoItNow = false, int iScheduleId = 0);








	void     Impulse(const int impulse) const { pev->impulse = impulse; }

	int		SpeciesOnTeam(int iSpecies) const;

	void	 BotChat(eBotChatType iChatType, edict_t* pChatEdict = nullptr, bool bSayNow = false);

	bool     BotCanUseBuiltStructure(const edict_t* structure) const;
	edict_t* BotCheckForWeldables();
	float    DistanceFromEdict(const edict_t* pEntity) const;



	bool     IsInReadyRoom() const;

	float NS_AmountOfEnergy() const
	{
		return pev->fuser3 / 10.0f;
	}

	bool     IsCommander() const;
	bool     IsMarine() const;

	bool     IsGestating() const;
	bool     IsAlien() const;
	bool     IsSkulk() const;
	bool     IsGorge() const;
	bool     IsLerk() const;
	bool     IsFade() const;
	bool     IsOnos() const;



	bool     UpdateVisibles();

	bool     BotCanTalk();
	void     BotSay(const char* msg);

	bool     IsWallSticking() const { return (pev->iuser4 & MASK_WALLSTICKING) == MASK_WALLSTICKING && (pev->flags & FL_ONGROUND) == 0 && pev->waterlevel < 2; }

	bool hasWeb() const;
	bool hasBlink() const;

	bool LowOnAmmo() const
	{
		return m_weapon.LowOnAmmo();
	}

	bool     HasJetPack() const { return IsMarine() && (pev->iuser4 & MASK_UPGRADE_7) == MASK_UPGRADE_7; }
	bool     HasUser4Mask(const int iBits) const { return (pev->iuser4 & iBits) == iBits; }
















	bool     HasWeapon(int iWeapon) const;

	bool     HasWeapons() const
	{
		return m_iBotWeapons != 0;
	}


	int m_iSICarryType;
	int m_iSIMaxArmor;
};

constexpr int HUD_TEXT_LENGTH = 256;

enum : std::uint8_t
{
	HUD_EFFECT_FADE_IN_OUT = 0,
	HUD_EFFECT_CREDITS = 1,
	HUD_EFFECT_FADE_SCAN_OUT = 2
};

class HudText
{
public:

	HudText()
	{
		Initialise();
	}

	HudText(const bool tooltip) : m_textParms()
	{
		Initialise();

		if (tooltip)
		{
			SetColour1(Vector(255, 255, 0), 75);
			SetColour2(Vector(127, 127, 0), 0);

			SetPosition(0.1f, 0.6f);
			SetEffect(HUD_EFFECT_FADE_SCAN_OUT);
			SetEffectTime(0.1f);
			SetHoldTime(3.0f);
			SetFadeTime(0.1f, 1.0f);
			SetChannel(3);
		}
	}

	void SetPosition(const float x, const float y)
	{

		m_textParms.x = x;
		m_textParms.y = y;
	}

	void SetEffect(const int effect)
	{

		m_textParms.effect = effect;
	}

	void SetFadeTime(const float fadein, const float fadeout)
	{
		m_textParms.fadeinTime = fadein;
		m_textParms.fadeoutTime = fadeout;
	}

	void SetHoldTime(const float holdtime)
	{
		m_textParms.holdTime = holdtime;
	}

	void SetChannel(const int channel)
	{
		m_textParms.channel = channel;
	}

	void SetEffectTime(const float time)
	{
		m_textParms.fxTime = time;
	}

	void SayMessage(const char* message, edict_t* pPlayer);
	void SayMessage(const char* message, const Vector& colour1, const Vector& colour2, edict_t* pPlayer);
	void Initialise();
	void SetColour1(const Vector& colours, const int alpha)
	{
		m_textParms.r1 = static_cast<byte>(colours.x);
		m_textParms.g1 = static_cast<byte>(colours.y);
		m_textParms.b1 = static_cast<byte>(colours.z);
		m_textParms.a1 = static_cast<byte>(alpha);
	}
	void SetColour2(const Vector& colours, const int alpha)
	{
		m_textParms.r2 = static_cast<byte>(colours.x);
		m_textParms.g2 = static_cast<byte>(colours.y);
		m_textParms.b2 = static_cast<byte>(colours.z);
		m_textParms.a2 = static_cast<byte>(alpha);
	}
	void InitMessage(const char* message);

private:
	hudtextparms_t m_textParms;
	char m_sMessage[HUD_TEXT_LENGTH];
};


constexpr int STRING_HASHES = 26;

class CStoredStrings
{
public:

	CStoredStrings()
	{
		for (dataStack<char*>& i : szStringsHead)
			i.Init();
	}

	void FreeStrings()
	{
		for (dataStack<char*>& i : szStringsHead)
		{
			dataStack<char*> s_tempStack = i;

			while (!s_tempStack.IsEmpty())
			{
				if (void* pFree = s_tempStack.ChooseFromStack())
				{
					std::free(pFree);
					pFree = nullptr;
				}
			}

			i.Destroy();
		}
	}

	char* GetString(const char* szString)
	{
		const unsigned char iHashNum = static_cast<unsigned char>(szString[0]);

		const int iHashValue = iHashNum % STRING_HASHES;

		assert(iHashValue < STRING_HASHES);

		dataStack<char*> s_tempStack = szStringsHead[iHashValue];

		while (!s_tempStack.IsEmpty())
		{
			char* l_RetString = s_tempStack.ChooseFromStack();

			if (strcmpi(l_RetString, szString) == 0)
			{
				s_tempStack.Init();

				return l_RetString;
			}
		}



		char* szNewString = static_cast<char*>(std::malloc(sizeof(char) * std::strlen(szString) + 1));
		if (szNewString == nullptr) {
			throw std::bad_alloc();
		}
		std::strcpy(szNewString, szString);

		szStringsHead[iHashValue].Push(szNewString);

		return szNewString;
	}
private:
	dataStack<char*> szStringsHead[STRING_HASHES];
};


class CPendingToolTips
{
public:
	CPendingToolTips()
	{
		m_fNextTime = 0;
	}

	void Clear()
	{
		m_Tooltips.Destroy();
	}

	void Add(eToolTip tooltip)
	{
		m_Tooltips.Add(tooltip);
	}

	void Think(edict_t* pPlayer);

private:
	dataQueue<eToolTip> m_Tooltips;
	float m_fNextTime;
};

class CBotMenu;

constexpr int MAX_STORED_AUTOWAYPOINT = 5;

constexpr int CLIENT_CMD_PROJ_REPEL = 1;
constexpr int CLIENT_CMD_GREN_DEACT = 2;

constexpr int JUMP_TYPE_JUMP = 0;
constexpr int JUMP_TYPE_STUNT = 1;

class CClient
{
public:

	CClient()
	{
		Init();
	}

	void Think();

	void Init()
	{
		std::memset(this, 0, sizeof(CClient));

		m_iCurrentWaypoint = -1;
		m_iPlayerId = -1;
		m_iPathWaypointCreateIndex = -1;
		m_iPathWaypointRemoveIndex = -1;
		m_iLastMenuItemSelected = -1;
		m_Tooltips.Clear();

		m_iDebugBot = -1;
	}

	char* GetPass()
	{
		return m_szPass;
	}

	~CClient()
	{
		if (m_vTeleportVector)
		{
			delete m_vTeleportVector;
			m_vTeleportVector = nullptr;
		}
		m_iWonId = 0;
	}

	char* steamID()
	{
		return m_szSteamId;
	}

	bool IsUsed() const
	{
		return m_pPlayer != nullptr;
	}

	void SetAccessLevel(const int iAccessLevel)
	{
		m_iAccessLevel = iAccessLevel;
	}

	int GetAccessLevel() const
	{
		return m_iAccessLevel;
	}

	bool IsPlayer(edict_t* pPlayer) const
	{
		return m_pPlayer == pPlayer;
	}

	edict_t* GetPlayer() const
	{
		return m_pPlayer;
	}

	bool HasPlayerName(const char* szPlayerName) const
	{
		if (szPlayerName == const_cast<char*>(STRING(m_pPlayer->v.netname)))
			return true;

		return std::strcmp(szPlayerName, STRING(m_pPlayer->v.netname)) == 0;
	}

	unsigned GetWonId() const
	{
		return m_iWonId;
	}

	void SetEdict(edict_t* pPlayer);

	void UpdatePlayerRepId(const int iId)
	{
		m_iPlayerId = iId;
	}

	void AddNewToolTip(eToolTip iToolTip);

	int GetPlayerRepId() const
	{
		return m_iPlayerId;
	}

	void RemoveTeleportVector()
	{
		if (m_vTeleportVector)
		{
			delete m_vTeleportVector;
			m_vTeleportVector = nullptr;
		}
	}

	void setSteamID();

	void SetTeleportVector(const Vector& vOrigin)
	{
		RemoveTeleportVector();
		m_vTeleportVector = new Vector(vOrigin);
	}

	const Vector* GetTeleportVector() const
	{
		return m_vTeleportVector;
	}

	void addCmd(const int cmd) { m_iCmd |= cmd; }
	void remCmd(const int cmd) { m_iCmd &= ~cmd; }
	bool hasCmd(const int cmd) const { return (m_iCmd & cmd) == cmd; }
	void toggleCmd(const int cmd) { if (hasCmd(cmd)) remCmd(cmd); else addCmd(cmd); }

	void FreeGlobalMemory();

	edict_t* m_pForceGripEntity;

	bool m_bNoTouch;

	bool m_bWaypointOn;
	bool m_bWaypointPathsOn;

	float m_fWaypointDisplayTime;
	int m_iCurrentWaypoint;

	CPendingToolTips m_Tooltips;

	CBotMenu* m_pMenu;

	int m_iPathWaypointCreateIndex;
	int m_iPathWaypointRemoveIndex;

	int m_iLastMenuItemSelected;

	float m_fJoinServerTime;

	bool m_bRecheckAuth;

	int m_iDebugBot;
	edict_t* m_pDebugEnt;
	float m_fDebugEntTime;

	void SetPass(const char* szPass)
	{
		std::strncpy(m_szPass, szPass, BOT_MAX_PASSWORD_LEN - 1);
		m_szPass[BOT_MAX_PASSWORD_LEN - 1] = 0;

		m_bRecheckAuth = true;
	}

	bool HasToolTipSent(eToolTip iToolTip) const
	{
		return (m_iToolTipsSent & 1 << static_cast<int>(iToolTip)) != 0;
	}

	void ToolTipSent(eToolTip iToolTip)
	{
		m_iToolTipsSent |= 1 << static_cast<int>(iToolTip);
	}

	void AutoWaypoint(const int state = -1)
	{
		m_bDebugAutoWaypoint = false;
		m_bSetUpAutoWaypoint = false;

		if (state == 2)
			m_bDebugAutoWaypoint = true;

		if (state == -1)
			m_bAutoWaypoint = !m_bAutoWaypoint;
		else
		{
			m_bAutoWaypoint = (state > 0);
		}
	}

	bool IsAutoWaypointOn() const
	{
		return m_bAutoWaypoint;
	}

	void TFCTeleExitDestroyed()
	{
		if (edict_t* pEntrance = m_pTFCTeleEntrance.Get())
			pEntrance->v.euser1 = nullptr;

		m_pTFCTeleExit.Set(nullptr);
	}

	void setTFCTeleExit(edict_t* pEntity)
	{
		m_pTFCTeleExit.Set(pEntity);
	}

	edict_t* getTFCTeleExit() const
	{
		return m_pTFCTeleExit.Get();
	}

	void TFCTeleEntranceDestroyed()
	{
		m_pTFCTeleEntrance.Set(nullptr);
	}

	void setTFCTeleEntrance(edict_t* pEntity)
	{
		m_pTFCTeleEntrance.Set(pEntity);
	}

	edict_t* getTFCTeleEntrance() const
	{
		return m_pTFCTeleEntrance.Get();
	}

	void TFCSentryDestroyed()
	{
		m_pSentry.Set(nullptr);
	}

	void setTFCSentry(edict_t* pEntity)
	{
		m_pSentry.Set(pEntity);
	}

	edict_t* getTFCSentry() const
	{
		return m_pSentry.Get();
	}

	void checkBuiltSentry();

	void clearIgnoreSentries();

	void addIgnoreSentry(edict_t* pEdict);

private:

	int m_iCmd;
	int m_iToolTipsSent;

	char m_szPass[BOT_MAX_PASSWORD_LEN];

	unsigned m_iWonId;

	int m_iAccessLevel;

	int m_iPlayerId;

	Vector* m_vTeleportVector;

	bool m_bAutoWaypoint;

	CAutoWaypointCheck m_vLastAutoWaypointCheckPos[MAX_STORED_AUTOWAYPOINT];
	Vector m_vLastAutoWaypointPlacePos;
	float m_fLastAutoWaypointCheckTime;
	bool m_bSetUpAutoWaypoint;
	bool m_bDebugAutoWaypoint;

	float m_fCanPlaceJump;
	short m_iJumpType;
	int  m_iLastButtons;

	int m_iLastLadderWaypointIndex;
	int m_iLastJumpWaypointIndex;

	int m_iLastMoveType;

	float m_fCanPlaceLadder;

	int m_iJoinLadderWaypointIndex;

	float m_fDebugBotTime;

	MyEHandle m_pTFCTeleExit;
	MyEHandle m_pTFCTeleEntrance;
	MyEHandle m_pSentry;

	float m_fCheckSentryTime;

	dataUnconstArray<edict_t*> ignoreSentries;

	char m_szSteamId[STEAM_ID_LEN];
protected:
	edict_t* m_pPlayer;
};

class CClients
{
public:
	CClients()
	{
		for (CClient& m_Client : m_Clients)
			m_Client = CClient();
	}

	edict_t* FindClient(const char* szPlayerName) const
	{
		for (const CClient& m_Client : m_Clients)
		{
			if (m_Client.IsUsed())
			{
				if (m_Client.HasPlayerName(szPlayerName))
					return m_Client.GetPlayer();
			}
		}

		return nullptr;
	}

	CClient* GetClientByRepId(int iRepId);

	CClient* ClientConnected(edict_t* pPlayer);

	void ClientDisconnected(edict_t* pPlayer);

	static void ClientDisconnected(CClient* pClient);

	CClient* GetClientByIndex(const int iIndex)
	{
		if (iIndex >= 0 && iIndex < MAX_PLAYERS)
			return &m_Clients[iIndex];

		return nullptr;
	}

	CClient* GetClientByEdict(edict_t* pPlayer)
	{
		if (pPlayer == nullptr)
			return nullptr;

		int iIndex = ENTINDEX(pPlayer);

		if (iIndex <= gpGlobals->maxClients)
		{
			iIndex--;

			if (iIndex >= 0)
			{
				if (m_Clients[iIndex].GetPlayer() == nullptr)
					return nullptr;

				return &m_Clients[iIndex];
			}
		}

		return nullptr;













	}

	void FreeGlobalMemory()
	{
		for (CClient& m_Client : this->m_Clients)
		{
			m_Client.FreeGlobalMemory();
		}
	}

private:
	CClient m_Clients[MAX_PLAYERS];
};

class CAllowedPlayer
{
public:

	CAllowedPlayer()
	{
		std::memset(this, 0, sizeof(CAllowedPlayer));
	}

	CAllowedPlayer(const char* szName, const char* szPass, const int iAccessLevel, const char* szSteamId)
	{
		std::strcpy(m_szName, szName);
		std::strncpy(m_szPass, szPass, BOT_MAX_PASSWORD_LEN - 1);
		m_szPass[BOT_MAX_PASSWORD_LEN - 1] = 0;
		std::strncpy(m_szSteamId, szSteamId, STEAM_ID_LEN - 1);
		m_szSteamId[STEAM_ID_LEN - 1] = 0;
		m_iAccessLevel = iAccessLevel;
	}

	bool steamID_defined() const
	{
		return m_szSteamId[0] != 0;
	}

	bool IsForSteamID(const char* steamID) const
	{
		if (steamID && *steamID && *m_szSteamId)
			return std::strcmp(m_szSteamId, steamID) == 0;

		return false;
	}

	bool operator == (const CAllowedPlayer& player) const
	{
		return (player.IsForName(m_szName) && player.IsForPass(m_szPass)) || player.IsForSteamID(m_szSteamId);
	}

	bool IsForName(const char* szName) const
	{
		return std::strcmp(szName, m_szName) == 0;
	}

	bool IsForPass(const char* szPass ) const
	{
		return FStrEq(m_szPass, szPass);
	}

	bool IsForClient(CClient* pClient) const;

	void GiveClientAccess(CClient* pClient) const
	{
		pClient->SetAccessLevel(m_iAccessLevel);
	}

	void ShowUser(edict_t* pEntity)
	{
		BotMessage(pEntity, 0, R"(name="%s", pass="%s", accesslevel=%d, steamID="%s")", m_szName, m_szPass, m_iAccessLevel, m_szSteamId);
	}


	const char* GetName() const
	{
		return m_szName;
	}

private:
	char m_szName[64];
	char m_szPass[BOT_MAX_PASSWORD_LEN];
	int m_iAccessLevel;
	char m_szSteamId[STEAM_ID_LEN];
};

class CAllowedPlayers
{
public:

	CAllowedPlayers()
	{
		std::memset(this, 0, sizeof(CAllowedPlayers));
	}

	void ShowUsers(edict_t* pEntity) const
	{
		dataStack<CAllowedPlayer> tempStack = m_AllowedPlayers;

		while (!tempStack.IsEmpty())
		{
			CAllowedPlayer* pPlayer = tempStack.ChoosePointerFromStack();

			if (!pPlayer)
				continue;

			pPlayer->ShowUser(pEntity);
		}
	}

	void AddPlayer(const char* szName, const char* szPass, const int iAccessLevel, const char* szSteamId)
	{
		const CAllowedPlayer PlayerToAdd = CAllowedPlayer(szName, szPass, iAccessLevel, szSteamId);

		m_AllowedPlayers.Remove(PlayerToAdd);

		m_AllowedPlayers.Push(PlayerToAdd);
	}

	void RemovePlayer(const char* szName, const char* szPass, const char* szSteamId)
	{
		m_AllowedPlayers.Remove(CAllowedPlayer(szName, szPass, 0, szSteamId));
	}

	CAllowedPlayer* GetPlayer(CClient* pClient) const
	{
		dataStack<CAllowedPlayer> tempStack = m_AllowedPlayers;

		while (!tempStack.IsEmpty())
		{
			CAllowedPlayer* Player = tempStack.ChoosePointerFromStack();

			if (!Player)
				continue;

			if (Player->IsForClient(pClient))
			{
				tempStack.Init();

				return Player;
			}
		}

		return nullptr;
	}

	void Destroy()
	{
		m_AllowedPlayers.Destroy();
	}
private:
	dataStack<CAllowedPlayer> m_AllowedPlayers;
};


class CBotCvar
{
public:
	virtual ~CBotCvar() = default;

	CBotCvar()
	{
		m_iAccessLevel = 0;
		m_bCanUseOnDedicatedServer = false;
		m_szCvarName = nullptr;
	}

	const char* GetCommandName() const
	{
		return m_szCvarName;
	}

	virtual eBotCvarState action(CClient* pClient, const char* arg1, const char* arg2, const char* arg3, const char* arg4)
	{
		return BOT_CVAR_ERROR;
	}

	bool error() const
	{
		return !m_bCanUseOnDedicatedServer && IS_DEDICATED_SERVER();
	}

	void setupCommand(const char* szCvarName, int iAccessLevel, bool bCanUseOnDedicatedServer = true);

	bool needAccess(const int iAccessLevel) const
	{
		if (m_iAccessLevel > 0)
			return (iAccessLevel & m_iAccessLevel) == 0;

		return false;
	}

	bool IsCvar(const char* szCvarName) const
	{
		if (szCvarName == m_szCvarName)
			return true;

		return std::strcmp(szCvarName, m_szCvarName) == 0;
	}

	virtual void showHelp(edict_t* pEntity)
	{
		BotMessage(pEntity, 0, "There is no help for this command");
	}

private:

	int m_iAccessLevel;
	char* m_szCvarName;
	bool m_bCanUseOnDedicatedServer;
};

class CBotCvarList
{
public:

	void Destroy()
	{
		dataStack<CBotCvar*> l_tempCvars = m_Cvars;

		while (!l_tempCvars.IsEmpty())
		{
			const CBotCvar* l_Cvar = l_tempCvars.ChooseFromStack();

			delete l_Cvar;
		}

		m_Cvars.Destroy();
	}

	void AddCvar(CBotCvar* theCommand);










	CBotCvar* GetCvar(const char* szCvarName) const
	{
		if (szCvarName == nullptr)
			return nullptr;

		dataStack<CBotCvar*> l_tempCvars = m_Cvars;

		while (!l_tempCvars.IsEmpty())
		{
			CBotCvar* l_Cvar = l_tempCvars.ChooseFromStack();

			if (l_Cvar->IsCvar(szCvarName))
			{
				l_tempCvars.Init();

				return l_Cvar;
			}
		}

		return nullptr;
	}

	void PrintCommands(edict_t* pEdict) const
	{
		dataStack<CBotCvar*> tempStack = m_Cvars;

		while (!tempStack.IsEmpty())
		{
			const CBotCvar* pCommand = tempStack.ChooseFromStack();

			BotMessage(pEdict, 0, "\"%s\"", pCommand->GetCommandName());
		}
	}

private:
	dataStack<CBotCvar*> m_Cvars;
};

struct SBotChatMessages
{
	dataUnconstArray<char*> m_Laugh[3];
	dataUnconstArray<char*> m_Thanks[3];
	dataUnconstArray<char*> m_Greetings[3];
	dataUnconstArray<char*> m_Killed[3];
	dataUnconstArray<char*> m_Kills[3];
	dataUnconstArray<char*> m_LeaveGame[3];

	dataUnconstArray<char*> m_Idle;
	dataUnconstArray<char*> m_Help;
};

class CModInfo
{
public:

	CModInfo()
	{
		m_szModFolder[0] = 0;
		m_szDllFile[0] = 0;
		m_iModId = 0;
	}

	CModInfo(const char* szModFolder, const char* szDllFile, const int iModId)
	{
		std::strcpy(m_szModFolder, szModFolder);
		std::strcpy(m_szDllFile, szDllFile);
		m_iModId = iModId;
	}

	bool IsForMod(const char* szFolder) const
	{
		return strcmpi(szFolder, m_szModFolder) == 0;
	}

	short GetModId() const
	{
		return m_iModId;
	}

	const char* GetDllFileName(const char* szFolder);

private:
	char m_szModFolder[16];
	char m_szDllFile[16];
	int m_iModId;
};

class CModInfos
{
public:
	void AddMod(const char* szModFolder, const char* szDllFile, const int iModId)
	{
		m_Mods.Push(CModInfo(szModFolder, szDllFile, iModId));
	}

	CModInfo* GetModInfo(const char* szModFolder) const
	{
		dataStack<CModInfo> tempStack = m_Mods;

		while (!tempStack.IsEmpty())
		{
			CModInfo* pInfo = tempStack.ChoosePointerFromStack();

			if (!pInfo)
				continue;

			if (pInfo->IsForMod(szModFolder))
			{
				tempStack.Init();

				return pInfo;
			}
		}

		return nullptr;
	}

	void DestroyInfo()
	{
		m_Mods.Destroy();
	}
private:
	dataStack<CModInfo> m_Mods;
};


typedef struct
{
	edict_t* pEntity;
	string_t szMaster;
}entity_master_t;

typedef struct
{
	Vector vOrigin;

	int mStatus;
	int mUnderAttack;
	int mTechnology;

	edict_t* pHive;
}hive_info_t;

constexpr int BOT_MAX_HIVES = 3;

typedef enum : std::uint8_t { MASTER_NONE, MASTER_NOT_TRIGGERED, MASTER_TRIGGERED, MASTER_FAULT } eMasterType;

class CMasterEntity
{
public:
	CMasterEntity(edict_t* pEntity, const char* szMasterName)
	{
		m_pEntity = pEntity;
		m_szMasterName = new char[std::strlen(szMasterName) + 1];
		std::strcpy(m_szMasterName, szMasterName);
	}

	~CMasterEntity()
	{
		delete m_szMasterName;
		m_szMasterName = nullptr;
		m_pEntity = nullptr;
	}

	bool IsForEntity(edict_t* pEntity) const
	{
		return m_pEntity == pEntity;
	}

	eMasterType CanFire(edict_t* pActivator) const;

	edict_t* FindButton(const Vector& vOrigin) const;

private:
	char* m_szMasterName;
	edict_t* m_pEntity;
};

class CMasterEntities
{
public:
	void FreeLocalMemory()
	{
		dataStack<CMasterEntity*> temp = m_Masters;

		while (!temp.IsEmpty())
		{
			const CMasterEntity* m = temp.ChooseFromStack();

			delete m;
			m = nullptr;
		}

		m_Masters.Destroy();
	}

	void AddMaster(edict_t* pEntity, const char* szMasterName)
	{
		m_Masters.Push(new CMasterEntity(pEntity, szMasterName));
	}

	eMasterType EntityCanFire(edict_t* pEntity, edict_t* pActivator) const
	{
		if (const CMasterEntity* pMaster = GetMaster(pEntity))
			return pMaster->CanFire(pActivator);

		return MASTER_NONE;
	}

	edict_t* GetButtonForEntity(edict_t* pEntity, const Vector& vOrigin) const
	{
		if (const CMasterEntity* pMaster = GetMaster(pEntity))
			return pMaster->FindButton(vOrigin);

		return nullptr;
	}

private:

	CMasterEntity* GetMaster(edict_t* pEntity) const
	{
		dataStack<CMasterEntity*> tempStack = m_Masters;

		while (!tempStack.IsEmpty())
		{
			CMasterEntity* pMaster = tempStack.ChooseFromStack();

			if (pMaster->IsForEntity(pEntity))
			{
				tempStack.Init();

				return pMaster;
			}
		}

		return nullptr;
	}

	dataStack<CMasterEntity*> m_Masters;
};

class CStructure
{
public:

	CStructure()
	{
		m_pEntity = nullptr;
		m_fEndAttack = 0.0f;
		m_fPrevHealth = 0.0f;
	}

	CStructure(edict_t* pEdict)
	{
		m_pEntity = pEdict;
		m_fEndAttack = 0.0f;
		m_fPrevHealth = m_pEntity->v.health;
	}

	bool IsUnderAttack() const
	{
		return m_fEndAttack > gpGlobals->time;
	}

	void UnderAttack()
	{
		m_fEndAttack = gpGlobals->time + 1.0f;
	}

	void Update()
	{
		if (m_pEntity && !FNullEnt(m_pEntity))
		{
			if (m_fPrevHealth > m_pEntity->v.health)
				UnderAttack();
			m_fPrevHealth = m_pEntity->v.health;
		}
		else
			m_fPrevHealth = 0.0f;
	}

	bool IsValid() const
	{
		return m_pEntity && !m_pEntity->free &&
			m_pEntity->v.health && (EntityIsAlienStruct(m_pEntity) || EntityIsMarineStruct(m_pEntity));
	}

	int GetStructureType() const
	{
		return m_pEntity->v.iuser3;
	}

	edict_t* GetEntity() const
	{
		return m_pEntity;
	}

	bool operator == (CStructure pStruct) const
	{
		return m_pEntity == pStruct.GetEntity();
	}

private:

	float m_fEndAttack;
	float m_fPrevHealth;
	edict_t* m_pEntity;
};

constexpr int ALIEN_STRUCT_HASH_MAX = 10;

class CStructures
{
public:

	void AddStructure(edict_t* pStructure, const int iHashVal)
	{
		const int iIndex = iHashVal % ALIEN_STRUCT_HASH_MAX;

		if (!m_Structures[iIndex].IsMember(pStructure))
			m_Structures[iIndex].Push(CStructure(pStructure));
	}

	void FreeLocalMemory()
	{
		for (dataStack<CStructure>& m_Structure : m_Structures)
			m_Structure.Destroy();
	}

	edict_t* Tick(int* iBestPriority)
	{
		int iPriority;

		edict_t* pUnderAttackStruct = nullptr;

		for (dataStack<CStructure>& m_Structure : m_Structures)
		{
			dataStack<CStructure> tempStack = m_Structure;

			while (!tempStack.IsEmpty())
			{
				CStructure* pStructure = tempStack.ChoosePointerFromStack();

				if (!pStructure)
					continue;

				if (pStructure->IsValid())
				{
					pStructure->Update();

					if (pStructure->IsUnderAttack())
					{
						switch (pStructure->GetStructureType())
						{
						case AVH_USER3_HIVE:
							iPriority = 6;
							break;
						case AVH_USER3_DEFENSE_CHAMBER:
							iPriority = 4;
							break;
						case AVH_USER3_MOVEMENT_CHAMBER:
							iPriority = 2;
							break;
						case AVH_USER3_OFFENSE_CHAMBER:
							iPriority = 3;
							break;
						case AVH_USER3_SENSORY_CHAMBER:
							iPriority = 1;
							break;
						case AVH_USER3_ALIENRESTOWER:
							iPriority = 5;
							break;
						case AVH_USER3_COMMANDER_STATION:
							iPriority = 10;
							break;
						case AVH_USER3_TURRET_FACTORY:
							iPriority = 7;
							break;
						case AVH_USER3_ADVANCED_TURRET_FACTORY:
							iPriority = 9;
							break;
						case AVH_USER3_INFANTRYPORTAL:
							iPriority = 8;
							break;
						default:
							iPriority = 0;
							break;
						}

						if (iPriority > *iBestPriority)
						{
							pUnderAttackStruct = pStructure->GetEntity();
							*iBestPriority = iPriority;
						}
					}
				}
				else
				{
					m_Structure.RemoveByPointer(pStructure);

					tempStack = m_Structure;
				}
			}

			if (!tempStack.IsEmpty())
			{
				tempStack.Init();
			}
		}

		return pUnderAttackStruct;
	}

private:
	dataStack<CStructure> m_Structures[ALIEN_STRUCT_HASH_MAX];
};

class CStructToBuild
{
public:
	CStructToBuild()
	{
		m_iAmountOf = 0;
		m_iPriority = 0;
	}

	CStructToBuild(const int iAmount, const int iPriority)
	{
		m_iAmountOf = iAmount;
		m_iPriority = iPriority;
	}

	int m_iAmountOf;
	int m_iPriority;
};

class CThingToBuild
{
public:
	CThingToBuild()
	{
		m_iOffs = CStructToBuild();
		m_iDefs = CStructToBuild();
		m_iMovs = CStructToBuild();
		m_iSens = CStructToBuild();
	}

	CThingToBuild(const int iOffs, const int iDefs, const int iMovs, const int iSens)
	{
		m_iOffs.m_iAmountOf = iOffs;
		m_iDefs.m_iAmountOf = iDefs;
		m_iMovs.m_iAmountOf = iMovs;
		m_iSens.m_iAmountOf = iSens;
	}

	void GetThingsToBuild(int* iOffs, int* iDefs, int* iMovs, int* iSens) const
	{
		*iOffs = m_iOffs.m_iAmountOf;
		*iDefs = m_iDefs.m_iAmountOf;
		*iMovs = m_iMovs.m_iAmountOf;
		*iSens = m_iSens.m_iAmountOf;
	}

	CStructToBuild m_iOffs;
	CStructToBuild m_iDefs;
	CStructToBuild m_iMovs;
	CStructToBuild m_iSens;
};

class CThingsToBuild
{
public:
	CThingsToBuild()
	{
		m_forHive = CThingToBuild(4, 2, 1, 1);
		m_forResTower = CThingToBuild(2, 2, 1, 1);
		m_forOffenseChamber = CThingToBuild(0, 1, 0, 0);
		m_forDefenseChamber = CThingToBuild(0, 0, 0, 0);
		m_forSensoryChamber = CThingToBuild(0, 0, 0, 0);
		m_forMovementChamber = CThingToBuild(0, 0, 0, 0);
	}

	void Clear()
	{
		std::memset(this, 0, sizeof(CThingsToBuild));
	}

	CThingToBuild m_forHive;
	CThingToBuild m_forResTower;
	CThingToBuild m_forOffenseChamber;
	CThingToBuild m_forDefenseChamber;
	CThingToBuild m_forSensoryChamber;
	CThingToBuild m_forMovementChamber;
};

typedef enum : std::uint8_t
{
	BOTCAM_NONE = 0,
	BOTCAM_BOT,
	BOTCAM_ENEMY,
	BOTCAM_WAYPOINT,
	BOTCAM_FP
}eCamLookState;

class CBotCam
{
public:

	CBotCam();

	void Spawn();

	void Think();

	void Clear();

	bool TuneIn(edict_t* pPlayer) const;

	static void TuneOff(const edict_t* pPlayer);

	bool IsWorking() const;

	bool BotHasEnemy() const
	{
		if (!m_pCurrentBot)
			return false;

		return m_pCurrentBot->m_pEnemy != nullptr;
	}

	void SetCurrentBot(CBot* pBot)
	{
		m_pCurrentBot = pBot;
		m_fNextChangeBotTime = gpGlobals->time + RANDOM_FLOAT(5.0f, 7.5f);
		m_fNextChangeState = gpGlobals->time;
	}

private:
	CBot* m_pCurrentBot;
	eCamLookState m_iState;
	edict_t* m_pCameraEdict;
	float m_fNextChangeBotTime;
	float m_fNextChangeState;
	bool m_bTriedToSpawn;
	TraceResult tr;
	int m_iPositionSet;
	Vector vBotOrigin;

};

class CTFCGoal
{
public:

	void init()
	{
		std::memset(this, 0, sizeof(CTFCGoal));
	}

	CTFCGoal()
	{
		init();
	}

	CTFCGoal(edict_t* pEntity)
	{
		init();
		m_pEntity = pEntity;
	}

	bool isEdict(edict_t* pEdict) const
	{
		return m_pEntity == pEdict;
	}

	void setTeam(const int team)
	{
		m_iTeam = team;
	}

	bool isForTeam(const int team) const
	{
		return m_iTeam == team;
	}

	void setGoal(const int goal)
	{
		m_iGoal = goal;
	}

	void setGroup(const int group)
	{
		m_iGroup = group;
	}

	int getGroup() const
	{
		return m_iGroup;
	}

	int getTeam() const
	{
		return m_iTeam;
	}

	int getGoal() const
	{
		return m_iGoal;
	}

	bool isForGroup(const int iGroup) const
	{
		return m_iGroup == iGroup;
	}

	bool isForGoal(const int goal) const
	{
		return m_iGoal == goal;
	}

	edict_t* edict() const
	{
		return m_pEntity;
	}

private:
	edict_t* m_pEntity;
	int m_iTeam;
	int m_iGoal;
	int m_iGroup;
};







































































class CTFCFlags
{
public:

	void FreeMemory()
	{
		m_Flags.Destroy();
		m_Flags.Init();
	}

	CTFCGoal* addFlag(edict_t* pFlag)
	{
		m_Flags.Push(CTFCGoal(pFlag));

		return m_Flags.GetHeadInfoPointer();
	}

	void removePrevFlag()
	{
		m_Flags.Pop();
	}

	static edict_t* getFlag(int team, int active_goal)
	{
		return nullptr;
	}

	bool isFlag(edict_t* pFlag, const int team, const bool bEnemyFlag = false) const
	{
		dataStack<CTFCGoal> tempStack = m_Flags;

		while (!tempStack.IsEmpty())
		{
			const CTFCGoal* pGotFlag = tempStack.ChoosePointerFromStack();

			if (!pGotFlag)
				continue;

			if (pGotFlag->isEdict(pFlag))
			{
				bool bValid;

				if (bEnemyFlag)
					bValid = pGotFlag->getTeam() && !pGotFlag->isForTeam(team);
				else
					bValid = pGotFlag->isForTeam(0) || pGotFlag->isForTeam(team);

				if (bValid)
				{
					tempStack.Init();

					return true;
				}
			}
		}

		return false;
	}

	bool getFlagInfo(edict_t* pFlag, int* group, int* goal, int* team) const
	{
		dataStack<CTFCGoal> tempStack = m_Flags;

		while (!tempStack.IsEmpty())
		{
			const CTFCGoal* pGotFlag = tempStack.ChoosePointerFromStack();

			if (!pGotFlag)
				continue;

			if (pGotFlag->isEdict(pFlag))
			{
				*group = pGotFlag->getGroup();
				*team = pGotFlag->getTeam();
				*goal = pGotFlag->getGoal();

				tempStack.Init();

				return true;
			}
		}

		return false;
	}

	edict_t* getRandomHeldFlagByTeam(const int team) const
	{
		dataStack<CTFCGoal> tempStack = m_Flags;

		while (!tempStack.IsEmpty())
		{
			const CTFCGoal* pGotFlag = tempStack.ChoosePointerFromStack();

			if (!pGotFlag)
				continue;

			edict_t* pFlag = pGotFlag->edict();

			if (pFlag->v.owner && UTIL_GetTeam(pFlag->v.owner) == team)
			{
				tempStack.Init();
				return pFlag;
			}
		}

		return nullptr;
	}

	bool playerHasFlag(edict_t* pPlayer) const
	{
		dataStack<CTFCGoal> tempStack = m_Flags;

		while (!tempStack.IsEmpty())
		{
			const CTFCGoal* pGotFlag = tempStack.ChoosePointerFromStack();

			if (!pGotFlag)
				continue;

			const edict_t* pFlag = pGotFlag->edict();

			if (pFlag->v.owner == pPlayer)
			{
				tempStack.Init();
				return true;
			}
		}

		return false;
	}

private:
	dataStack<CTFCGoal> m_Flags;
};








































































class CTFCCapturePoints
{
public:

	void FreeMemory()
	{
		m_CapPoints.Destroy();
		m_CapPoints.Init();
	}

	CTFCGoal* addCapturePoint(edict_t* cap_point)
	{
		m_CapPoints.Push(CTFCGoal(cap_point));

		return m_CapPoints.GetHeadInfoPointer();
	}

	void removePrevCapPoint()
	{
		m_CapPoints.Pop();
	}

	edict_t* getCapturePoint(int group, int goal, int team, bool noInfo = false);

private:
	dataStack<CTFCGoal> m_CapPoints;
};
















class CBotNSTech
{
public:

	CBotNSTech()
	{
		m_iCost = 0;
		m_iSlot = 0;
		m_iRad = 0;
		m_bAvailable = false;
		m_iMessageId = static_cast<AvHMessageID>(0);

		return;
	}

	CBotNSTech(AvHMessageID iId, const short iCost, const bool bAvailable, const short iRadius, const short iSlot)
	{
		m_iCost = iCost;
		m_iSlot = iSlot;
		m_bAvailable = bAvailable;
		m_iMessageId = iId;
		m_iRad = iRadius;
	}

	bool operator == (const CBotNSTech& other) const
	{
		return other.getID() == getID();
	}

	AvHMessageID getID() const
	{
		return m_iMessageId;
	}

	bool getAvailable() const
	{
		return m_bAvailable;
	}

	int getCost() const
	{
		return m_iCost;
	}

	void update(const CBotNSTech& tech)
	{
		m_bAvailable = tech.getAvailable();
		m_iCost = tech.getCost();
	}

private:
	int m_iCost;
	short m_iSlot;
	short m_iRad;
	bool m_bAvailable;
	AvHMessageID m_iMessageId;
};

class CBotNSTechs
{
public:
	void addTech(const CBotNSTech& tech)
	{
		if (!m_Techs.IsMember(tech))
			m_Techs.Add(tech);
		else
		{
			if (CBotNSTech* pExist = m_Techs.getExisting(tech))
			{
				pExist->update(tech);
			}
		}
	}

	void getTechs(const int iMaxCost, dataUnconstArray<CBotNSTech*> pvTechs)
	{
		for (int i = 0; i < m_Techs.Size(); i++)
		{
			if (m_Techs[i].getCost() < iMaxCost)
				pvTechs.Add(&m_Techs[i]);
		}
	}

	void freeMemory()
	{
		m_Techs.Clear();
	}

private:
	dataUnconstArray<CBotNSTech> m_Techs;
};

class CBotGlobals
{
public:

	CBot* otherBotAtWaypoint(CBot* pBot, const int iWpt)
	{
		for (CBot& m_Bot : m_Bots)
		{
			CBot* pOtherBot = &m_Bot;

			if (pOtherBot == pBot)
				continue;

			if (pOtherBot->m_iCurrentWaypointIndex == iWpt)
				return pOtherBot;
		}

		return nullptr;
	}

	void saveLearnedData() const;
	void loadLearnedData();

	void printBotBoredom(edict_t* pEdictTo)
	{
		for (CBot& m_Bot : m_Bots)
		{
			const CBot* pBot = &m_Bot;

			if (pBot->IsUsed())
			{
				pBot->printBoredoms(pEdictTo);
			}
		}
	}
	void ReadBotFolder();

	TraceResult* Traceline(Vector& vecStart, Vector& vecEnd, IGNORE_MONSTERS igmon, IGNORE_GLASS ignoreGlass, edict_t* pentIgnore)
	{
		UTIL_TraceLine(vecStart, vecEnd, igmon, ignoreGlass, pentIgnore, &m_tr);

		return &m_tr;
	}

	bool NetMessageStarted(int msg_dest, int msg_type, const float* pOrigin, edict_t* ed);

	void ReadThingsToBuild() const;

	bool IsConfigSettingOn(const int iConfigSetting) const
	{
		return (m_iConfigSettings & iConfigSetting) > 0;
	}

	void ChangeConfigSetting(const int iConfigSetting, const int State)
	{
		if (State == 0)
			m_iConfigSettings &= ~iConfigSetting;
		else
			m_iConfigSettings |= iConfigSetting;
	}

	void StartFrame_NS(int& iIndex, CBot*& pBot);
	void StartFrame();

	void ReadConfig();

	void FreeGlobalMemory();

	void FreeLocalMemory();

	void MapInit();

	bool IsNS() const
	{
		return m_bIsNS;
	}

	bool m_bIsNS;

	int m_iTeamCash;
	int m_iSciCount;

	int m_iCarry;
	int m_iCarryTeam;
	int m_iCarryClass;

	int m_iGoal;
	int m_iGoalTeam;
	int m_iGoalClass;

	int m_iNotice;
	int m_iNoticeTeam;
	int m_iNoticeClass;

	int m_iVote;
	int m_iVoteTeam;
	int m_iVoteClass;

	int GetNumJoiningClients() const
	{
		int iNum = 0;

		for (const int m_iJoiningClient : m_iJoiningClients)
			iNum += m_iJoiningClient;

		return iNum;
	}

	edict_t* GetCommander() const
	{
		return m_pCommander.Get();
	}

	void SetCommander(edict_t* pComm)
	{
		m_pCommander.Set(pComm);
	}

	bool IsCombatMap() const
	{
		return m_bCombatMap;
	}

	void Init()
	{
		std::memset(&m_Squads, 0, sizeof(CBotSquads));
		std::memset(m_iJoiningClients, 0, sizeof(int) * MAX_PLAYERS);

		std::memset(m_iTeamScores, 0, sizeof(int) * MAX_TEAMS);

		setDefaults();

#ifndef __linux__
		m_Mods.AddMod("ios", "ios", MOD_IOS);
		m_Mods.AddMod("ns", "ns", MOD_NS);
		m_Mods.AddMod("nsp", "ns", MOD_NS);
		m_Mods.AddMod("ts", "mp", MOD_TS);
		m_Mods.AddMod("BumperCars", "hl", MOD_BUMPERCARS);
		m_Mods.AddMod("dmc", "dmc", MOD_DMC);
		m_Mods.AddMod("rc2", "rc2", MOD_RC2);
		m_Mods.AddMod("RockCrowbar", "rc", MOD_RC);
		m_Mods.AddMod("valve", "hl", MOD_HL_DM);
		m_Mods.AddMod("rcreforged", "hl", MOD_HL_DM);
		m_Mods.AddMod("hlrally", "hlrally", MOD_HL_RALLY);
		m_Mods.AddMod("rspecies", "hl", MOD_RS);
		m_Mods.AddMod("gearbox", "opfor", MOD_GEARBOX);
		m_Mods.AddMod("wizardwars_beta", "wizardwars", MOD_WW);
		m_Mods.AddMod("wizwars", "hl", MOD_WW);
		m_Mods.AddMod("wizardwars", "wizardwars", MOD_WW);
		m_Mods.AddMod("si", "si", MOD_SI);
		m_Mods.AddMod("frontline", "frontline", MOD_FLF);
		m_Mods.AddMod("arena", "hl", MOD_GEARBOX);
		m_Mods.AddMod("hlc", "foundation", MOD_HL_DM);
		m_Mods.AddMod("action", "ahl", MOD_AHL);

#else
		m_Mods.AddMod("ios", "ios", MOD_IOS);
		m_Mods.AddMod("ns", "ns", MOD_NS);
		m_Mods.AddMod("nsp", "ns", MOD_NS);
		m_Mods.AddMod("ts", "ts", MOD_TS);
		m_Mods.AddMod("BumperCars", "hl", MOD_BUMPERCARS);
		m_Mods.AddMod("dmc", "dmc", MOD_DMC);
		m_Mods.AddMod("rc2", "rc2", MOD_RC2);
		m_Mods.AddMod("RockCrowbar", "rc", MOD_RC);
		m_Mods.AddMod("valve", "hl", MOD_HL_DM);
		m_Mods.AddMod("rcreforged", "hl", MOD_HL_DM);
		m_Mods.AddMod("hlrally", "hlr", MOD_HL_RALLY);
		m_Mods.AddMod("rspecies", "hl", MOD_RS);
		m_Mods.AddMod("gearbox", "opfor", MOD_GEARBOX);
		m_Mods.AddMod("wizardwars_beta", "wizardwars", MOD_WW);
		m_Mods.AddMod("wizwars", "mp", MOD_WW);
		m_Mods.AddMod("wizardwars", "wizardwars", MOD_WW);
		m_Mods.AddMod("si", "si", MOD_SI);
		m_Mods.AddMod("frontline", "front", MOD_FLF);
		m_Mods.AddMod("arena", "hl", MOD_GEARBOX);
		m_Mods.AddMod("hlc", "foundation", MOD_HL_DM);
		m_Mods.AddMod("action", "ahl", MOD_AHL);

#endif
		m_Mods.AddMod("bg", "bg", MOD_BG);

	}

	void setDefaults()
	{
		m_bGotTsObjectives = false;
		m_pMessageEntity = nullptr;
		m_pDebugMessage = nullptr;
		m_fWallStickTol = BOT_WAYPOINT_TOUCH_DIST;

		m_iLanguage = BOT_LANG_ENGLISH;
		m_bIsNS = false;

		m_bCombatMap = false;
		m_pMarineStart = nullptr;
		m_fBotStuckSpeed = 7.0f;
		m_iMaxVisUpdateRevs = 200;
		m_fReadConfigTime = 0.0f;
		m_bAutoPathWaypoint = true;
		m_bWaypointsHavePaths = false;
		m_fUpdateVisTime = 0.0f;
		m_iDebugLevels = 0;
		m_iBotMsgIndex = -1;
		m_iCurrentMessageState = 0;
		m_iCurrentMessageState2 = 0;

		m_bGameRules = false;

		m_bIsFakeClientCommand = false;
		m_fTurnSpeed = 15.0f;

		m_CurrentMessage = nullptr;

		m_fAutoBuildTime = 0.0f;
		m_bAutoBuilt = false;

		m_bNetMessageStarted = false;

		m_CurrentHandledCvar = nullptr;

		m_pListenServerEdict = nullptr;

		m_iBotChatPercent = DEFAULT_BOT_CHAT_PERCENT;
		m_iBotChatReplyPercent = 33;



		m_fMapInitTime = 0.0f;
		m_fBotRejoinTime = 5.0f;

		m_fUpdateLadderTime = -1.0f;

		m_szModFolder = nullptr;

		m_iConfigSettings = BOT_CONFIG_TOOLTIPS | BOT_CONFIG_BLINKING;

		m_fGorgeAmount = 0.4f;

		m_fAutoWaypointCheckTime = 0.5f;

		m_uaBotModels.Init();

		m_sModelIndexFireball = 0;


		m_pCommander.Set(nullptr);

		m_fBotAimUpdate = 1.0f;
		m_fBotAimFactor = 1.0f;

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

		m_iMinBots = -1;
		m_iMaxBots = -1;

		m_iMaxPathRevs = 200;

		m_bTeamPlay = false;

		m_ThingsToBuild = nullptr;

		m_currCapPoint = nullptr;
		m_currFlag = nullptr;

		prevBackPackInvalid = false;
		prevCapturePointInvalid = false;
		prevFlagInvalid = false;

		m_fHiveImportance = 1.0f;
		m_fResTowerImportance = 0.7f;
		m_fHealingImportance = 0.75f;
		m_fStructureBuildingImportance = 0.4f;
		m_fRefillStructureImportance = 0.5f;
	}

	void LoadBotModels();

	CBotGlobals()
	{
		Init();
		m_bIsNS = false;
		m_sModelIndexFireball = 0;
		m_bWaypointsHavePaths = false;
		m_iConfigSettings = 0;
		m_bAutoPathWaypoint = false;

		m_bTeamPlay = false;
		m_fNextJoinTeam = 0.0f;
		m_fAutoWaypointCheckTime = 0.5f;
		m_fAutoBuildTime = 0.0f;
		m_bAutoBuilt = false;
		m_bHasDefTech = false;
		m_bHasSensTech = false;
		m_bHasMovTech = false;
		m_fWallStickTol = 0.0f;

		m_bNetMessageStarted = false;
		m_iMinBots = -1;
		m_iMaxBots = -1;
		m_bWelcomeMsg = true;

		m_iMaxVisUpdateRevs = 200;
		m_fHiveImportance = 1.0f;
		m_fResTowerImportance = 0.7f;
		m_fHealingImportance = 0.75f;
		m_fStructureBuildingImportance = 0.4f;
		m_fRefillStructureImportance = 0.5f;
		m_fBotStuckSpeed = 7.0f;
		m_fUpdateLadderTime = -1.0f;
		m_fUpdateVisTime = 0.0f;
		m_szModFolder = nullptr;
		m_iDebugLevels = 0;

		m_pMarineStart = nullptr;
		m_fReadConfigTime = 0.0f;
		m_iBotChatPercent = 0;
		m_iBotChatReplyPercent = 33;
		m_iBotMsgIndex = -1;
		m_iCurrentMessageState = 0;
		m_iCurrentMessageState2 = 0;
		m_iMaxPathRevs = 200;

		m_pMessageEntity = nullptr;
		m_ThingsToBuild = nullptr;
		m_CurrentMessage = nullptr;
		m_pDebugMessage = nullptr;
		m_CurrentHandledCvar = nullptr;

		m_bIsFakeClientCommand = false;
		m_iFakeArgCount = 0;
		m_iForceTeam = 0;
		m_fGorgeAmount = 0.4f;
		m_pListenServerEdict = nullptr;
		m_iWaypointTexture = 0;

		m_bGameRules = false;
		m_fClientUpdateTime = 0.0f;
		m_bBotCanRejoin = false;
		m_fMapInitTime = 0.0f;
		m_fBotRejoinTime = 5.0f;
		m_iNumBots = 0;

		m_bCanUpgradeDef = false;
		m_bCanUpgradeSens = false;
		m_bCanUpgradeMov = false;

		m_iCurrentMod = 0;
		m_fTurnSpeed = 15.0f;
		m_bCombatMap = false;

		prevBackPackInvalid = false;
		prevCapturePointInvalid = false;
		prevFlagInvalid = false;
		m_currCapPoint = nullptr;
		m_currFlag = nullptr;
	}

	void SayToolTip(edict_t* pEntity, eToolTip tooltip) const
	{
		UTIL_BotToolTip(pEntity, m_iLanguage, tooltip);
	}

	bool IsMod(const int iMod) const
	{
		return m_iCurrentMod == iMod;
	}

	void SetupBotChat();

	const char* GetModInfo();

	bool IsDebugLevelOn(const int iDebugLevel) const
	{
		return (m_iDebugLevels & iDebugLevel) > 0;
	}

	void KeyValue(edict_t* pentKeyvalue, const KeyValueData* pkvd);























	CBotSquads m_Squads;

	short m_sModelIndexFireball;

	bool m_bWaypointsHavePaths;

	float m_fBotAimUpdate;
	float m_fBotAimFactor;

	CBotMenu m_Menus[BOT_MENU_MAX_ITEMS];

	int m_iConfigSettings;

	bool m_bAutoPathWaypoint;

	bool m_bTeamPlay;

	float m_fNextJoinTeam;

	float m_fAutoWaypointCheckTime;

	dataUnconstArray<char*> m_uaBotModels;

	float m_fAutoBuildTime;
	bool m_bAutoBuilt;

	CStructures m_HiveMind;
	CStructure m_CommConsole;

	bool m_bHasDefTech;
	bool m_bHasSensTech;
	bool m_bHasMovTech;

	float m_fWallStickTol;

	int m_iJoiningClients[MAX_PLAYERS];

	int m_iTeamScores[MAX_TEAMS];

	bool m_bNetMessageStarted;

	short m_iMinBots;
	short m_iMaxBots;

	bool m_bWelcomeMsg;

	eLanguage m_iLanguage;

	int m_iMaxVisUpdateRevs;

	float m_fHiveImportance;
	float m_fResTowerImportance;
	float m_fHealingImportance;
	float m_fStructureBuildingImportance;
	float m_fRefillStructureImportance;

	float m_fBotStuckSpeed;
	float m_fUpdateLadderTime;
	float m_fUpdateVisTime;

	CModInfos m_Mods;

	char* m_szModFolder;

	int m_iDebugLevels;
	bool m_bGotTsObjectives;
	bool m_bIsNs3final;

	hive_info_t m_Hives[BOT_MAX_HIVES];
	CBotNSTechs m_TeamTechs[MAX_TEAMS];
	edict_t* m_pMarineStart;

	float m_fReadConfigTime;

	short m_iBotChatPercent;
	short m_iBotChatReplyPercent;

	short m_iBotMsgIndex;
	short m_iCurrentMessageState;
	short m_iCurrentMessageState2;

	int m_iMaxPathRevs;


	edict_t* m_pMessageEntity;
	CBotNetMessages m_NetEntityMessages;
	CBotNetMessages m_NetAllMessages;
	CAllowedPlayers m_BotUsers;

	CThingsToBuild* m_ThingsToBuild;

	CBotNetMessage* m_CurrentMessage;
	CBotNetMessage* m_pDebugMessage;

	SBotChatMessages m_BotChat;

	CWeapons m_Weapons;
	CWeaponPresets m_WeaponPresets;


	CBotCvar* m_CurrentHandledCvar;
	CBotCvarList m_BotCvars;

	CMasterEntities m_Masters;

	bool m_bIsFakeClientCommand;
	short m_iFakeArgCount;

	int m_iForceTeam;

	float m_fGorgeAmount;

	CBotCam m_BotCam;

	edict_t* m_pListenServerEdict;


	CStoredStrings m_Strings;


	CBot m_Bots[MAX_PLAYERS];

	CClients m_Clients;

	int m_iWaypointTexture;

	bool m_bGameRules;


	float m_fClientUpdateTime;
	bool m_bBotCanRejoin;

	float m_fMapInitTime;
	float m_fBotRejoinTime;

	short m_iNumBots;

	bool m_bCanUpgradeDef;
	bool m_bCanUpgradeSens;
	bool m_bCanUpgradeMov;

	TraceResult m_tr;

	short m_iCurrentMod;

	CGA m_TSWeaponChoices;
	CGA m_pCombatGA[2];

	CGA m_enemyCostGAsForTeam[MAX_TEAMS];




	void setMapType(eMapType theMapType)
	{
		m_MapType = theMapType;
	}

	int getMapType() const
	{
		return m_MapType;
	}

	bool isMapType(eMapType theMapType) const
	{
		return theMapType == m_MapType;
	}






































	void buildFileName(const char* in_filename, char* out_filename, const size_t out_filename_size)
	{
		snprintf(out_filename, out_filename_size, "%s%s", m_szBotFolder, in_filename);
	}

	const char* botFolder() const
	{
		return m_szBotFolder;
	}

	float m_fTurnSpeed;
private:

	char m_szBotFolder[256];

	void GameInit();

	bool m_bCombatMap;
	MyEHandle m_pCommander;

	eMapType m_MapType;

	int max_team_players[MAX_TEAMS];
	int team_class_limits[MAX_TEAMS];
	int team_allies[MAX_TEAMS];

	bool prevBackPackInvalid;
	bool prevCapturePointInvalid;
	bool prevFlagInvalid;


	CTFCCapturePoints m_CapPoints;
	CTFCGoal* m_currCapPoint;

	CTFCFlags m_Flags;
	CTFCGoal* m_currFlag;

	dataUnconstArray<int> m_iValidGoals[MAX_TEAMS];

};

















const char* GetArg(const char* command, unsigned arg_number);
void FakeClientCommand(edict_t* pFakeClient, const char* fmt, ...);


void BotFunc_InitProfile(bot_profile_t* bpBotProfile);
void BotFunc_ReadProfile(std::FILE* fp, bot_profile_t* bpBotProfile);
void BotFunc_WriteProfile(std::FILE* fp, const bot_profile_t* bpBotProfile);
CBot* UTIL_GetBotPointer(const edict_t* pEdict);

bool BotFunc_EntityIsMoving(const entvars_t* pev);
edict_t* BotFunc_FindNearestButton(const Vector& vOrigin, const entvars_t* pDoor, Vector* vFoundOrigin = nullptr);


void BotTurnAtWall(const CBot* pBot, const TraceResult* tr);
bool BotCantMoveForward(const CBot* pBot, TraceResult* tr);
bool BotCanJumpUp(const CBot* pBot);
bool BotCanDuckUnder(const CBot* pBot);
bool BotCheckWallOnLeft(CBot* pBot);
bool BotCheckWallOnRight(CBot* pBot);
const char* BotFunc_GetRandomPlayerName(CBot* pBot, int iState);


void GameDLLInit();
int DispatchSpawn(edict_t* pent);
void DispatchThink(edict_t* pent);
void DispatchUse(edict_t* pentUsed, edict_t* pentOther);
void DispatchTouch(edict_t* pentTouched, edict_t* pentOther);
void DispatchBlocked(edict_t* pentBlocked, edict_t* pentOther);
void DispatchKeyValue(edict_t* pentKeyvalue, KeyValueData* pkvd);
void DispatchSave(edict_t* pent, SAVERESTOREDATA* pSaveData);
int DispatchRestore(edict_t* pent, SAVERESTOREDATA* pSaveData, int globalEntity);
void DispatchObjectCollsionBox(edict_t* pent);
void SaveWriteFields(SAVERESTOREDATA* pSaveData, const char* pname, void* pBaseData, TYPEDESCRIPTION* pFields, int fieldCount);
void SaveReadFields(SAVERESTOREDATA* pSaveData, const char* pname, void* pBaseData, TYPEDESCRIPTION* pFields, int fieldCount);
void SaveGlobalState(SAVERESTOREDATA* pSaveData);
void RestoreGlobalState(SAVERESTOREDATA* pSaveData);
void ResetGlobalState();
int ClientConnect(edict_t* pEntity, const char* pszName, const char* pszAddress, char szRejectReason[128]);
void ClientDisconnect(edict_t* pEntity);
void ClientKill(edict_t* pEntity);
void ClientPutInServer(edict_t* pEntity);
void ClientCommand(edict_t* pEntity);
void ClientUserInfoChanged(edict_t* pEntity, char* infobuffer);
void ServerActivate(edict_t* pEdictList, int edictCount, int clientMax);
void ServerDeactivate();
void PlayerPreThink(edict_t* pEntity);
void PlayerPostThink(edict_t* pEntity);
void StartFrame();
void ParmsNewLevel();
void ParmsChangeLevel();
const char* GetGameDescription();
void PlayerCustomization(edict_t* pEntity, customization_t* pCust);
void SpectatorConnect(edict_t* pEntity);
void SpectatorDisconnect(edict_t* pEntity);
void SpectatorThink(edict_t* pEntity);
void Sys_Error(const char* error_string);
void PM_Move(playermove_s* ppmove, int server);
void PM_Init(playermove_s* ppmove);
char PM_FindTextureType(char* name);
void SetupVisibility(edict_t* pViewEntity, edict_t* pClient, unsigned char** pvs, unsigned char** pas);
void UpdateClientData(const edict_s* ent, int sendweapons, clientdata_s* cd);
int AddToFullPack(entity_state_s* state, int e, edict_t* ent, edict_t* host, int hostflags, int player, unsigned char* pSet);
void CreateBaseline(int player, int eindex, entity_state_s* baseline, edict_s* entity, int playermodelindex, vec3_t player_mins, vec3_t player_maxs);
void RegisterEncoders();
int GetWeaponData(edict_s* player, weapon_data_s* info);
void CmdStart(const edict_t* player, const usercmd_s* cmd, unsigned random_seed);
void CmdEnd(const edict_t* player);
int ConnectionlessPacket(const netadr_s* net_from, const char* args, char* response_buffer, int* response_buffer_size);
int GetHullBounds(int hullnumber, float* mins, float* maxs);
void CreateInstancedBaselines();
int InconsistentFile(const edict_t* player, const char* filename, char* disconnect_message);
int AllowLagCompensation();
void RCBot_ServerCommand();
int GetModId();
float UTIL_GetAvoidAngle(const edict_t* pEdict, const Vector& origin);
void ReadBotUsersConfig();
void BotFunc_MakeSquad(CClient* pClient);
void AssertMessage(bool bAssert, char* fmt, ...);
int UTIL_GetBuildWaypoint(const Vector& vSpawn, dataStack<int>* iFailedGoals = nullptr);
int BotFunc_GetStructureForGorgeBuild(const entvars_t* pGorge, entvars_t* pEntitypev);
void BotFunc_KickBotFromTeam(int iTeam);
bool BotFunc_BreakableIsEnemy(const edict_t* pBreakable, const edict_t* pEdict);
int BotNavigate_AStarAlgo(CBot* pBot, int iFrom, int iTo, bool bContinue);
int BotNavigate_FindNextWaypoint(CBot* pBot);
bool BotNavigate_UpdateWaypoint(CBot* pBot);
PATH* BotNavigate_FindPathFromTo(int iFrom, int iTo, int iTeam);

bool UTIL_makeTSweapon(edict_t* pOwner, TSWeapon weaponid);
#endif
