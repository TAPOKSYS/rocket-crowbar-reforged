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
 /***
 *
 *  Copyright (c) 1999, Valve LLC. All rights reserved.
 *
 *  This product contains software technology licensed from Id
 *  Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *  All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/


#include <algorithm>

#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#include "engine.h"
#else
#include "h_export_meta.h"
#include "dllapi.h"
#include "meta_api.h"
#endif
#include "cbase.h"
#include "bot_const.h"
#include "bot.h"

#include "waypoint.h"

extern CBotGlobals gBotGlobals;
extern enginefuncs_t g_engfuncs;
extern CWaypointLocations WaypointLocations;


bool UTIL_TankUsed(const edict_t* pTank)
{
	return pTank->v.netname && *STRING(pTank->v.netname);
}

bool UTIL_EntityHasClassname(const edict_t* pEntity, const char* classname)
{
	return std::strcmp(STRING(pEntity->v.classname), classname) == 0;
}

bool IsCarryEnt(const edict_t* pEntity)
{
	return std::strncmp(STRING(pEntity->v.classname), "carry_", 6) == 0;
}

bool UTIL_IsGrenadeRocket(const edict_t* pEntity)
{
	const char* szClassname = STRING(pEntity->v.classname);

	return std::strstr(szClassname, "grenade") != nullptr || std::strstr(szClassname, "rpg_rocket") != nullptr;
}
void UTIL_BotScreenShake(const Vector& center, const float amplitude, const float frequency, const float duration, const float radius)
{
	ScreenShake	shake;

	shake.duration = FixedUnsigned16(duration, 1 << 12);
	shake.frequency = FixedUnsigned16(frequency, 1 << 8);

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (!pPlayer)
			continue;

		float localAmplitude = 0.0f;

		if (radius <= 0)
			localAmplitude = amplitude;
		else
		{
			Vector delta = center - pPlayer->v.origin;
			const float distance = delta.Length();

			if (distance < radius)
				localAmplitude = amplitude;
		}

		if (localAmplitude)
		{
			if (const int iMsg = GetMessageID("ScreenShake"))
			{
				shake.amplitude = FixedUnsigned16(localAmplitude, 1 << 12);

				MESSAGE_BEGIN(MSG_ONE_UNRELIABLE, iMsg, nullptr, pPlayer);

				WRITE_SHORT(shake.amplitude);
				WRITE_SHORT(shake.duration);
				WRITE_SHORT(shake.frequency);

				MESSAGE_END();
			}
		}
	}
}



























Vector UTIL_GetGroundVector(edict_t* pEdict)
{
	const Vector vOrigin = EntityOrigin(pEdict);
	TraceResult tr;

	UTIL_TraceLine(vOrigin, vOrigin - Vector(0, 0, 4096.0f), ignore_monsters, dont_ignore_glass, pEdict, &tr);

	return tr.vecEndPos;
}

bool UTIL_EntityIsHive(const edict_t* pEdict)
{
	return pEdict->v.iuser3 == AVH_USER3_HIVE;
}




































































































float UTIL_GetPlayerEnergy(const entvars_t* pev)
{
	return pev->fuser3 / 10;
}

int NS_GetPlayerLevel(int exp)
{
	exp /= 100;

	if (exp >= 2700)
		return 10;
	if (exp >= 2200)
		return 9;
	if (exp >= 1750)
		return 8;
	if (exp >= 1350)
		return 7;
	if (exp >= 1000)
		return 6;
	if (exp >= 700)
		return 5;
	if (exp >= 450)
		return 4;
	if (exp >= 250)
		return 3;
	if (exp >= 100)
		return 2;

	return 1;
}
























int RoundToNearestInteger(const float fVal)
{
	const int loVal = static_cast<int>(fVal);
	return (fVal - loVal >= 0.5f) ? loVal + 1 : loVal;
}

int Ceiling(const float fVal)
{
	const int loVal = static_cast<int>(fVal);
	return (fVal == static_cast<float>(loVal)) ? loVal : loVal + 1;
}

Vector UTIL_VecToAngles(const Vector& vec)
{
	float rgflVecOut[3];
	VEC_TO_ANGLES(vec, rgflVecOut);
	return { rgflVecOut };
}

void UTIL_TraceLine(const Vector& vecStart, const Vector& vecEnd, IGNORE_MONSTERS igmon, IGNORE_GLASS ignoreGlass, edict_t* pentIgnore, TraceResult* ptr)
{
	TRACE_LINE(vecStart, vecEnd, (igmon == ignore_monsters ? 1 : 0) | (ignoreGlass ? 0x100 : 0), pentIgnore, ptr);
}

void UTIL_TraceLine(const Vector& vecStart, const Vector& vecEnd, IGNORE_MONSTERS igmon, edict_t* pentIgnore, TraceResult* ptr)
{
	TRACE_LINE(vecStart, vecEnd, igmon == ignore_monsters ? 1 : 0, pentIgnore, ptr);
}

void UTIL_MakeVectors(const Vector& vecAngles)
{
	MAKE_VECTORS(vecAngles);
}






















void strlow(char* str)
{
	std::transform(str, str + std::strlen(str), str, [](const unsigned char c) { return std::tolower(c); });
}

void strhigh(char* str)
{
	std::transform(str, str + std::strlen(str), str, [](const unsigned char c) { return std::toupper(c); });
}

edict_t* UTIL_FindPlayerByTruncName(const char* name)
{
	const size_t length = std::strlen(name);

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pent = INDEXENT(i);

		if (pent && !pent->free)
		{
			std::array<char, 80> arg_lwr;
			std::array<char, 80> pent_lwr;

			std::strncpy(arg_lwr.data(), name, arg_lwr.size() - 1);
			arg_lwr[arg_lwr.size() - 1] = '\0';

			std::strncpy(pent_lwr.data(), STRING(pent->v.netname), pent_lwr.size() - 1);
			pent_lwr[pent_lwr.size() - 1] = '\0';

			strlow(arg_lwr.data());
			strlow(pent_lwr.data());

			if (std::strncmp(arg_lwr.data(), pent_lwr.data(), length) == 0)
			{
				return pent;
			}
		}
	}

	return nullptr;
}

edict_t* UTIL_FindEntityInSphere(edict_t* pentStart, const Vector& vecCenter, const float flRadius)
{
	edict_t* pentEntity = FIND_ENTITY_IN_SPHERE(pentStart, vecCenter, flRadius);
	return FNullEnt(pentEntity) ? nullptr : pentEntity;
}



































edict_t* UTIL_FindEntityByString(edict_t* pentStart, const char* szKeyword, const char* szValue)
{
	edict_t* pentEntity = FIND_ENTITY_BY_STRING(pentStart, szKeyword, szValue);

	if (!FNullEnt(pentEntity))
	{
		if (pentEntity == pentStart)
			return nullptr;

		return pentEntity;
	}

	return nullptr;
}

edict_t* UTIL_FindEntityByTarget(edict_t* pentStart, const char* szName)
{
	return UTIL_FindEntityByString(pentStart, "target", szName);
}

edict_t* UTIL_FindEntityByTargetname(edict_t* pentStart, const char* szName)
{
	return UTIL_FindEntityByString(pentStart, "targetname", szName);
}

edict_t* UTIL_FindEntityByClassname(edict_t* pentStart, const char* szName)
{
	return UTIL_FindEntityByString(pentStart, "classname", szName);
}

int UTIL_PointContents(const Vector& vec)
{
	return POINT_CONTENTS(vec);
}

void UTIL_SetSize(const entvars_t* pev, const Vector& vecMin, const Vector& vecMax)
{
	SET_SIZE(ENT(pev), vecMin, vecMax);
}

void UTIL_SetOrigin(const entvars_t* pev, const Vector& vecOrigin)
{
	SET_ORIGIN(ENT(pev), vecOrigin);
}

void ClientPrint(edict_t* pEntity, const int msg_dest, const char* msg_name)
{
	const char* szMsg = { "TextMsg" };

	if (gBotGlobals.m_bNetMessageStarted)
	{
		return;
	}

	const int msg_id = GetMessageID(szMsg);

	if (msg_id > 0)
	{
		g_engfuncs.pfnMessageBegin(MSG_ONE, msg_id, nullptr, pEntity);

		g_engfuncs.pfnWriteByte(msg_dest);
		g_engfuncs.pfnWriteString(msg_name);
		g_engfuncs.pfnMessageEnd();
	}
}

void UTIL_SayText(const char* pText, edict_t* pEdict)
{
	const char* szMsg = { "SayText" };

	const int msg_id = GetMessageID(szMsg);

	if (msg_id > 0)
	{
		g_engfuncs.pfnMessageBegin(MSG_ONE, msg_id, nullptr, pEdict);
		g_engfuncs.pfnWriteByte(ENTINDEX(pEdict));
		g_engfuncs.pfnWriteString(pText);
		g_engfuncs.pfnMessageEnd();
	}
}

int GetMessageID(const char* szMsg)
{
	int msg_id = -1;

#ifndef RCBOT_META_BUILD
	CBotNetMessage* msg = nullptr;
	msg = gBotGlobals.m_NetEntityMessages.GetMessage(0, szMsg);
	if (msg)
		msg_id = msg->MessageNum();
#else
	extern plugin_info_t Plugin_info;

	msg_id = GET_USER_MSG_ID(&Plugin_info, szMsg, nullptr);
#endif

	return msg_id;
}

float UTIL_AnglesBetweenEdictOrigin(const edict_t* pEdict, const Vector& origin)
{
	const Vector v_enemy = origin - pEdict->v.origin + pEdict->v.view_ofs;
	const Vector& angles = v_enemy;
	Vector v_viewpoint = pEdict->v.v_angle;

	UTIL_MakeVectors(v_viewpoint);
	v_viewpoint = gpGlobals->v_forward * 8192.0f;



	return UTIL_AngleBetweenVectors(v_viewpoint, angles);
}

edict_t* UTIL_getEntityInFront(edict_t* pEntity)
{
	if (pEntity == nullptr)
		return nullptr;

	Vector v_viewpoint = pEntity->v.v_angle;

	UTIL_MakeVectors(v_viewpoint);
	v_viewpoint = gpGlobals->v_forward * 8192.0f;
	const Vector v_src = pEntity->v.origin + pEntity->v.view_ofs;

	TraceResult tr;

	UTIL_TraceLine(v_src, v_src + v_viewpoint, dont_ignore_monsters, dont_ignore_glass, pEntity, &tr);

	return tr.pHit;
}

float UTIL_AngleBetweenVectors(const Vector& vec1, const Vector& vec2)
{

	const double vec1Dotvec2 = vec1.x * vec2.x + vec1.y * vec2.y + vec1.z * vec2.z;
	const double veclengths = vec1.Length() * vec2.Length();

	return static_cast<float>(std::acos(vec1Dotvec2 / veclengths) * (180.0 / M_PI));
}

float UTIL_YawAngleBetweenOrigin(const entvars_t* pev, const Vector& vOrigin)
{
	float fAngle;
	const Vector vBotAngles = pev->v_angle;

	UTIL_MakeVectors(vBotAngles);

	Vector vAngles = vOrigin - pev->origin;
	vAngles = UTIL_VecToAngles(vAngles);

	fAngle = vBotAngles.y - vAngles.y;

	UTIL_FixFloatAngle(&fAngle);

	return fAngle;
}

Vector UTIL_AngleBetweenOrigin(const entvars_t* pev, const Vector& vOrigin)
{
	Vector vAngle;
	const Vector vBotAngles = pev->v_angle;

	UTIL_MakeVectors(vBotAngles);

	Vector vAngles = vOrigin - (pev->origin + pev->view_ofs);
	vAngles = UTIL_VecToAngles(vAngles);

	vAngle = vBotAngles - vAngles;

	UTIL_FixAngles(&vAngle);

	return vAngle;
}

bool UTIL_IsFacingEntity(const entvars_t* pev, const entvars_t* pevEntity)
{
	UTIL_MakeVectors(pev->v_angle);

	const Vector vSrc = GetGunPosition(ENT(pev));

	const float fDistance = (EntityOrigin(ENT(pevEntity)) - vSrc).Length();

	const Vector vDst = vSrc + gpGlobals->v_forward * fDistance;

	return vDst <= pevEntity->absmax && vDst >= pevEntity->absmin;
}


























float UTIL_GetAvoidAngle(const edict_t* pEdict, const Vector& origin)
{
	Vector v_enemy = origin - pEdict->v.origin;

	Vector v_viewpoint = pEdict->v.v_angle;
	UTIL_MakeVectors(v_viewpoint);
	v_viewpoint = gpGlobals->v_forward * 4096.0f;

	v_viewpoint = UTIL_VecToAngles(v_viewpoint);

	UTIL_FixAngles(&v_viewpoint);

	v_enemy = UTIL_VecToAngles(v_enemy);

	UTIL_FixAngles(&v_enemy);

	float angles = v_viewpoint.y - v_enemy.y;

	if (angles > 180.0f)
		angles -= 360.0f;

	if (angles < -180.0f)
		angles += 360.0f;

	return -angles;
}

edict_t* UTIL_GetPlayerByPlayerId(const int id)
{
	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (!pPlayer || FNullEnt(pPlayer))
			continue;

		if (id == GETPLAYERUSERID(pPlayer))
			return pPlayer;
	}

	return nullptr;
}

void UTIL_HostSay(edict_t* pEntity, const int teamonly, char* message)
{
	char  text[128];
	char* pc;

	for (pc = message; pc != nullptr && *pc != 0; pc++)
	{
		if (isprint(*pc) && !isspace(*pc))
		{
			pc = nullptr;
			break;
		}
	}

	if (pc != nullptr)
		return;

	if (teamonly)
		snprintf(text, sizeof(text), "%c(TEAM) %s: ", 2, STRING(pEntity->v.netname));
	else
		snprintf(text, sizeof(text), "%c%s: ", 2, STRING(pEntity->v.netname));

	if (const size_t j = sizeof text - 2 - std::strlen(text);
		std::strlen(message) > j)
		message[j] = 0;

	std::strcat(text, message);
	std::strcat(text, "\n");


	const char* szMsg = { "SayText" };

	const int msg_id = GetMessageID(szMsg);

	if (msg_id == -1)
		return;

	const int sender_team = UTIL_GetTeam(pEntity);

	edict_t* client = nullptr;
	while ((client = UTIL_FindEntityByClassname(client, "player")) != nullptr &&
		!FNullEnt(client))
	{
		if (client == pEntity)
			continue;

		const int player_team = UTIL_GetTeam(client);

		if (teamonly && sender_team != player_team)
			continue;

		g_engfuncs.pfnMessageBegin(MSG_ONE, msg_id, nullptr, client);
		g_engfuncs.pfnWriteByte(ENTINDEX(pEntity));
		g_engfuncs.pfnWriteString(text);
		g_engfuncs.pfnMessageEnd();
	}

	g_engfuncs.pfnMessageBegin(MSG_ONE, msg_id, nullptr, pEntity);
	g_engfuncs.pfnWriteByte(ENTINDEX(pEntity));
	g_engfuncs.pfnWriteString(text);
	g_engfuncs.pfnMessageEnd();

	g_engfuncs.pfnServerPrint(text);
}

int UTIL_GetNumClients(const bool bReport)
{

	int iNum = 0;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		const edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;
		if (pPlayer->free)
			continue;
		if (!pPlayer->v.netname)
			continue;
		if (!*STRING(pPlayer->v.netname))
			continue;
		iNum++;
	}

	if (bReport)
		BotMessage(nullptr, 0, "Num clients = %d", iNum);

	return iNum;
}

#ifdef   DEBUG
edict_t* DBG_EntOfVars(const entvars_t* pev)
{
	if (pev->pContainingEntity != nullptr)
		return pev->pContainingEntity;
	ALERT(at_console, "entvars_t pContainingEntity is NULL, calling into engine");
	edict_t* pent = (*g_engfuncs.pfnFindEntityByVars)((entvars_t*)pev);
	if (pent == nullptr)
		ALERT(at_console, "DAMN!  Even the engine couldn't FindEntityByVars!");
	((entvars_t*)pev)->pContainingEntity = pent;
	return pent;
}
#endif














static int GetTeamFromModelInfo(edict_t* pEntity)
{
	if (!gBotGlobals.m_bTeamPlay)
		return -1;

	char* infobuffer = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);
	if (!infobuffer)
		return -1;

	const char* model = g_engfuncs.pfnInfoKeyValue(infobuffer, const_cast<char*>("model"));
	if (!model || !*model)
		return -1;

	const char* teamlist = CVAR_GET_STRING("mp_teamlist");
	if (!teamlist)
		return -1;

	const char* pos = std::strstr(teamlist, model);
	if (!pos)
		return -1;

	int team = 0;
	for (const char* current = teamlist; current < pos; ++current)
	{
		if (*current == ';')
		{
			team++;
		}
	}

	return team;
}

int UTIL_GetTeam(edict_t* pEntity)
{
	switch (gBotGlobals.m_iCurrentMod)
	{
	case MOD_NS:
		return pEntity->v.team;
	case MOD_TS:
	{
		if (std::strncmp("tm_", STRING(gpGlobals->mapname), 3) == 0)
		{
			char* infobuffer = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);
			char model[64];
			std::strcpy(model, g_engfuncs.pfnInfoKeyValue(infobuffer, const_cast<char*>("model")));

			if (FStrEq(model, "merc"))
				return 0;
			if (FStrEq(model, "seal"))
				return 1;
		}
		return GetTeamFromModelInfo(pEntity);
	}
	case MOD_BG:
		return pEntity->v.team;
	case MOD_GEARBOX:
	{
		if (std::strncmp("op4ctf_", STRING(gpGlobals->mapname), 7) == 0 ||
			std::strncmp("op4cp_", STRING(gpGlobals->mapname), 6) == 0)
		{
			char model_name[32];
			char* infobuffer = GET_INFOKEYBUFFER(pEntity);
			std::strcpy(model_name, INFOKEY_VALUE(infobuffer, const_cast<char*>("model")));

			if (!std::strcmp(model_name, "ctf_barney") || !std::strcmp(model_name, "cl_suit") || !std::strcmp(model_name, "ctf_gina") ||
				!std::strcmp(model_name, "ctf_gordon") || !std::strcmp(model_name, "otis") || !std::strcmp(model_name, "ctf_scientist"))
			{
				return TEAM_BLACK_MESA;
			}
			if (!std::strcmp(model_name, "beret") || !std::strcmp(model_name, "drill") || !std::strcmp(model_name, "grunt") ||
				!std::strcmp(model_name, "recruit") || !std::strcmp(model_name, "shephard") || !std::strcmp(model_name, "tower"))
			{
				return TEAM_OPPOSING_FORCE;
			}
			return 0;
		}
		return GetTeamFromModelInfo(pEntity);
	}



	case MOD_DMC:
	case MOD_HL_DM:
		return GetTeamFromModelInfo(pEntity);
	case MOD_SI:
		return pEntity->v.team;
	case MOD_WW:
		return pEntity->v.team - 1;
	case MOD_FLF:
		return pEntity->v.team - 1;
	default:
		break;
	}
	return -1;
}

void BotFunc_KickBotFromTeam(const int iTeam)
{
	dataUnconstArray<CBot*> theBots;
	CBot* pBot;

	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		pBot = &m_Bot;
		if (pBot->IsUsed())
		{
			if (iTeam == -1 || pBot->pev->team == iTeam)
				theBots.Add(pBot);
		}
	}

	if (!theBots.IsEmpty())
	{
		pBot = theBots.Random();

		if (pBot)
			pBot->m_bKick = true;

		theBots.Clear();
	}

}

void UTIL_GetArgFromString(char** szString, char* szArg)
{
	*szArg = 0;

	while (**szString && **szString == ' ')
		szString = szString + 1;

	while (**szString && **szString != ' ')
	{
		*szArg = **szString;
		szString = szString + 1;
		szArg = szArg + 1;
	}
}

void UTIL_GetArgsFromString(char* szString, char* szArg1, char* szArg2, char* szArg3, char* szArg4)
{
	UTIL_GetArgFromString(&szString, szArg1);
	UTIL_GetArgFromString(&szString, szArg2);
	UTIL_GetArgFromString(&szString, szArg3);
	UTIL_GetArgFromString(&szString, szArg4);
}

int UTIL_GetClass(edict_t* pEntity)
{
	char model_name[32];

	char* infobuffer = (*g_engfuncs.pfnGetInfoKeyBuffer)(pEntity);
	std::strcpy(model_name, g_engfuncs.pfnInfoKeyValue(infobuffer, "model"));

	return 0;
}

int UTIL_GetBotIndex(const edict_t* pEdict)
{

	for (int index = 0; index < MAX_PLAYERS; index++)
	{
		const CBot* pBot = &gBotGlobals.m_Bots[index];

		if (!pBot->IsUsed())
			continue;

		if (pBot->m_pEdict == pEdict)
		{
			return index;
		}
	}
	return -1;
}

int UTIL_MasterTriggered(const string_t sMaster, const CBaseEntity* pActivator)
{
	if (!pActivator)
		return 0;

	edict_t* pent = nullptr;

	while ((pent = (*g_engfuncs.pfnFindEntityByString)(pent, "targetname", STRING(sMaster))) != nullptr)
	{
		if (pent->v.owner == pActivator->edict())
		{
			return 1;
		}
	}

	return 0;
}

CBot* UTIL_GetBotPointer(const edict_t* pEdict)
{

	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (!pBot->IsUsed())
			continue;

		if (pBot->m_pEdict == pEdict)
		{
			return pBot;
		}
	}

	return nullptr;
}

float UTIL_EntityAnglesToVector2D(const entvars_t* pev, const Vector* pOrigin)
{
	UTIL_MakeVectors(pev->v_angle);

	Vector2D vec2LOS = (*pOrigin - pev->origin).Make2D();
	vec2LOS = vec2LOS.Normalize();

	const float flDot = DotProduct(vec2LOS, gpGlobals->v_forward.Make2D());

	return std::acos(flDot) / static_cast<float>(M_PI) * 180.0f;
}

float UTIL_EntityAnglesToVector3D(const entvars_t* pev, const Vector* pOrigin)
{
	UTIL_MakeVectors(pev->v_angle);

	Vector vecLOS = *pOrigin - pev->origin;
	vecLOS = vecLOS.Normalize();

	const float flDot = DotProduct(vecLOS, gpGlobals->v_forward);

	return std::acos(flDot) / static_cast<float>(M_PI) * 180.0f;
}

int UTIL_ClassOnTeam(const int iClass, const int iTeam)
{
	int iPlayers = 0;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		const edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;
		if (FNullEnt(pPlayer))
			continue;
		if (!pPlayer->v.classname || !*STRING(pPlayer->v.classname))
			continue;
		if (pPlayer->v.team == iTeam && pPlayer->v.playerclass == iClass)
			iPlayers++;
	}

	return iPlayers;
}

int UTIL_PlayersOnTeam(const int iTeam)
{
	int iPlayers = 0;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		const edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;
		if (FNullEnt(pPlayer))
			continue;
		if (!pPlayer->v.classname || !*STRING(pPlayer->v.classname))
			continue;
		if (pPlayer->v.team == iTeam)
			iPlayers++;
	}

	return iPlayers;
}

bool UTIL_CanEvolveInto(const int iSpecies)
{
	switch (iSpecies)
	{
	case ALIEN_LIFEFORM_ONE:
	case ALIEN_LIFEFORM_TWO:
		return true;
	case ALIEN_LIFEFORM_THREE:
	case ALIEN_LIFEFORM_FOUR:
	case ALIEN_LIFEFORM_FIVE:
		return UTIL_GetNumHives() > 1;

	default:
		return false;
	}
}

int UTIL_GetNumHives()
{
	edict_t* pHive = nullptr;
	int iNum = 0;

	while ((pHive = UTIL_FindEntityByClassname(pHive, "team_hive")) != nullptr)
	{
		if (pHive->v.fuser1 > 0 && !(pHive->v.iuser4 & MASK_BUILDABLE))
			iNum++;
	}

	return iNum;
}

float UTIL_AngleDiff(const float destAngle, const float srcAngle)
{
	float delta = destAngle - srcAngle;
	if (destAngle > srcAngle)
	{
		if (delta >= 180.0f)
			delta -= 360.0f;
	}
	else
	{
		if (delta <= -180.0f)
			delta += 360.0f;
	}
	return delta;
}

void UTIL_CountBuildingsInRange(const Vector& vOrigin, const float fRange, int* iDefs, int* iOffs, int* iSens, int* iMovs)
{
	edict_t* pEnt = nullptr;

	while ((pEnt = UTIL_FindEntityInSphere(pEnt, vOrigin, fRange)) != nullptr)
	{
		switch (pEnt->v.iuser3)
		{
		case AVH_USER3_OFFENSE_CHAMBER:
			*iOffs = *iOffs - 1;
			break;
		case AVH_USER3_DEFENSE_CHAMBER:
			*iDefs = *iDefs - 1;
			break;
		case AVH_USER3_SENSORY_CHAMBER:
			*iSens = *iSens - 1;
			break;
		case AVH_USER3_MOVEMENT_CHAMBER:
			*iMovs = *iMovs - 1;
			break;
		default:
			break;
		}
	}
}

bool UTIL_FuncResourceIsOccupied(const edict_t* pFuncResource)
{
	edict_t* pResourceTower = nullptr;


	while ((pResourceTower = UTIL_FindEntityByClassname(pResourceTower, "alienresourcetower")) != nullptr)
	{
		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_NOT_NS3_FINAL))
		{
			if (pResourceTower->v.groundentity == pFuncResource)
				return true;
		}
		else
		{
			if (pResourceTower->v.origin.x == pFuncResource->v.origin.x &&
				pResourceTower->v.origin.y == pFuncResource->v.origin.y &&
				std::fabs(pResourceTower->v.origin.x - pFuncResource->v.origin.x) <= 1.0f)
			{
				return true;
			}
		}
	}

	pResourceTower = nullptr;

	while ((pResourceTower = UTIL_FindEntityByClassname(pResourceTower, "resourcetower")) != nullptr)
	{
		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_NOT_NS3_FINAL))
		{
			if (pResourceTower->v.groundentity == pFuncResource)
				return true;
		}
		else
		{
			if (pResourceTower->v.origin.x == pFuncResource->v.origin.x &&
				pResourceTower->v.origin.y == pFuncResource->v.origin.y &&
				std::fabs(pResourceTower->v.origin.x - pFuncResource->v.origin.x) <= 1.0f)
			{
				return true;
			}
		}
	}

	return false;
}

Vector UTIL_LengthFromVector(const Vector& relation, const float length)
{
	return relation / relation.Length() * length;
}

bool UTIL_IsResourceFountainUsed(const edict_t* pFountain)
{
	edict_t* pTower = nullptr;

	while ((pTower = UTIL_FindEntityByClassname(pTower, "resourcetower")) != nullptr)
	{
		if (pTower->v.groundentity == pFountain)
			return true;
	}

	pTower = nullptr;

	while ((pTower = UTIL_FindEntityByClassname(pTower, "alienresourcetower")) != nullptr)
	{
		if (pTower->v.groundentity == pFountain)
			return true;
	}

	return false;
}

edict_t* UTIL_FindRandomUnusedFuncResource(const CBot* pBot)
{
	edict_t* pFuncResource = nullptr;

	dataUnconstArray<edict_t*> theResources;

	Vector vOrigin = pBot->pev->origin;

	while ((pFuncResource = UTIL_FindEntityByClassname(pFuncResource, "func_resource")) != nullptr)
	{
		if (pBot->HasVisitedResourceTower(pFuncResource))
			continue;
		if (UTIL_FuncResourceIsOccupied(pFuncResource))
			continue;

		theResources.Add(pFuncResource);
	}

	if (theResources.IsEmpty())
		return nullptr;

	edict_t* pResource = theResources.Random();

	theResources.Clear();

	return pResource;
}

int UTIL_CountBuiltEntities(const char* classname)
{
	edict_t* pEnt = nullptr;
	int iTotal = 0;

	while ((pEnt = UTIL_FindEntityByClassname(pEnt, classname)) != nullptr)
	{
		if (!EntityIsBuildable(pEnt))
			iTotal++;
	}

	return iTotal;
}

int UTIL_CountEntities(const char* classname)
{
	edict_t* pEnt = nullptr;
	int iTotal = 0;

	while ((pEnt = UTIL_FindEntityByClassname(pEnt, classname)) != nullptr)
	{
		iTotal++;
	}

	return iTotal;
}

int UTIL_CountEntitiesInRange(const char* classname, const Vector& vOrigin, const float fRange)
{
	edict_t* pEnt = nullptr;
	int iTotal = 0;

	while ((pEnt = UTIL_FindEntityByClassname(pEnt, classname)) != nullptr)
	{
		if ((EntityOrigin(pEnt) - vOrigin).Length() <= fRange)
			iTotal++;
	}

	return iTotal;
}

bool UTIL_CanBuildHive(const entvars_t* pev)
{
	return pev->fuser1 == 0.0f;
}

bool UTIL_OnGround(const entvars_t* pev)
{
	return pev->flags & FL_ONGROUND && pev->movetype == MOVETYPE_WALK;
}

edict_t* UTIL_GetRandomUnbuiltHive()
{
	dataUnconstArray<edict_t*> m_Hives;
	edict_t* pEnt = nullptr;

	m_Hives.Init();

	while ((pEnt = UTIL_FindEntityByClassname(pEnt, "team_hive")) != nullptr)
	{
		if (UTIL_CanBuildHive(&pEnt->v))
			m_Hives.Add(pEnt);
	}

	if (m_Hives.IsEmpty())
		return nullptr;

	assert(m_Hives.Size() > 0);

	pEnt = m_Hives.Random();

	m_Hives.Clear();

	return pEnt;
}

int UTIL_GetBuildWaypoint(const Vector& vSpawn, dataStack<int>* iFailedGoals)
{
	dataStack<int> iWaypoints;

	WaypointLocations.FillNearbyWaypoints(vSpawn, &iWaypoints, iFailedGoals);

	dataStack<int> tempStack = iWaypoints;
	dataUnconstArray<int> iCandidates;

	int iWpt;

	while (!tempStack.IsEmpty())
	{
		edict_t* pent = nullptr;
		bool bAdd = true;

		iWpt = tempStack.ChooseFromStack();

		if (UTIL_PointContents(WaypointOrigin(iWpt)) == CONTENTS_WATER)
		{
			bAdd = false;
			break;
		}

		while ((pent = UTIL_FindEntityInSphere(pent, WaypointOrigin(iWpt), 32)) != nullptr)
		{
			if (FStrEq(STRING(pent->v.classname), "func_nobuild"))
			{
				bAdd = false;
				break;
			}
		}

		if (bAdd)
			iCandidates.Add(iWpt);
	}

	if (iCandidates.IsEmpty())
		return -1;

	iWpt = iCandidates.Random();
	iWaypoints._delete();

	iCandidates.Clear();

	return iWpt;
}

int UTIL_SpeciesOnTeam(const int iSpecies, const bool bIgnoreEmbryos)
{
	int iPlayers = 0;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		const edict_t* pPlayer = INDEXENT(i);

		if (FNullEnt(pPlayer))
			continue;

		if (pPlayer->v.iuser3 == iSpecies || (!bIgnoreEmbryos && pPlayer->v.iuser3 == AVH_USER3_ALIEN_EMBRYO))
		{
			iPlayers++;
		}
	}
	return iPlayers;
}





























bool BotFunc_FInViewCone(const Vector* pOrigin, const edict_t* pEdict)
{
	UTIL_MakeVectors(pEdict->v.angles);

	Vector2D vec2LOS = (*pOrigin - pEdict->v.origin).Make2D();
	vec2LOS = vec2LOS.Normalize();

	const float flDot = DotProduct(vec2LOS, gpGlobals->v_forward.Make2D());

	return flDot > 0.50f;
}

bool BotFunc_FVisible(const Vector& vecOrigin, edict_t* pEdict)
{
	TraceResult tr;

	const Vector vecLookerOrigin = pEdict->v.origin + pEdict->v.view_ofs;

	const int bInWater = UTIL_PointContents(vecOrigin) == CONTENTS_WATER;
	const int bLookerInWater = UTIL_PointContents(vecLookerOrigin) == CONTENTS_WATER;

	if (bInWater != bLookerInWater)
		return false;

	UTIL_TraceLine(vecLookerOrigin, vecOrigin, ignore_monsters, ignore_glass, pEdict, &tr);

	if (tr.flFraction != 1.0f)
	{
		return false;
	}
	else
	{
		return true;
	}
}

Vector GetGunPosition(const edict_t* pEdict)
{
	return pEdict->v.origin + pEdict->v.view_ofs;
}

void UTIL_SelectItem(edict_t* pEdict, char* item_name)
{
}


void ExplosionCreate(const Vector& center, const Vector& angles, edict_t* pOwner, const float magnitude, const bool doDamage)
{










































	{
		int byteMag = static_cast<int>(magnitude);

		byteMag = std::min(byteMag, 255);

		MESSAGE_BEGIN(MSG_PAS, SVC_TEMPENTITY, center);
		WRITE_BYTE(TE_EXPLOSION);
		WRITE_COORD(center.x);
		WRITE_COORD(center.y);
		WRITE_COORD(center.z);
		WRITE_SHORT(gBotGlobals.m_sModelIndexFireball);
		WRITE_BYTE(static_cast<BYTE>(byteMag));
		WRITE_BYTE(15);
		WRITE_BYTE(TE_EXPLFLAG_NONE);
		MESSAGE_END();

		float mag = magnitude * 4;

		if (doDamage)
		{
			RadiusDamage(center, &pOwner->v, &pOwner->v, magnitude, magnitude / 2, 0, 1 << 6);
		}
	}
}

void RadiusDamage(Vector vecSrc, entvars_t* pevInflictor, entvars_t* pevAttacker, const float flDamage,
                  const float flRadius, const int iClassIgnore, const int bitsDamageType)
{
	edict_t* pEdict = nullptr;

	TraceResult	tr;
	float falloff;

	if (flRadius)
		falloff = flDamage / flRadius;
	else
		falloff = 1.0f;

	const int bInWater = UTIL_PointContents(vecSrc) == CONTENTS_WATER;

	vecSrc.z += 1;

	if (!pevAttacker)
		pevAttacker = pevInflictor;

	while ((pEdict = UTIL_FindEntityInSphere(pEdict, vecSrc, flRadius)) != nullptr)
	{
		CBaseEntity* pEntity = static_cast<CBaseEntity*>(GET_PRIVATE(pEdict));

		if (pEntity && pEntity->pev && pEntity->edict() && !pEntity->edict()->free)
		{
			if (pEntity->pev->takedamage != DAMAGE_NO)
			{
				if (iClassIgnore != CLASS_NONE && pEntity->Classify() == iClassIgnore)
				{
					continue;
				}

				if (bInWater && pEntity->pev->waterlevel == 0)
					continue;
				if (!bInWater && pEntity->pev->waterlevel == 3)
					continue;

				Vector vecSpot = pEntity->BodyTarget(vecSrc);

				UTIL_TraceLine(vecSrc, vecSpot, dont_ignore_monsters, ENT(pevInflictor), &tr);

				if (tr.flFraction == 1.0f || tr.pHit == pEntity->edict())
				{
					if (tr.fStartSolid)
					{
						tr.vecEndPos = vecSrc;
						tr.flFraction = 0.0f;
					}

					float flAdjustedDamage = (vecSrc - tr.vecEndPos).Length() * falloff;
					flAdjustedDamage = flDamage - flAdjustedDamage;

					flAdjustedDamage = std::max<float>(flAdjustedDamage, 0);









					pEntity->TakeDamage(pevInflictor, pevAttacker, flAdjustedDamage, bitsDamageType);

					pEntity->pev->velocity = (pEntity->pev->origin - vecSrc).Normalize() * flAdjustedDamage;
				}
			}
		}
	}
}

CBaseEntity* CreateEnt(char* szName, const Vector& vecOrigin, const Vector& vecAngles, edict_t* pentOwner)
{
	edict_t* pent = CREATE_NAMED_ENTITY(MAKE_STRING(szName));
	if (FNullEnt(pent))
	{
		ALERT(at_console, "NULL Ent in Create!\n");
		return nullptr;
	}

	if (!pent)
		pent = ENT(0);
	CBaseEntity* pEntity = static_cast<CBaseEntity*>(GET_PRIVATE(pent));

	if (!pEntity || !pEntity->pev)
		return nullptr;

	pEntity->pev->owner = pentOwner;
	pEntity->pev->origin = vecOrigin;
	pEntity->pev->angles = vecAngles;
#ifdef RCBOT_META_BUILD
	MDLL_Spawn(pEntity->edict());
#else
	DispatchSpawn(pEntity->edict());
#endif
	return pEntity;
}

Vector EntityOrigin(const edict_t* pEdict)
{

	if (pEdict == nullptr)
		return Vector(0, 0, 0);

	if ( pEdict->v.flags & FL_MONSTER)
		return pEdict->v.origin + pEdict->v.view_ofs / 2;

	return pEdict->v.absmin + pEdict->v.size / 2;

}

Vector AbsOrigin(const edict_t* pEdict)
{
	if (pEdict == nullptr)
		return Vector(0, 0, 0);

	return (pEdict->v.absmin + pEdict->v.absmax) / 2;
}

void UTIL_ShowMenu(edict_t* pEdict, const int slots, const int displaytime, const bool needmore, const char* pText)
{
	const char* szMsg = { "ShowMenu" };

	const int msg_id = GetMessageID(szMsg);

	if (msg_id > 0)
	{
		g_engfuncs.pfnMessageBegin(MSG_ONE, msg_id, nullptr, pEdict);

		g_engfuncs.pfnWriteShort(slots);
		g_engfuncs.pfnWriteChar(displaytime);
		g_engfuncs.pfnWriteByte(needmore);
		g_engfuncs.pfnWriteString(pText);

		g_engfuncs.pfnMessageEnd();
	}
}

bool UTIL_CanStand(const Vector& origin, Vector* v_floor)
{
	TraceResult tr;

	const Vector& v_src = origin;

	UTIL_TraceLine(v_src, v_src - Vector(0, 0, 144), ignore_monsters, ignore_glass, nullptr, &tr);

	*v_floor = tr.vecEndPos;
	float len = v_src.z - tr.vecEndPos.z;

	UTIL_TraceLine(v_src, v_src + Vector(0, 0, 144), ignore_monsters, ignore_glass, nullptr, &tr);

	len += tr.vecEndPos.z - v_src.z;

	return len > 72;
}

bool UTIL_makeTSweapon(edict_t* pOwner, const TSWeapon weaponid)
{
	if (weaponid == static_cast<TSWeapon>(0))
		return false;

	edict_t* pWeapon = CREATE_NAMED_ENTITY(MAKE_STRING("ts_groundweapon"));

	if (pWeapon == nullptr || FNullEnt(pWeapon))
		return false;

	const char* keyname = "tsweaponid";
	char keyvalue[8];

	KeyValueData key;

	snprintf(keyvalue, sizeof(keyvalue), "%d", weaponid);

	key.szClassName = "ts_groundweapon";
	key.szKeyName = keyname;
	key.szValue = keyvalue;
	key.fHandled = 0;

#ifndef RCBOT_META_BUILD
	DispatchKeyValue(pWeapon, &key);
#else
	MDLL_KeyValue(pWeapon, &key);
#endif

	key.szKeyName = "wextraclip";
	key.szValue = "200";
	key.fHandled = 0;

#ifndef RCBOT_META_BUILD
	DispatchKeyValue(pWeapon, &key);
#else
	MDLL_KeyValue(pWeapon, &key);
#endif

	key.szKeyName = "wduration";
	key.szValue = "-1";
	key.fHandled = 0;

#ifndef RCBOT_META_BUILD
	DispatchKeyValue(pWeapon, &key);
#else
	MDLL_KeyValue(pWeapon, &key);
#endif

	key.szKeyName = "spawnflags";
	key.szValue = "1073741824";
	key.fHandled = 0;

#ifndef RCBOT_META_BUILD
	DispatchKeyValue(pWeapon, &key);
#else
	MDLL_KeyValue(pWeapon, &key);
#endif

	pWeapon->v.spawnflags = 1 << 30;

#ifndef RCBOT_META_BUILD
	DispatchSpawn(pWeapon);
#else
	MDLL_Spawn(pWeapon);
#endif

	UTIL_SetOrigin(&pWeapon->v, pOwner->v.origin);

#ifndef RCBOT_META_BUILD
	DispatchUse(pWeapon, pOwner);
#else
	MDLL_Use(pWeapon, pOwner);
#endif

	pWeapon->v.flags |= FL_KILLME;

	return true;
}

void UTIL_BuildFileName(char* filename, const char* arg1, const char* arg2)
{
	std::strcpy(filename, gBotGlobals.botFolder());
#ifndef __linux__
	std::strcat(filename, "\\");
#else
	std::strcat(filename, "/");
#endif

	if (arg1 && *arg1 && arg2 && *arg2)
	{
		std::strcat(filename, arg1);

#ifndef __linux__
		std::strcat(filename, "\\");
#else
		std::strcat(filename, "/");
#endif

		std::strcat(filename, arg2);
	}
	else if (arg1 && *arg1)
	{
		std::strcat(filename, arg1);
	}
}

edict_t* UTIL_FacingEnt(edict_t* pPlayer, const bool any)
{
	TraceResult tr;
	const entvars_t* pev = &pPlayer->v;

	UTIL_MakeVectors(pev->v_angle);

	const Vector vSrc = pev->origin + pev->view_ofs;
	const Vector vEnd = vSrc + gpGlobals->v_forward * 4096.0f;

	UTIL_TraceLine(vSrc, vEnd, dont_ignore_monsters, dont_ignore_glass, pPlayer, &tr);

	if (tr.pHit)
	{
		if (any || (tr.pHit->v.flags & FL_CLIENT || tr.pHit->v.flags & FL_MONSTER))
			return tr.pHit;
	}

	return nullptr;
}

void UTIL_LogPrintf(const char* fmt, ...)
{
	va_list        argptr;
	static char    string[1024];

	va_start(argptr, fmt);
	vsnprintf(string, sizeof(string), fmt, argptr);
	va_end(argptr);

	ALERT(at_logged, "%s", string);
}

void UTIL_FixAngles(Vector* vAngles)
{
	UTIL_FixFloatAngle(&vAngles->x);
	UTIL_FixFloatAngle(&vAngles->y);
	UTIL_FixFloatAngle(&vAngles->z);
}

void UTIL_FixFloatAngle(float* fAngle)
{

	short iLoops = 0;

	if (*fAngle < -180)
	{
		while (iLoops < 4 && *fAngle < -180)
		{
			*fAngle += 360.0f;
			iLoops++;
		}
	}
	else if (*fAngle > 180)
	{
		while (iLoops < 4 && *fAngle > 180)
		{
			*fAngle -= 360.0f;
			iLoops++;
		}
	}

	if (iLoops >= 4)
		*fAngle = 0;
}

void UTIL_PlaySoundToAll(const char* szSound)
{
	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pEdict = INDEXENT(i);

		if (FNullEnt(pEdict))
			continue;
		if (!*STRING(pEdict->v.netname))
			continue;

		UTIL_PlaySound(pEdict, szSound);
	}
}

void UTIL_PlaySound(edict_t* pPlayer, const char* szSound)
{
	char szCommand[128];

	if (pPlayer->v.flags & FL_FAKECLIENT)
		return;

	snprintf(szCommand, sizeof(szCommand), "play %s\n", szSound);

	CLIENT_COMMAND(pPlayer, szCommand);
}

float UTIL_EntityDistance(const entvars_t* pev, const Vector& vOrigin)
{
	return (pev->origin - vOrigin).Length();
}

float UTIL_EntityDistance2D(const entvars_t* pev, const Vector& vOrigin)
{
	return (pev->origin - vOrigin).Length2D();
}

float UTIL_GetBestPushableDistance(const edict_t* pPushable)
{
	return (pPushable->v.size.x + pPushable->v.size.y) / 3;
}

Vector UTIL_GetDesiredPushableVector(const Vector& vOrigin, const edict_t* pPushable)
{
	const Vector vPushable = EntityOrigin(pPushable);

	return vPushable - (vOrigin - vPushable).Normalize() * UTIL_GetBestPushableDistance(pPushable);
}

bool UTIL_AcceptablePushableVector(const edict_t* pPushable, const Vector& vOrigin)
{
	return UTIL_EntityDistance2D(&pPushable->v, vOrigin) <= UTIL_GetBestPushableDistance(pPushable);
}

void HudText::SayMessage(const char* message, const Vector& colour1, const Vector& colour2, edict_t* pPlayer)
{
	SetColour1(colour1, 75);
	SetColour2(colour2, 75);

	SayMessage(message, pPlayer);
}

void HudText::SayMessage(const char* message, edict_t* pPlayer)
{
	InitMessage(message);

	if (pPlayer)
		UTIL_BotHudMessage(pPlayer, m_textParms, m_sMessage);
	else
		UTIL_BotHudMessageAll(m_textParms, m_sMessage);
}

void HudText::InitMessage(const char* message)
{
	std::strncpy(m_sMessage, message, HUD_TEXT_LENGTH - 1);

	m_sMessage[HUD_TEXT_LENGTH - 1] = 0;

	const unsigned length = std::strlen(m_sMessage);

	unsigned i = 0;

	while (i < length)
	{
		if (m_sMessage[i] == '|')
			m_sMessage[i] = ' ';

		if (m_sMessage[i] == '^')
			m_sMessage[i] = '\n';

		i++;
	}
}

void HudText::Initialise()
{
	m_textParms.channel = 1;
	m_textParms.x = -1;
	m_textParms.y = -1;
	m_textParms.effect = 2;
	m_textParms.r1 = 140;
	m_textParms.g1 = 140;
	m_textParms.b1 = 140;
	m_textParms.a1 = 255;
	m_textParms.r2 = 255;
	m_textParms.g2 = 255;
	m_textParms.b2 = 255;
	m_textParms.a2 = 200;
	m_textParms.fadeinTime = 0.2f;
	m_textParms.fadeoutTime = 0.5f;
	m_textParms.holdTime = 4;
	m_textParms.fxTime = 0.5f;
}

void UTIL_BotHudMessageAll(const hudtextparms_t& textparms, const char* pMessage)
{
	for (int i = 0; i < MAX_PLAYERS; i++)
	{
		const CClient* pClient = gBotGlobals.m_Clients.GetClientByIndex(i);

		if (pClient && pClient->IsUsed())
		{
			UTIL_BotHudMessage(pClient->GetPlayer(), textparms, pMessage);
		}
	}
}

void UTIL_BotHudMessage(edict_t* pEntity, const hudtextparms_t& textparms, const char* pMessage)
{
	if (!pEntity || !(pEntity->v.flags & FL_CLIENT) || pEntity->v.flags & FL_FAKECLIENT)
		return;

	MESSAGE_BEGIN(MSG_ONE, SVC_TEMPENTITY, nullptr, pEntity);
	WRITE_BYTE(TE_TEXTMESSAGE);
	WRITE_BYTE(textparms.channel & 0xFF);

	WRITE_SHORT(FixedSigned16(textparms.x, 1 << 13));
	WRITE_SHORT(FixedSigned16(textparms.y, 1 << 13));
	WRITE_BYTE(textparms.effect);

	WRITE_BYTE(textparms.r1);
	WRITE_BYTE(textparms.g1);
	WRITE_BYTE(textparms.b1);
	WRITE_BYTE(textparms.a1);

	WRITE_BYTE(textparms.r2);
	WRITE_BYTE(textparms.g2);
	WRITE_BYTE(textparms.b2);
	WRITE_BYTE(textparms.a2);

	WRITE_SHORT(FixedUnsigned16(textparms.fadeinTime, 1 << 8));
	WRITE_SHORT(FixedUnsigned16(textparms.fadeoutTime, 1 << 8));
	WRITE_SHORT(FixedUnsigned16(textparms.holdTime, 1 << 8));

	if (textparms.effect == 2)
		WRITE_SHORT(FixedUnsigned16(textparms.fxTime, 1 << 8));

	if (std::strlen(pMessage) < 512)
	{
		WRITE_STRING(pMessage);
	}
	else
	{
		char tmp[512];
		std::strncpy(tmp, pMessage, 511);
		tmp[511] = 0;
		WRITE_STRING(tmp);
	}
	MESSAGE_END();
}

unsigned short FixedUnsigned16(const float value, const float scale)
{
	int output = static_cast<int>(value * scale);

	output = std::max(output, 0);
	output = std::min(output, 0xFFFF);

	return static_cast<unsigned short>(output);
}

short FixedSigned16(const float value, const float scale)
{
	int output = static_cast<int>(value * scale);

	output = std::min(output, 32767);
	output = std::max(output, -32768);

	return static_cast<short>(output);
}


















void UTIL_BotToolTip(edict_t* pEntity, const eLanguage iLang, const eToolTip iTooltip)
{
	if (gBotGlobals.m_bWelcomeMsg)
	{
		static HudText hudmessage = HudText(true);
		static const char* tooltips[BOT_LANG_MAX][BOT_TOOL_TIP_MAX] =
		{
			{"Welcome %n\nUse the command \"rcbot addbot\" to add a bot\nor use the bot menu (\"rcbot bot_menu\")",
			 "Welcome %n\nServer running RCBot\n(http://rcbot.bots-united.com)",
			 "You can use the squad menu\n(\"rcbot squad_menu\" command) to edit bot squads\ne.g. formation and mode",
			 "You can gain access to rcbot commands if you have\na password on the server\nuse \"rcbot set_pass <password>\"",
			 "CPU Usage of the bot can be decreased by changing some\ncommands like: \"rcbot config max_vision_revs\"",
			 "There are no waypoints on this map\nThis will impair bots navigation\nYou can make your own, (use \"rcbot waypoint\")",
			 "You can create a squad of bots as the leader\nUse the squad menu (rcbot squad_menu)\nselect \"more options\", \"squad\"",
			 "You are now commander\nSelect marines (mouse1) and give orders (mouse2)\nOr select buildings to build (mouse1)",
			 "A marine is looking for orders\nSelect the marine with the marine icon (left) and\ngive orders with mouse2 button",
			 "As commander you can create a squad of marines\nSelect all marines you want\nand hold CTRL then a number 1-5",
			 "You can select the squad of marines you made by\npressing the number of the squad you made",
			 "A marine needs health\nSelect the health pack on the bottom right\nand place it above the marine in need",
			 "You can turn on the bot cam\nto see all the bots in action\nUse the command \"rcbot botcam\"",
			 "Bot cam is now ON\nYou are now watching the bot cam\nUse the command \"rcbot botcam off\" to switch off"
			}
		};

		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TOOLTIPS) &&
			iLang < BOT_LANG_MAX && iTooltip < BOT_TOOL_TIP_MAX)
		{
			char final_message[1024];

			final_message[sizeof(final_message) - 1] = '\0';

			snprintf(final_message, sizeof(final_message), "%s %s", BOT_DBG_MSG_TAG, tooltips[iLang][iTooltip]);

			if (std::strstr(final_message, "%n") != nullptr)
			{
				const char* szName = STRING(pEntity->v.netname);
				const size_t iLen = std::strlen(szName);
				char* szNewName = static_cast<char*>(std::malloc(iLen + 1));

				RemoveNameTags(szName, szNewName);

				BotFunc_FillString(final_message, "%n", szNewName, sizeof(final_message));

				std::free(szNewName);
				szNewName = nullptr;
			}

			hudmessage.SayMessage(final_message, pEntity);
		}
	}
}

edict_t* UTIL_UpdateSounds(const entvars_t* pev)
{
	float fNearest = 750.0f;
	edict_t* pNearest = nullptr;

	edict_t* pEdict = ENT(pev);

	const int iMyTeam = UTIL_GetTeam(pEdict);

	const bool bListenToFootSteps = CVAR_GET_FLOAT("mp_footsteps") > 0 && gBotGlobals.m_iCurrentMod == MOD_BUMPERCARS;

	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (FNullEnt(pPlayer))
			continue;

		if (pPlayer == pEdict)
			continue;

		const entvars_t* pPlayerpev = &pPlayer->v;

		if (!EntityIsAlive(pPlayer))
			continue;
		if (gBotGlobals.IsNS() && EntityIsCommander(pPlayer))
			continue;

		if (!*STRING(pPlayerpev->netname))
			continue;

		const bool bSameTeam = UTIL_GetTeam(pPlayer) == iMyTeam;

		bool bAdd = false;

		if (bListenToFootSteps && !bSameTeam)
		{
			if (pPlayerpev->velocity.Length2D() > 120)
				bAdd = true;

			if (gBotGlobals.IsNS())
			{
				if (EntityIsAlien(pPlayer) && pPlayerpev->iuser4 & MASK_UPGRADE_6)
					bAdd = false;
				if (pPlayerpev->iuser4 & MASK_VIS_DETECTED)
					bAdd = true;
			}
		}
		else if (pPlayerpev->button & IN_ATTACK)
			bAdd = true;

		if (bAdd)
		{
			const float fDistance = (pev->origin - pPlayerpev->origin).Length();

			bAdd = false;

			if (fDistance < fNearest && ((bSameTeam && fDistance > 128) || (!bSameTeam && fDistance > 64)))
			{
				bAdd = true;
			}

			if (bAdd)
			{
				fNearest = fDistance;
				pNearest = pPlayer;
			}
		}
	}

	return pNearest;
}

bool UTIL_IsButton(const edict_t* pButton)
{
	if (pButton == nullptr)
		return false;

	const char* szClassname = const_cast<char*>(STRING(pButton->v.classname));

	return std::strncmp(szClassname, "func_", 5) == 0;
}

edict_t* UTIL_FindNearestEntity(char** szClassnames, const int iNames, const Vector& vOrigin, float fRange, const bool bVisible, edict_t* pIgnore)
{
	TraceResult tr;

	edict_t* pNearest = nullptr;

	for (int i = 0; i < iNames; i++)
	{
		const char* szClassname = szClassnames[i];

		edict_t* pEntity = nullptr;

		while ((pEntity = UTIL_FindEntityByClassname(pEntity, szClassname)) != nullptr)
		{
			if (pEntity == pIgnore)
				continue;

			Vector vEntOrigin = EntityOrigin(pEntity);
			const float fDistance = (vEntOrigin - vOrigin).Length();

			if (fDistance < fRange)
			{
				bool bAdd = !bVisible;

				if (!bAdd)
				{
					UTIL_TraceLine(vOrigin, vEntOrigin, ignore_monsters, ignore_glass, nullptr, &tr);

					bAdd = tr.flFraction >= 1.0f || tr.pHit == pEntity;
				}

				if (bAdd)
				{
					fRange = fDistance;
					pNearest = pEntity;
				}
			}
		}
	}

	return pNearest;
}

int UTIL_NS_GetMaxArmour(const edict_t* pEntity)
{
	int armor = 25;

	if (pEntity->v.iuser4 & MASK_UPGRADE_4)
		armor += 20;
	if (pEntity->v.iuser4 & MASK_UPGRADE_5)
		armor += 15;
	if (pEntity->v.iuser4 & MASK_UPGRADE_6)
		armor += 10;

	return armor;
}

Vector UTIL_FurthestVectorAroundYaw(CBot* pBot)

{
	constexpr float fFov = 180.0f;

	const entvars_t* pev = pBot->pev;

	float fStartAngle = pev->v_angle.y - fFov;

	constexpr int iMinStep = -180;
	constexpr int iMaxStep = 180;

	float fMaxDistance = BOT_WAYPOINT_TOUCH_DIST * 2;

	dataUnconstArray<Vector> vPositions;

	const Vector vStart = pBot->GetGunPosition();

	TraceResult tr;

	UTIL_FixFloatAngle(&fStartAngle);

	for (int iStep = iMinStep; iStep <= iMaxStep; iStep += 20)
	{
		const float fAngle = static_cast<float>(iStep);

		Vector vAngles = pBot->m_pEdict->v.v_angle;

		vAngles.y = vAngles.y + fAngle;
		vAngles.x = 0;

		UTIL_FixFloatAngle(&vAngles.y);

		UTIL_MakeVectors(vAngles);

		Vector vEnd = vStart + gpGlobals->v_forward * 4096.0f;

		UTIL_TraceLine(vStart, vEnd, ignore_monsters, ignore_glass, pBot->m_pEdict, &tr);

		vEnd = tr.vecEndPos;

		const float fDistance = pBot->DistanceFrom(vEnd);

		if (fDistance > fMaxDistance)
		{
			vPositions.Clear();

			fMaxDistance = fDistance;

			vPositions.Add(vEnd);
		}
		else if (!vPositions.IsEmpty() && fDistance == fMaxDistance)
		{
			vPositions.Add(vEnd);
		}
	}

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

edict_t* UTIL_CheckTeleEntrance(const Vector& vOrigin, edict_t* pExit, edict_t* pOwner)
{
	edict_t* pent = nullptr;

	if (pExit != nullptr)
	{
		if (FNullEnt(pExit) || !FStrEq(STRING(pExit->v.classname), "building_teleporter"))
			pExit = nullptr;
	}

	while ((pent = UTIL_FindEntityInSphere(pent, vOrigin, 80)) != nullptr)
	{
		if (FStrEq(STRING(pent->v.classname), "building_teleporter"))
		{
			if (pent->v.framerate == 0.0f)
			{
				pent->v.euser2 = pOwner;
				pent->v.iuser1 = 1;
				pent->v.euser1 = pExit;
				return pent;
			}
		}
	}

	return nullptr;
}

bool UTIL_PlayerStandingOnEntity(edict_t* pEntity, const int team, edict_t* pIgnore)
{
	for (int i = 1; i <= gpGlobals->maxClients; i++)
	{
		edict_t* pPlayer = INDEXENT(i);

		if (pPlayer == nullptr)
			continue;
		if (pPlayer->free)
			continue;
		if (!pPlayer->v.netname)
			continue;
		if (!*STRING(pPlayer->v.netname))
			continue;
		if (pPlayer == pIgnore)
			continue;
		if (pPlayer->v.groundentity == pEntity)
		{
			if (UTIL_GetTeam(pPlayer) == team)
			{
				return true;
			}
		}
	}

	return false;
}

edict_t* UTIL_CheckTeleExit(const Vector& vOrigin, edict_t* pOwner, edict_t* pEntrance)
{
	edict_t* pent = nullptr;

	CBot* pBot = UTIL_GetBotPointer(pOwner);

	if (pEntrance != nullptr)
	{
		if (FNullEnt(pEntrance) || !FStrEq(STRING(pEntrance->v.classname), "building_teleporter"))
			pEntrance = nullptr;
	}

	while ((pent = UTIL_FindEntityInSphere(pent, vOrigin, 80)) != nullptr)
	{
		if (FStrEq(STRING(pent->v.classname), "building_teleporter"))
		{
			if (pent->v.framerate == 0.0f)
			{
				pent->v.euser2 = pOwner;
				pent->v.iuser1 = 2;

				if (pEntrance)
					pEntrance->v.euser1 = pent;

				if (pBot)
				{
					pBot->m_vTeleporter = pent->v.origin;
					pBot->m_fNextCheckTeleporterExitTime = gpGlobals->time + 10.0f;
				}

				return pent;
			}
		}
	}
	return nullptr;
}

int UTIL_SentryLevel(const edict_t* pEntity)
{
	const char* model = const_cast<char*>(STRING(pEntity->v.model));

	if (model[13] == '1')
		return 1;
	else if (model[13] == '2')
		return 2;
	else if (model[13] == '3')
		return 3;

	return 0;
}