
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
#include "dllapi.h"
#include "meta_api.h"
#endif

#include "bot.h"
#include "bot_client.h"
#include "engine.h"

#include "waypoint.h"

#include <cstdarg>

#ifdef RCBOT_META_BUILD
extern globalvars_t* gpGlobals;
#endif

extern enginefuncs_t g_engfuncs;
extern CBotGlobals gBotGlobals;
extern int debug_engine;
extern CWaypointLocations WaypointLocations;

void DebugLogf(const char* fmt, ...)
{
	if (!debug_engine)
		return;
	std::FILE* f = std::fopen("bot.txt", "a");
	if (!f)
		return;
	std::va_list ap;
	va_start(ap, fmt);
	std::vfprintf(f, fmt, ap);
	va_end(ap);
	std::fclose(f);
}











int pfnPrecacheModel(const char* s)
{
	DebugLogf("pfnPrecacheModel: %s\n", s);

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnPrecacheModel)(s);
#endif
}
int pfnPrecacheSound(const char* s)
{
	DebugLogf("pfnPrecacheSound: %s\n", s);

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnPrecacheSound)(s);
#endif
}
void pfnSetModel(edict_t* e, const char* m)
{
	DebugLogf("pfnSetModel: edict=%x %s\n", unsigned(e), m);

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetModel)(e, m);
#endif
}
int pfnModelIndex(const char* m)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnModelIndex)(m);
#endif
}
int pfnModelFrames(int modelIndex)
{
	DebugLogf("pfnModelFrames:\n");

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnModelFrames)(modelIndex);
#endif
}
void pfnSetSize(edict_t* e, const float* rgflMin, const float* rgflMax)
{
	DebugLogf("pfnSetSize: %x\n", unsigned(e));
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetSize)(e, rgflMin, rgflMax);
#endif
}
void pfnChangeLevel(char* s1, char* s2)
{
	DebugLogf("pfnChangeLevel:\n");

	for (CBot& m_Bot : gBotGlobals.m_Bots)
	{
		CBot* pBot = &m_Bot;

		if (pBot->m_bIsUsed)
		{
			char cmd[40];

			snprintf(cmd, sizeof(cmd), "kick \"%s\"\n", pBot->m_szBotName);

			pBot->m_iRespawnState = RESPAWN_NEED_TO_RESPAWN;

			SERVER_COMMAND(cmd);
		}
	}

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnChangeLevel)(s1, s2);
#endif
}
void pfnGetSpawnParms(edict_t* ent)
{
	DebugLogf("pfnGetSpawnParms:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetSpawnParms)(ent);
#endif
}
void pfnSaveSpawnParms(edict_t* ent)
{
	DebugLogf("pfnSaveSpawnParms:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSaveSpawnParms)(ent);
#endif
}
float pfnVecToYaw(const float* rgflVector)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnVecToYaw)(rgflVector);
#endif
}
void pfnVecToAngles(const float* rgflVectorIn, float* rgflVectorOut)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnVecToAngles)(rgflVectorIn, rgflVectorOut);
#endif
}
void pfnMoveToOrigin(edict_t* ent, const float* pflGoal, float dist, int iMoveType)
{
	DebugLogf("pfnMoveToOrigin:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnMoveToOrigin)(ent, pflGoal, dist, iMoveType);
#endif
}
void pfnChangeYaw(edict_t* ent)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnChangeYaw)(ent);
#endif
}
void pfnChangePitch(edict_t* ent)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnChangePitch)(ent);
#endif
}
edict_t* pfnFindEntityByString(edict_t* pEdictStartSearchAfter, const char* pszField, const char* pszValue)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnFindEntityByString)(pEdictStartSearchAfter, pszField, pszValue);
#endif
}
int pfnGetEntityIllum(edict_t* pEnt)
{
	DebugLogf("pfnGetEntityIllum:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnGetEntityIllum)(pEnt);
#endif
}
edict_t* pfnFindEntityInSphere(edict_t* pEdictStartSearchAfter, const float* org, float rad)
{
	DebugLogf("pfnFindEntityInSphere:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnFindEntityInSphere)(pEdictStartSearchAfter, org, rad);
#endif
}
edict_t* pfnFindClientInPVS(edict_t* pEdict)
{
	DebugLogf("pfnFindClientInPVS:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnFindClientInPVS)(pEdict);
#endif
}
edict_t* pfnEntitiesInPVS(edict_t* pplayer)
{
	DebugLogf("pfnEntitiesInPVS:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnEntitiesInPVS)(pplayer);
#endif
}
void pfnMakeVectors(const float* rgflVector)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnMakeVectors)(rgflVector);
#endif
}
void pfnAngleVectors(const float* rgflVector, float* forward, float* right, float* up)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnAngleVectors)(rgflVector, forward, right, up);
#endif
}
edict_t* pfnCreateEntity()
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	edict_t* pent = (*g_engfuncs.pfnCreateEntity)();
	DebugLogf("pfnCreateEntity: %x\n", pent);
	return pent;
#endif
}
void pfnRemoveEntity(edict_t* e)
{
	DebugLogf("pfnRemoveEntity: %x\n", unsigned(e));
	if (e->v.model != 0)
		DebugLogf(" model=%s\n", STRING(e->v.model));

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnRemoveEntity)(e);
#endif
}
edict_t* pfnCreateNamedEntity(int className)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else

	edict_t* pent = (*g_engfuncs.pfnCreateNamedEntity)(className);

	DebugLogf("pfnCreateNamedEntity: edict=%x name=%s\n", pent, STRING(className));

	return pent;
#endif
}
void pfnMakeStatic(edict_t* ent)
{
	DebugLogf("pfnMakeStatic:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnMakeStatic)(ent);
#endif
}
int pfnEntIsOnFloor(edict_t* e)
{
	DebugLogf("pfnEntIsOnFloor:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnEntIsOnFloor)(e);
#endif
}
int pfnDropToFloor(edict_t* e)
{
	DebugLogf("pfnDropToFloor:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnDropToFloor)(e);
#endif
}
int pfnWalkMove(edict_t* ent, float yaw, float dist, int iMode)
{
	DebugLogf("pfnWalkMove:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnWalkMove)(ent, yaw, dist, iMode);
#endif
}
void pfnSetOrigin(edict_t* e, const float* rgflOrigin)
{
	DebugLogf("pfnSetOrigin:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetOrigin)(e, rgflOrigin);
#endif
}
void pfnEmitSound(edict_t* entity, int channel, const char* sample, float volume, float attenuation, int fFlags, int pitch)
{
	if (entity != nullptr)
	{
		const Vector vOrigin = EntityOrigin(entity);

		eSoundType iSound = SOUND_UNKNOWN;

		if (gBotGlobals.IsMod(MOD_WW))
		{
			if (entity->v.flags & FL_CLIENT)
			{
				if (std::strncmp(sample, "speech/saveme", 13) == 0)
					iSound = SOUND_NEEDHEALTH;
			}
		}

		if ((sample[0] == 'd' && !std::strncmp(sample, "doors/", 6)) ||
			(sample[0] == 'p' && !std::strncmp(sample, "plats/", 6))) {
			iSound = SOUND_DOOR;
		}

		else if (sample[0] == 'w' && !std::strncmp(sample, "weapons/", 8))
			iSound = SOUND_WEAPON;

		else if (sample[0] == 'p' && !std::strncmp(sample, "player/", 7))
		{
			if (std::strncmp(&sample[7], "pain", 4) == 0)
				iSound = SOUND_PLAYER_PAIN;
			else
				iSound = SOUND_PLAYER;
		}

		else if (sample[0] == 'b' && !std::strncmp(sample, "buttons/", 8))
			iSound = SOUND_BUTTON;

		if (iSound == SOUND_UNKNOWN)
		{
			switch (gBotGlobals.m_iCurrentMod)
			{
			case MOD_NS:
			{

				if (sample[0] == 'v' && sample[1] == 'o' &&
					sample[2] == 'x' && sample[3] == '/')
				{
					int sample_num;
					if (!std::strncmp(&sample[4], "ssay", 4))
					{
						sample_num = std::atoi(&sample[8]);

						if (sample_num > 10 && sample_num < 20)
							iSound = SOUND_FOLLOW;
						else if (sample_num < 30)
							iSound = SOUND_COVERING;
						else if (sample_num < 40)
							iSound = SOUND_TAUNT;
						else if (sample_num < 50)
							iSound = SOUND_NEEDHEALTH;
						else if (sample_num < 60)
							iSound = SOUND_NEEDAMMO;
						else if (sample_num < 70)
							iSound = SOUND_INPOSITION;
						else if (sample_num < 80)
							iSound = SOUND_INCOMING;
						else if (sample_num < 90)
							iSound = SOUND_MOVEOUT;
						else if (sample_num < 100)
							iSound = SOUND_ALLCLEAR;
					}
					else if (!std::strncmp(&sample[4], "asay", 4))
					{
						sample_num = std::atoi(&sample[8]);

						if (sample_num < 20)
							iSound = SOUND_UNKNOWN;

						if (sample_num < 30)
							iSound = SOUND_NEEDHEALTH;
						else if (sample_num < 40)
							iSound = SOUND_NEEDBACKUP;
						else if (sample_num < 50)
							iSound = SOUND_INCOMING;
						else if (sample_num < 60)
							iSound = SOUND_ATTACK;
						else if (sample_num < 70)
							iSound = SOUND_BUILDINGHERE;
					}
				}
			}
			break;
			case MOD_BUMPERCARS:
				break;
			default:
				break;
			}
		}

		const edict_t* pEntityOwner = entity->v.owner;

		for (CBot& m_Bot : gBotGlobals.m_Bots)
		{
			CBot* pBot = &m_Bot;

			if (pBot->m_pEdict == nullptr)
				continue;
			if (pBot->m_pEdict == pEntityOwner)
				continue;
			if (!pBot->m_bIsUsed)
				continue;
			if (pBot->m_pEdict == entity)
				continue;
			if (pBot->m_pEnemy != nullptr)
				continue;

			if (pBot->DistanceFrom(vOrigin) < BOT_HEAR_DISTANCE)
				pBot->HearSound(iSound, vOrigin, entity);
		}
	}

	DebugLogf("pfnEmitSound:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnEmitSound)(entity, channel, sample, volume, attenuation, fFlags, pitch);
#endif
}
void pfnEmitAmbientSound(edict_t* entity, float* pos, const char* samp, float vol, float attenuation, int fFlags, int pitch)
{
	DebugLogf("pfnEmitAmbientSound:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnEmitAmbientSound)(entity, pos, samp, vol, attenuation, fFlags, pitch);
#endif
}
void pfnTraceLine(const float* v1, const float* v2, int fNoMonsters, edict_t* pentToSkip, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnTraceLine)(v1, v2, fNoMonsters, pentToSkip, ptr);
#endif
}
void pfnTraceToss(edict_t* pent, edict_t* pentToIgnore, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnTraceToss)(pent, pentToIgnore, ptr);
#endif
}
int pfnTraceMonsterHull(edict_t* pEdict, const float* v1, const float* v2, int fNoMonsters, edict_t* pentToSkip, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnTraceMonsterHull)(pEdict, v1, v2, fNoMonsters, pentToSkip, ptr);
#endif
}
void pfnTraceHull(const float* v1, const float* v2, int fNoMonsters, int hullNumber, edict_t* pentToSkip, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnTraceHull)(v1, v2, fNoMonsters, hullNumber, pentToSkip, ptr);
#endif
}
void pfnTraceModel(const float* v1, const float* v2, int hullNumber, edict_t* pent, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnTraceModel)(v1, v2, hullNumber, pent, ptr);
#endif
}
const char* pfnTraceTexture(edict_t* pTextureEntity, const float* v1, const float* v2)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnTraceTexture)(pTextureEntity, v1, v2);
#endif
}
void pfnTraceSphere(const float* v1, const float* v2, int fNoMonsters, float radius, edict_t* pentToSkip, TraceResult* ptr)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnTraceSphere)(v1, v2, fNoMonsters, radius, pentToSkip, ptr);
#endif
}
void pfnGetAimVector(edict_t* ent, float speed, float* rgflReturn)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetAimVector)(ent, speed, rgflReturn);
#endif
}
void pfnServerCommand(char* str)
{
	DebugLogf("pfnServerCommand: %s\n", str);
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnServerCommand)(str);
#endif
}
void pfnServerExecute()
{
	DebugLogf("pfnServerExecute:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnServerExecute)();
#endif
}
void pfnClientCommand(edict_t* pEdict, char* szFmt, ...)
{
	DebugLogf("pfnClientCommand=%s\n", szFmt);
#ifdef RCBOT_META_BUILD
	if (pEdict->v.flags & FL_FAKECLIENT)
		RETURN_META(MRES_SUPERCEDE);
	RETURN_META(MRES_IGNORED);
#else
	return;
#endif
}
void pfnParticleEffect(const float* org, const float* dir, float color, float count)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnParticleEffect)(org, dir, color, count);
#endif
}
void pfnLightStyle(int style, char* val)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnLightStyle)(style, val);
#endif
}
int pfnDecalIndex(const char* name)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnDecalIndex)(name);
#endif
}
int pfnPointContents(const float* rgflVector)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnPointContents)(rgflVector);
#endif
}

void pfnMessageBegin(int msg_dest, int msg_type, const float* pOrigin, edict_t* ed)
{
	 gBotGlobals.NetMessageStarted(msg_dest, msg_type, pOrigin, ed);

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnMessageBegin)(msg_dest, msg_type, pOrigin, ed);
#endif
}

void pfnMessageEnd()
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnMessageEnd:\n");

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "---------MESSAGE_END(\"%s\")-------\n", gBotGlobals.m_CurrentMessage->getMessageName());

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->messageEnd();
			else
				gBotGlobals.m_CurrentMessage->execute(nullptr, gBotGlobals.m_iBotMsgIndex);
		}
	}


	gBotGlobals.m_CurrentMessage = nullptr;
	gBotGlobals.m_iCurrentMessageState = 0;
	gBotGlobals.m_iCurrentMessageState2 = 0;

	gBotGlobals.m_bNetMessageStarted = false;

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnMessageEnd)();
#endif
}
void pfnWriteByte(int iValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteByte: %d\n", iValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_BYTE(%d)\n", iValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeByte(iValue);
			else
				gBotGlobals.m_CurrentMessage->execute(&iValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteByte)(iValue);
#endif
}
void pfnWriteChar(int iValue)
{
	if (gpGlobals->deathmatch)
	{

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_CHAR(%c)\n", static_cast<char>(iValue));

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeChar(static_cast<char>(iValue));
			else
				gBotGlobals.m_CurrentMessage->execute(&iValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteChar)(iValue);
#endif
}
void pfnWriteShort(int iValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteShort: %d\n", iValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_SHORT(%d)\n", iValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeShort(iValue);
			else
				gBotGlobals.m_CurrentMessage->execute(&iValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteShort)(iValue);
#endif
}
void pfnWriteLong(int iValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteLong: %d\n", iValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_LONG(%d)\n", iValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeLong(iValue);
			else
				gBotGlobals.m_CurrentMessage->execute(&iValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteLong)(iValue);
#endif
}
void pfnWriteAngle(float flValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteAngle: %f\n", flValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_ANGLE(%0.3f)\n", flValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeAngle(flValue);
			else
				gBotGlobals.m_CurrentMessage->execute(&flValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteAngle)(flValue);
#endif
}
void pfnWriteCoord(float flValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteCoord: %f\n", flValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_COORD(%0.3f)\n", flValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeCoord(flValue);
			else
				gBotGlobals.m_CurrentMessage->execute(&flValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteCoord)(flValue);
#endif
}
void pfnWriteString(const char* sz)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteString: %s\n", sz);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_STRING(%s)\n", sz);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeString(sz);
			else
				gBotGlobals.m_CurrentMessage->execute((void*)sz, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteString)(sz);
#endif
}
void pfnWriteEntity(int iValue)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnWriteEntity: %d\n", iValue);

		if (gBotGlobals.m_CurrentMessage)
		{
			if (gBotGlobals.m_pDebugMessage == gBotGlobals.m_CurrentMessage)
				ALERT(at_console, "WRITE_ENTITY(%d)\n", iValue);

			if (gBotGlobals.m_CurrentMessage->isStateMsg())
				static_cast<CBotStatedNetMessage*>(gBotGlobals.m_CurrentMessage)->writeEntity(INDEXENT(iValue));
			else
				gBotGlobals.m_CurrentMessage->execute(&iValue, gBotGlobals.m_iBotMsgIndex);
		}
	}
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnWriteEntity)(iValue);
#endif
}
void pfnCVarRegister(cvar_t* pCvar)
{
	DebugLogf("pfnCVarRegister:\n");

#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCVarRegister)(pCvar);
#endif
}
float pfnCVarGetFloat(const char* szVarName)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnCVarGetFloat)(szVarName);
#endif
}
const char* pfnCVarGetString(const char* szVarName)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnCVarGetString)(szVarName);
#endif
}
void pfnCVarSetFloat(const char* szVarName, float flValue)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCVarSetFloat)(szVarName, flValue);
#endif
}
void pfnCVarSetString(const char* szVarName, const char* szValue)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCVarSetString)(szVarName, szValue);
#endif
}
void* pfnPvAllocEntPrivateData(edict_t* pEdict, long cb)
{
	DebugLogf("pfnPvAllocEntPrivateData:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnPvAllocEntPrivateData)(pEdict, cb);
#endif
}
void* pfnPvEntPrivateData(edict_t* pEdict)
{
	DebugLogf("pfnPvEntPrivateData:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnPvEntPrivateData)(pEdict);
#endif
}
void pfnFreeEntPrivateData(edict_t* pEdict)
{
	BotMessage(nullptr, 0, "Free ent provate data:");

	DebugLogf("pfnFreeEntPrivateData:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnFreeEntPrivateData)(pEdict);
#endif
}
const char* pfnSzFromIndex(int iString)
{
	DebugLogf("pfnSzFromIndex:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnSzFromIndex)(iString);
#endif
}
int pfnAllocString(const char* szValue)
{
	DebugLogf("pfnAllocString:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnAllocString)(szValue);
#endif
}
entvars_t* pfnGetVarsOfEnt(edict_t* pEdict)
{
	DebugLogf("pfnGetVarsOfEnt:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnGetVarsOfEnt)(pEdict);
#endif
}
edict_t* pfnPEntityOfEntOffset(int iEntOffset)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnPEntityOfEntOffset)(iEntOffset);
#endif
}
int pfnEntOffsetOfPEntity(const edict_t* pEdict)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnEntOffsetOfPEntity)(pEdict);
#endif
}
int pfnIndexOfEdict(const edict_t* pEdict)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnIndexOfEdict)(pEdict);
#endif
}
edict_t* pfnPEntityOfEntIndex(int iEntIndex)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnPEntityOfEntIndex)(iEntIndex);
#endif
}
edict_t* pfnFindEntityByVars(entvars_t* pvars)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnFindEntityByVars)(pvars);
#endif
}
void* pfnGetModelPtr(edict_t* pEdict)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnGetModelPtr)(pEdict);
#endif
}

int pfnRegUserMsg(const char* pszName, int iSize)
{
	int msg = 0;

#ifdef RCBOT_META_BUILD

	extern plugin_info_t Plugin_info;

#else

	msg = (*g_engfuncs.pfnRegUserMsg)(pszName, iSize);

	if (gpGlobals->deathmatch)
	{
#ifdef _DEBUG
		DebugLogf("pfnRegUserMsg: pszName=%s msg=%d\n", pszName, msg);
#endif
	}
#endif

	gBotGlobals.m_NetEntityMessages.UpdateMessage(pszName, msg, iSize);
	gBotGlobals.m_NetAllMessages.UpdateMessage(pszName, msg, iSize);

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return msg;
#endif
}

void pfnAnimationAutomove(const edict_t* pEdict, float flTime)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnAnimationAutomove)(pEdict, flTime);
#endif
}

void pfnGetBonePosition(const edict_t* pEdict, int iBone, float* rgflOrigin, float* rgflAngles)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetBonePosition)(pEdict, iBone, rgflOrigin, rgflAngles);
#endif
}

unsigned long pfnFunctionFromName(const char* pName)
{
	DebugLogf("pfnFunctionFromName:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnFunctionFromName)(pName);
#endif
}

const char* pfnNameForFunction(unsigned long function)
{
	DebugLogf("pfnNameForFunction:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnNameForFunction)(function);
#endif
}

void pfnClientPrintf(edict_t* pEdict, PRINT_TYPE ptype, const char* szMsg)
{
	DebugLogf("pfnClientPrintf:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnClientPrintf)(pEdict, ptype, szMsg);
#endif
}

void pfnServerPrint(const char* szMsg)
{
	DebugLogf("pfnServerPrint: %s\n", szMsg);
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnServerPrint)(szMsg);
#endif
}
void pfnGetAttachment(const edict_t* pEdict, int iAttachment, float* rgflOrigin, float* rgflAngles)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetAttachment)(pEdict, iAttachment, rgflOrigin, rgflAngles);
#endif
}
void pfnCRC32_Init(CRC32_t* pulCRC)
{
	DebugLogf("pfnCRC32_Init:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCRC32_Init)(pulCRC);
#endif
}
void pfnCRC32_ProcessBuffer(CRC32_t* pulCRC, void* p, int len)
{
	DebugLogf("pfnCRC32_ProcessBuffer:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCRC32_ProcessBuffer)(pulCRC, p, len);
#endif
}
void pfnCRC32_ProcessByte(CRC32_t* pulCRC, unsigned char ch)
{
	DebugLogf("pfnCRC32_ProcessByte:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCRC32_ProcessByte)(pulCRC, ch);
#endif
}
CRC32_t pfnCRC32_Final(CRC32_t pulCRC)
{
	DebugLogf("pfnCRC32_Final:\n");

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, pulCRC);
#else
	return (*g_engfuncs.pfnCRC32_Final)(pulCRC);
#endif
}
long pfnRandomLong(long lLow, long lHigh)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnRandomLong)(lLow, lHigh);
#endif
}
float pfnRandomFloat(float flLow, float flHigh)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnRandomFloat)(flLow, flHigh);
#endif
}
void pfnSetView(const edict_t* pClient, const edict_t* pViewent)
{
	DebugLogf("pfnSetView:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetView)(pClient, pViewent);
#endif
}
float pfnTime()
{
	DebugLogf("pfnTime:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnTime)();
#endif
}
void pfnCrosshairAngle(const edict_t* pClient, float pitch, float yaw)
{
	DebugLogf("pfnCrosshairAngle:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCrosshairAngle)(pClient, pitch, yaw);
#endif
}
byte* pfnLoadFileForMe(char* filename, int* pLength)
{
	DebugLogf("pfnLoadFileForMe: filename=%s\n", filename);
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, nullptr);
#else
	return (*g_engfuncs.pfnLoadFileForMe)(filename, pLength);
#endif
}
void pfnFreeFile(void* buffer)
{
	DebugLogf("pfnFreeFile:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnFreeFile)(buffer);
#endif
}
void pfnEndSection(const char* pszSectionName)
{
	DebugLogf("pfnEndSection:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnEndSection)(pszSectionName);
#endif
}
int pfnCompareFileTime(char* filename1, char* filename2, int* iCompare)
{
	DebugLogf("pfnCompareFileTime:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnCompareFileTime)(filename1, filename2, iCompare);
#endif
}
void pfnGetGameDir(char* szGetGameDir)
{
	DebugLogf("pfnGetGameDir:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetGameDir)(szGetGameDir);
#endif
}
void pfnCvar_RegisterVariable(cvar_t* variable)
{
	DebugLogf("pfnCvar_RegisterVariable:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCvar_RegisterVariable)(variable);
#endif
}
void pfnFadeClientVolume(const edict_t* pEdict, int fadePercent, int fadeOutSeconds, int holdTime, int fadeInSeconds)
{
	DebugLogf("pfnFadeClientVolume:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnFadeClientVolume)(pEdict, fadePercent, fadeOutSeconds, holdTime, fadeInSeconds);
#endif
}
void pfnSetClientMaxspeed(const edict_t* pEdict, const float fNewMaxspeed)
{

	if (CBot* pBot = UTIL_GetBotPointer(pEdict))
	{
		pBot->m_fMaxSpeed = fNewMaxspeed;
	}

	DebugLogf("pfnSetClientMaxspeed: edict=%x %f\n", unsigned(pEdict), fNewMaxspeed);
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetClientMaxspeed)(pEdict, fNewMaxspeed);
#endif
}
edict_t* pfnCreateFakeClient(const char* netname)
{
	DebugLogf("pfnCreateFakeClient:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnCreateFakeClient)(netname);
#endif
}
void pfnRunPlayerMove(edict_t* fakeclient, const float* viewangles, float forwardmove, float sidemove, float upmove, unsigned short buttons, byte impulse, byte msec)
{
	DebugLogf("pfnRunPlayerMove:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnRunPlayerMove)(fakeclient, viewangles, forwardmove, sidemove, upmove, buttons, impulse, msec);
#endif
}
int pfnNumberOfEntities()
{
	DebugLogf("pfnNumberOfEntities:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnNumberOfEntities)();
#endif
}
char* pfnGetInfoKeyBuffer(edict_t* e)
{
	DebugLogf("pfnGetInfoKeyBuffer:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnGetInfoKeyBuffer)(e);
#endif
}
char* pfnInfoKeyValue(char* infobuffer, char* key)
{
	DebugLogf("pfnInfoKeyValue: %s %s\n", infobuffer, key);
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnInfoKeyValue)(infobuffer, key);
#endif
}
void pfnSetKeyValue(char* infobuffer, char* key, char* value)
{
	DebugLogf("pfnSetKeyValue: %s %s\n", key, value);
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetKeyValue)(infobuffer, key, value);
#endif
}
void pfnSetClientKeyValue(int clientIndex, char* infobuffer, char* key, char* value)
{
	edict_t* pEdict = INDEXENT(clientIndex);

	if (std::strcmp(key, "name") == 0)
	{
		if (pEdict)
		{
			const int iOldPlayerRepId = GetPlayerEdictRepId(pEdict);

			if (iOldPlayerRepId != -1)
			{
				CBotReputation* pRep;
				for (CBot& m_Bot : gBotGlobals.m_Bots)
				{
					CBot* pBot = &m_Bot;

					if (pBot->m_iRespawnState == RESPAWN_IDLE)
					{
						if (pBot->m_pEdict && pBot->m_bIsUsed)
						{
							if (pBot->m_pEdict == pEdict)
								continue;

							CBotReputations* pRepList = &pBot->m_Profile.m_Rep;

							if ((pRep = pBot->m_Profile.m_Rep.GetRep(iOldPlayerRepId)) != nullptr)
							{

								const int iNewPlayerRepId = GetPlayerRepId(value);

								if (pBot->m_Profile.m_Rep.GetRep(iNewPlayerRepId) == nullptr)
									pRepList->AddRep(iNewPlayerRepId, pRep->CurrentRep());
							}
							else
							{
							}
						}
					}
				}
			}

			const int iFlags = pEdict->v.flags;

			if (iFlags & FL_CLIENT && !(iFlags & FL_FAKECLIENT))
			{
				if (CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pEdict))
				{
					pClient->m_bRecheckAuth = true;
				}
			}
		}
	}

	DebugLogf("pfnSetClientKeyValue: %s %s\n", key, value);
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetClientKeyValue)(clientIndex, infobuffer, key, value);
#endif
}
int pfnIsMapValid(char* filename)
{
	DebugLogf("pfnIsMapValid:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnIsMapValid)(filename);
#endif
}
void pfnStaticDecal(const float* origin, int decalIndex, int entityIndex, int modelIndex)
{
	DebugLogf("pfnStaticDecal:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnStaticDecal)(origin, decalIndex, entityIndex, modelIndex);
#endif
}
int pfnPrecacheGeneric(char* s)
{
	DebugLogf("pfnPrecacheGeneric: %s\n", s);
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnPrecacheGeneric)(s);
#endif
}
int pfnGetPlayerUserId(edict_t* e)
{
	if (gpGlobals->deathmatch)
	{
		DebugLogf("pfnGetPlayerUserId: %x\n", unsigned(e));
	}

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnGetPlayerUserId)(e);
#endif
}

const char* pfnGetPlayerAuthId(edict_t* e)
{
	static const char* BOT_STEAM_ID = "BOT";
	const bool bIsBot = UTIL_GetBotPointer(e) != nullptr;
#ifdef RCBOT_META_BUILD

	if (bIsBot)
		RETURN_META_VALUE(MRES_SUPERCEDE, BOT_STEAM_ID);

	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else

	if (bIsBot)
		return BOT_STEAM_ID;

	return (*g_engfuncs.pfnGetPlayerAuthId)(e);
#endif
}

void pfnBuildSoundMsg(edict_t* entity, int channel, const char* sample, float volume, float attenuation, int fFlags, int pitch, int msg_dest, int msg_type, const float* pOrigin, edict_t* ed)
{
	DebugLogf("pfnBuildSoundMsg:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnBuildSoundMsg)(entity, channel, sample, volume, attenuation, fFlags, pitch, msg_dest, msg_type, pOrigin, ed);
#endif
}
int pfnIsDedicatedServer()
{
	DebugLogf("pfnIsDedicatedServer:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnIsDedicatedServer)();
#endif
}
cvar_t* pfnCVarGetPointer(const char* szVarName)
{
	DebugLogf("pfnCVarGetPointer: %s\n", szVarName);
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnCVarGetPointer)(szVarName);
#endif
}
unsigned pfnGetPlayerWONId(edict_t* e)
{
	if (gBotGlobals.IsMod(MOD_RC2))
	{
		if (e->v.flags & FL_FAKECLIENT)
		{
#ifdef RCBOT_META_BUILD
			RETURN_META_VALUE(MRES_SUPERCEDE, ENTINDEX(e));
#else
			return ENTINDEX(e);
#endif
		}
	}

	DebugLogf("pfnGetPlayerWONId: %x\n", unsigned(e));
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnGetPlayerWONId)(e);
#endif
}


void pfnInfo_RemoveKey(char* s, const char* key)
{
	DebugLogf("pfnInfo_RemoveKey:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnInfo_RemoveKey)(s, key);
#endif
}
const char* pfnGetPhysicsKeyValue(const edict_t* pClient, const char* key)
{
	DebugLogf("pfnGetPhysicsKeyValue:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnGetPhysicsKeyValue)(pClient, key);
#endif
}
void pfnSetPhysicsKeyValue(const edict_t* pClient, const char* key, const char* value)
{
	DebugLogf("pfnSetPhysicsKeyValue:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetPhysicsKeyValue)(pClient, key, value);
#endif
}
const char* pfnGetPhysicsInfoString(const edict_t* pClient)
{
	DebugLogf("pfnGetPhysicsInfoString:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnGetPhysicsInfoString)(pClient);
#endif
}
unsigned short pfnPrecacheEvent(int type, const char* psz)
{
	DebugLogf("pfnPrecacheEvent:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnPrecacheEvent)(type, psz);
#endif
}
void pfnPlaybackEvent(int flags, const edict_t* pInvoker, unsigned short eventindex, float delay,
	float* origin, float* angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2)
{
	DebugLogf("pfnPlaybackEvent:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnPlaybackEvent)(flags, pInvoker, eventindex, delay, origin, angles, fparam1, fparam2, iparam1, iparam2, bparam1, bparam2);
#endif
}
unsigned char* pfnSetFatPVS(float* org)
{
	DebugLogf("pfnSetFatPVS:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnSetFatPVS)(org);
#endif
}
unsigned char* pfnSetFatPAS(float* org)
{
	DebugLogf("pfnSetFatPAS:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return (*g_engfuncs.pfnSetFatPAS)(org);
#endif
}
int pfnCheckVisibility(const edict_t* entity, unsigned char* pset)
{

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnCheckVisibility)(entity, pset);
#endif
}
void pfnDeltaSetField(delta_s* pFields, const char* fieldname)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnDeltaSetField)(pFields, fieldname);
#endif
}
void pfnDeltaUnsetField(delta_s* pFields, const char* fieldname)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnDeltaUnsetField)(pFields, fieldname);
#endif
}
void pfnDeltaAddEncoder(char* name, void (*conditionalencode)(delta_s* pFields, const unsigned char* from, const unsigned char* to))
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnDeltaAddEncoder)(name, conditionalencode);
#endif
}
int pfnGetCurrentPlayer()
{
	DebugLogf("pfnGetCurrentPlayer:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnGetCurrentPlayer)();
#endif
}
int pfnCanSkipPlayer(const edict_t* player)
{
	DebugLogf("pfnCanSkipPlayer:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnCanSkipPlayer)(player);
#endif
}
int pfnDeltaFindField(delta_s* pFields, const char* fieldname)
{
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnDeltaFindField)(pFields, fieldname);
#endif
}
void pfnDeltaSetFieldByIndex(delta_s* pFields, int fieldNumber)
{
	DebugLogf("pfnDeltaSetFieldByIndex:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnDeltaSetFieldByIndex)(pFields, fieldNumber);
#endif
}
void pfnDeltaUnsetFieldByIndex(delta_s* pFields, int fieldNumber)
{
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnDeltaUnsetFieldByIndex)(pFields, fieldNumber);
#endif
}
void pfnSetGroupMask(int mask, int op)
{
	DebugLogf("pfnSetGroupMask:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnSetGroupMask)(mask, op);
#endif
}
int pfnCreateInstancedBaseline(int classname, entity_state_s* baseline)
{
	DebugLogf("pfnCreateInstancedBaseline:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	return (*g_engfuncs.pfnCreateInstancedBaseline)(classname, baseline);
#endif
}
void pfnCvar_DirectSet(cvar_s* var, char* value)
{
	DebugLogf("pfnCvar_DirectSet:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnCvar_DirectSet)(var, value);
#endif
}
void pfnForceUnmodified(FORCE_TYPE type, float* mins, float* maxs, const char* filename)
{
	DebugLogf("pfnForceUnmodified:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnForceUnmodified)(type, mins, maxs, filename);
#endif
}
void pfnGetPlayerStats(const edict_t* pClient, int* ping, int* packet_loss)
{
	DebugLogf("pfnGetPlayerStats:\n");
#ifdef RCBOT_META_BUILD
	RETURN_META(MRES_IGNORED);
#else
	(*g_engfuncs.pfnGetPlayerStats)(pClient, ping, packet_loss);
#endif
}

int pfnCmd_Argc()
{
#ifdef RCBOT_META_BUILD
	if (gBotGlobals.m_bIsFakeClientCommand)
		RETURN_META_VALUE(MRES_SUPERCEDE, gBotGlobals.m_iFakeArgCount);

	RETURN_META_VALUE(MRES_IGNORED, 0);
#else
	if (gBotGlobals.m_bIsFakeClientCommand)
		return (gBotGlobals.m_iFakeArgCount);

	return ((*g_engfuncs.pfnCmd_Argc) ());
#endif
}

const char* pfnCmd_Args()
{

	extern char* g_argv;

	if (gBotGlobals.m_bIsFakeClientCommand)
	{
#ifdef RCBOT_META_BUILD
		if (std::strncmp("say ", g_argv, 4) == 0)
			RETURN_META_VALUE(MRES_SUPERCEDE, &g_argv[0] + 4);
		else if (std::strncmp("say_team ", g_argv, 9) == 0)
			RETURN_META_VALUE(MRES_SUPERCEDE, &g_argv[0] + 9);

		RETURN_META_VALUE(MRES_SUPERCEDE, &g_argv[0]);
#else
		if (std::strncmp("say ", g_argv, 4) == 0)
			return (&g_argv[0] + 4);
		else if (std::strncmp("say_team ", g_argv, 9) == 0)
			return (&g_argv[0] + 9);

		return (&g_argv[0]);
#endif
	}

#ifdef RCBOT_META_BUILD
	RETURN_META_VALUE(MRES_IGNORED, NULL);
#else
	return ((*g_engfuncs.pfnCmd_Args) ());
#endif
}

const char* pfnCmd_Argv(int argc)
{

	extern char* g_argv;

#ifdef RCBOT_META_BUILD
	if (gBotGlobals.m_bIsFakeClientCommand)
	{
		RETURN_META_VALUE(MRES_SUPERCEDE, GetArg(g_argv, argc));
	}
	else
	{
		RETURN_META_VALUE(MRES_IGNORED, NULL);
	}
#else
	if (gBotGlobals.m_bIsFakeClientCommand)
		return (GetArg(g_argv, argc));

	return ((*g_engfuncs.pfnCmd_Argv) (argc));
#endif
}

const char* GetArg(const char* command, const unsigned arg_number)
{

	unsigned i, index = 0, arg_count = 0, fieldstart, fieldstop;

	static char arg[1024];

	arg[0] = 0;

	if (!command || !*command)
		return nullptr;

	const size_t length = std::strlen(command);

	while (index < length && arg_count <= arg_number)
	{
		while (index < length && command[index] == ' ')
			index++;

		if (command[index] == '"')
		{
			index++;
			fieldstart = index;
			while (index < length && command[index] != '"')
				index++;
			fieldstop = index - 1;
			index++;
		}
		else
		{
			fieldstart = index;
			while (index < length && command[index] != ' ')
				index++;
			fieldstop = index - 1;
		}

		if (arg_count == arg_number)
		{
			for (i = fieldstart; i <= fieldstop; i++)
				arg[i - fieldstart] = command[i];
			arg[i - fieldstart] = 0;
		}

		arg_count++;
	}

	return &arg[0];
}