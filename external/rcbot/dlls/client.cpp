// This is an open source non-commercial project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java: http://www.viva64.com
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
 //////////////////////////////////////////////////
 // RCBOT : Paul Murphy @ {cheeseh@rcbot.net}
 //
 // (http://www.rcbot.net)
 //
 // Based on botman's High Ping Bastard bot
 //
 // (http://planethalflife.com/botman/)
 //
 // client.cpp
 //
 //////////////////////////////////////////////////
 //
 // Client functions, all players on the server are clients
 //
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
#include "navbot.h"

extern CBotGlobals gBotGlobals;

extern CWaypointLocations WaypointLocations;
extern CWaypointVisibilityTable WaypointVisibility;

// waypoints with information bits (flags)
extern WAYPOINTS waypoints;//[MAX_WAYPOINTS];

// number of waypoints currently in use
extern int num_waypoints;

// declare the array of head pointers to the path structures...
extern PATH* paths[MAX_WAYPOINTS];

//
// Set up player
void CClient::SetEdict(edict_t* pPlayer)
{
	// set edict of player
	m_pPlayer = pPlayer;

	// set won id [if available]
	m_iWonId = (*g_engfuncs.pfnGetPlayerWONId)(pPlayer);
}

static bool s_bAutoWptDirty = false;
static float s_fAutoWptSave = 0.0f;

// never overwrites a waypoint file with an empty set
void AutoWaypointSave()
{
	if (!s_bAutoWptDirty || num_waypoints <= 0)
		return;
	if (WaypointSave(false, nullptr))
		s_bAutoWptDirty = false;
	else
		BotMessage(nullptr, 0, "Auto waypoint: can't save, check the rcbot/waypoints and rcbot/visibility folders");
}

void CClient::Think()
{
	// debugging a bot
	if (m_iDebugBot != -1)
	{
		if (m_iDebugBot >= MAX_PLAYERS || m_iDebugBot < 0)
			m_iDebugBot = -1;
		else if (m_fDebugBotTime < gpGlobals->time)
		{
			CBot* pBot = &gBotGlobals.m_Bots[m_iDebugBot];

			if (!pBot->IsUsed())
				m_iDebugBot = -1;
			else
			{
				HudText hudmessage;

				/*
				void SetPosition ( float x, float y )
void SetEffect ( int effect )
void SetFadeTime ( float fadein, float fadeout )
void SetHoldTime ( float holdtime )
void SetChannel ( int channel )
void SetEffectTime ( float time )
void SayMessage  ( const char *message, edict_t *pPlayer );
void SayMessage  ( const char *message, Vector colour1, Vector colour2, edict_t *pPlayer );
void Initialise  ( void );
void SetColour1  ( Vector colours, int alpha )
void SetColour2  ( Vector colours, int alpha )
void InitMessage ( const char *message );
*/
				char message[512];
				CBotTask* pTask;

				if ((pTask = pBot->currentTask()) == nullptr)
					snprintf(message, sizeof(message), "Debugging Bot: \"%s\"\nNo Tasks\nWaypoint: %d, Goal: %d", pBot->m_szBotName, pBot->m_iCurrentWaypointIndex, pBot->m_iWaypointGoalIndex);
				else
				{
					snprintf(message, sizeof(message), "Debugging Bot: \"%s\"\nTask: %s\n int: %d\n float: %0.2f\nSchedule: %s\nPrev Task:%s\nPrev Failed:%s\nWaypoint: %d, Goal: %d\nLook task: %s",
						pBot->m_szBotName, pTask->getTaskDescription(), pTask->TaskInt(), pTask->TaskFloat(),
						pTask->getScheduleDescription(),
						CBotTask::_getTaskDescription(pBot->m_iLastBotTask),
						CBotTask::_getTaskDescription(pBot->m_iLastFailedTask), pBot->m_iCurrentWaypointIndex, pBot->m_iWaypointGoalIndex, pBot->getLookTaskDescription());
				}

				hudmessage.SetChannel(3);
				hudmessage.SetEffect(HUD_EFFECT_CREDITS);
				hudmessage.SetFadeTime(0, 0);
				hudmessage.SetEffectTime(1);
				hudmessage.SetPosition(0.6f, 0.1f);
				hudmessage.SetColour1(Vector(200, 200, 200), 200);
				hudmessage.SetColour2(Vector(255, 255, 255), 200);
				hudmessage.SayMessage(message, m_pPlayer);
			}

			m_fDebugBotTime = gpGlobals->time + 1.0f;
		}
	}

	if (m_pDebugEnt && m_fDebugEntTime < gpGlobals->time)
	{
		HudText hudmessage;

		/*
		void SetPosition ( float x, float y )
		void SetEffect ( int effect )
		void SetFadeTime ( float fadein, float fadeout )
		void SetHoldTime ( float holdtime )
		void SetChannel ( int channel )
		void SetEffectTime ( float time )
		void SayMessage  ( const char *message, edict_t *pPlayer );
		void SayMessage  ( const char *message, Vector colour1, Vector colour2, edict_t *pPlayer );
		void Initialise  ( void );
		void SetColour1  ( Vector colours, int alpha )
		void SetColour2  ( Vector colours, int alpha )
		void InitMessage ( const char *message );
		*/
		char message[1024];

		snprintf(message, sizeof(message), "name %s, flags %d\nhealth %0.1f, max_health %0.2f, armorvalue %0.2f\niuser1 %d, iuser2 %d\niuser3 %d, iuser4 %d\nfuser1 %0.2f, fuser2 %0.2f\nfuser3 %0.2f, fuser4 %0.2f\nvuser1 (%0.2f,%0.2f,%0.2f), vuser2 (%0.2f,%0.2f,%0.2f)\nvuser3 (%0.2f,%0.2f,%0.2f), vuser4 (%0.2f,%0.2f,%0.2f)",
			STRING(m_pDebugEnt->v.classname), m_pDebugEnt->v.flags,
			m_pDebugEnt->v.health, m_pDebugEnt->v.max_health, m_pDebugEnt->v.armorvalue,
			m_pDebugEnt->v.iuser1, m_pDebugEnt->v.iuser2,
			m_pDebugEnt->v.iuser3, m_pDebugEnt->v.iuser4,
			m_pDebugEnt->v.fuser1, m_pDebugEnt->v.fuser2,
			m_pDebugEnt->v.fuser3, m_pDebugEnt->v.fuser4,
			m_pDebugEnt->v.vuser1.x, m_pDebugEnt->v.vuser1.y, m_pDebugEnt->v.vuser1.z,
			m_pDebugEnt->v.vuser2.x, m_pDebugEnt->v.vuser2.y, m_pDebugEnt->v.vuser2.z,
			m_pDebugEnt->v.vuser3.x, m_pDebugEnt->v.vuser3.y, m_pDebugEnt->v.vuser3.z,
			m_pDebugEnt->v.vuser4.x, m_pDebugEnt->v.vuser4.y, m_pDebugEnt->v.vuser4.z);

		hudmessage.SetChannel(5);
		hudmessage.SetEffect(HUD_EFFECT_CREDITS);
		hudmessage.SetFadeTime(0, 0);
		hudmessage.SetEffectTime(1);
		hudmessage.SetPosition(0.0f, 0.1f);
		hudmessage.SetColour1(Vector(200, 200, 200), 200);
		hudmessage.SetColour2(Vector(255, 255, 255), 200);
		hudmessage.SayMessage(message, m_pPlayer);

		m_fDebugEntTime = gpGlobals->time + 1.0f;
	}

	if (m_bRecheckAuth)
	{
		CAllowedPlayer* pUser;

		pUser = gBotGlobals.m_BotUsers.GetPlayer(this);

		if (pUser)
		{
			pUser->GiveClientAccess(this);

			BotMessage(m_pPlayer, 0, "You have been authenticated");
		}

		m_bRecheckAuth = false;
	}

	/*if (m_fCheckSentryTime && m_fCheckSentryTime < gpGlobals->time)
	{
		edict_t* pent = NULL;

		m_fCheckSentryTime = 0;

		while ((pent = UTIL_FindEntityByClassname(pent, "building_sentrygun")) != NULL)
		{
			if (!ignoreSentries.IsMember(pent) && gBotGlobals.TFC_getTeamViaColorMap(pent) == m_pPlayer->v.team)
			{
				if (BotFunc_DistanceBetweenEdicts(pent, m_pPlayer) < 128)
				{
					setTFCSentry(pent);
					pent->v.iuser1 = 1;
					pent->v.euser1 = m_pPlayer;
					break;
				}
			}
		}
	}*/

	if (m_pForceGripEntity)
	{
		entvars_t* pev = &m_pPlayer->v;
		TraceResult tr;

		Vector vSrc = pev->origin + pev->view_ofs;
		Vector vEnd = vSrc + gpGlobals->v_forward * 210.0f;
		Vector vComp;
		Vector vAngles;

		float fDist;

		UTIL_MakeVectors(pev->v_angle);

		UTIL_TraceLine(vSrc, vEnd, ignore_monsters, dont_ignore_glass, m_pPlayer, &tr);

		if (tr.flFraction < 1.0f)
		{
			vComp = tr.vecEndPos - vSrc;
			fDist = vComp.Length();
			vComp = vComp / fDist;

			vEnd = vSrc + vComp * (fDist - m_pForceGripEntity->v.size.Length2D());
		}

		vComp = vSrc - vEnd;

		fDist = vComp.Length();

		UTIL_SetOrigin(&m_pForceGripEntity->v, vEnd);

		vAngles = UTIL_VecToAngles(vComp);
		UTIL_FixAngles(&vAngles);

		vAngles.z = 0;
		vAngles.x = m_pForceGripEntity->v.v_angle.x;

		m_pForceGripEntity->v.v_angle = vAngles;
		//m_pForceGripEntity->v.angles.x = -m_pForceGripEntity->v.angles.x;
		m_pForceGripEntity->v.angles = m_pForceGripEntity->v.v_angle;
		m_pForceGripEntity->v.angles.x = m_pForceGripEntity->v.v_angle.x / 3;
		m_pForceGripEntity->v.flags |= FL_FROZEN;
	}

	// not a bot
	// and has not recieved a welcome?
	if (!(m_pPlayer->v.flags & FL_FAKECLIENT))
	{
		// and has not recieved a welcome?
		if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TOOLTIPS) && !HasToolTipSent(BOT_TOOL_TIP_SERVER_WELCOME) && !HasToolTipSent(BOT_TOOL_TIP_CLIENT_WELCOME))
		{
			// joined 5 seconds ago
			if (m_fJoinServerTime + 5.0f < gpGlobals->time)
			{
				// send message

				// send special message to server player
				if (m_pPlayer == gBotGlobals.m_pListenServerEdict)
				{
					AddNewToolTip(BOT_TOOL_TIP_SERVER_WELCOME);
				}
				else
				{
					// send other message to client
					// (where to get the bot e.g.!)
					AddNewToolTip(BOT_TOOL_TIP_CLIENT_WELCOME);
				}

				switch (RANDOM_LONG(0, 4))
				{
				case 0:
					UTIL_PlaySound(m_pPlayer, "scientist/hello");
					break;
				case 1:
					UTIL_PlaySound(m_pPlayer, "scientist/hello2");
					break;
				case 2:
					UTIL_PlaySound(m_pPlayer, "scientist/greetings");
					break;
				case 3:
					UTIL_PlaySound(m_pPlayer, "scientist/greetings2");
					break;
				case 4:
					UTIL_PlaySound(m_pPlayer, "scientist/hellothere");
					break;
				}
			}
		}
		// given a welcome
		else if (!HasToolTipSent(BOT_TOOL_TIP_CREATE_SQUAD) && m_pPlayer->v.flags & FL_ONGROUND)
		{
			if (gBotGlobals.m_iNumBots > 1)
			{
				// joined at least 30 seconds ago
				if (m_fJoinServerTime + 30.0f < gpGlobals->time)
				{
					AddNewToolTip(BOT_TOOL_TIP_CREATE_SQUAD);

					if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_ENABLE_BOTCAM))
						AddNewToolTip(BOT_TOOL_TIP_BOTCAM_HELP);
				}
			}
		}

		if (gBotGlobals.IsNS())
		{
			if (EntityIsCommander(m_pPlayer))
			{
				AddNewToolTip(BOT_TOOL_TIP_COMMANDER_WELCOME);
				AddNewToolTip(BOT_TOOL_TIP_COMMANDER_SQUAD);
				AddNewToolTip(BOT_TOOL_TIP_COMMANDER_SQUAD2);
			}
		}
	}

	if (hasCmd(CLIENT_CMD_PROJ_REPEL))
	{
		edict_t* pEntity = nullptr;

		Vector v_other; //Not used? [APG]RoboCop[CL]
		Vector v_comp;
		Vector v_origin = m_pPlayer->v.origin - Vector(0, 0, m_pPlayer->v.size.z * 0.5f);
		Vector v_original_vel;

		while ((pEntity = UTIL_FindEntityInSphere(pEntity, m_pPlayer->v.origin, m_pPlayer->v.size.Length() * 1.1f)) != nullptr)
		{
			if (pEntity == m_pPlayer)
				continue;
			if (pEntity->v.owner == m_pPlayer)
				continue;
			if (!ENTINDEX(pEntity))
				continue;
			if (pEntity->v.flags & FL_WORLDBRUSH)
				continue;

			if (BotFunc_EntityIsMoving(&pEntity->v))
			{
				v_original_vel = pEntity->v.velocity;
				v_comp = EntityOrigin(pEntity) - v_origin;
				pEntity->v.velocity = v_comp.Normalize() * v_original_vel.Length();

				//v_other = CrossProduct(v_comp.Normalize(),Vector(0,0,1));

				//pEntity->v.velocity = CrossProduct(v_comp,v_other);
			}
		}
	}

	// Waypoints ON???
	if (m_bWaypointOn && m_fWaypointDisplayTime < gpGlobals->time)
	{
		int iCurrentWaypoint;

		edict_t* pPlayer;

		Vector vOrigin;

		/////////////////////////////////////////////////////////////////
		// GET ALL INFO NEEDED...
		m_fWaypointDisplayTime = gpGlobals->time + 1.0f;

		pPlayer = GetPlayer();

		vOrigin = pPlayer->v.origin;

		iCurrentWaypoint = m_iCurrentWaypoint;
		/////////////////////////////////////////////////////////////////
		// DRAW WAYPOINTS
		WaypointLocations.DrawWaypoints(pPlayer, vOrigin, 600.0f);
		/////////////////////////////////////////////////////////////////

		if (m_bWaypointPathsOn)
		{
			iCurrentWaypoint = WaypointLocations.NearestWaypoint(vOrigin, BOT_WAYPOINT_TOUCH_DIST, -1);

			if (iCurrentWaypoint != -1)
			{
				m_iCurrentWaypoint = iCurrentWaypoint;

				int n;
				// check if path waypointing is on...

				PATH* p;

				// Copied from RedFox's FoXBot and adapted for RCBot
				// reverse paths: draw a yellow beam from any waypoint whose path
				// leads to the one the player is standing on. Render as two
				// segments with a symmetric gap in the middle so the dashed look
				// reads as "incoming" without overlapping the outgoing whites.
				// [APG]RoboCop[CL]
				for (int ii = 0; ii < num_waypoints; ii++)
				{
					if ((waypoints[iCurrentWaypoint].origin - waypoints[ii].origin).Length() >= 800.0f)
						continue;

					p = paths[ii];

					while (p != nullptr)
					{
						n = 0;

						while (n < MAX_PATH_INDEX)
						{
							if (p->index[n] == iCurrentWaypoint)
							{
								// raised toward the waypoint centre (small drop only),
								// continuous from A to B
								Vector v_src = waypoints[ii].origin - Vector(0, 0, 4);
								Vector v_dest = waypoints[iCurrentWaypoint].origin - Vector(0, 0, 4);
								WaypointDrawBeam(pPlayer, v_src, v_dest, 10, 2, 200, 200, 0, 200, 10);
							}

							n++;
						}

						p = p->next;
					}
				}

				p = paths[iCurrentWaypoint];

				while (p != nullptr)
				{
					n = 0;

					while (n < MAX_PATH_INDEX)
					{
						if (p->index[n] != -1)
						{
							// Code copied from RedFox's FoXBot and adapted for RCBot [APG]RoboCop[CL]
							// draw a white line to this index's waypoint, raised
							// above the centre so the yellow incoming beam has
							// clear vertical separation
							Vector v_white_src = waypoints[iCurrentWaypoint].origin + Vector(0, 0, 16);
							Vector v_white_dest = waypoints[p->index[n]].origin + Vector(0, 0, 16);
							WaypointDrawBeam(pPlayer, v_white_src, v_white_dest, 10, 2, 250, 250, 250, 200, 10);
						}

						n++;
					}

					p = p->next;  // go to next node in linked list
				}
			}
		}
	}

	if (IsAutoWaypointOn())
	{
		// save what has been learned every 10 seconds
		s_bAutoWptDirty = true;
		if (s_fAutoWptSave > gpGlobals->time + 10.0f)
			s_fAutoWptSave = 0.0f; // new map, the clock restarted
		if (s_fAutoWptSave < gpGlobals->time)
		{
			s_fAutoWptSave = gpGlobals->time + 10.0f;
			AutoWaypointSave();
		}

		// points and links only from walking: no jumps, no ducking (navbot.cpp)
		NavHumanFrame(m_pPlayer);
	}

	m_Tooltips.Think(m_pPlayer);
}

void CClient::FreeGlobalMemory()
{
	delete m_vTeleportVector;

	m_vTeleportVector = nullptr;
	m_Tooltips.Clear();

	std::memset(this, 0, sizeof(CClient));
}

void CClient::AddNewToolTip(const eToolTip iToolTip)
{
	if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_TOOLTIPS))
		return; // tooltips switched off

	// only send if haven't sent it before
	if (!HasToolTipSent(iToolTip))
	{
		// update send state
		ToolTipSent(iToolTip);

		// don't send to bots
		if (m_pPlayer->v.flags & FL_FAKECLIENT)
			return;

		// add tool tip to queue
		m_Tooltips.Add(iToolTip);
	}
}

void CPendingToolTips::Think(edict_t* pPlayer)
{
	if (!m_Tooltips.IsEmpty())
	{
		if (m_fNextTime < gpGlobals->time)
		{
			const eToolTip theTip = m_Tooltips.GetFrontInfo();

			gBotGlobals.SayToolTip(pPlayer, theTip);

			m_Tooltips.RemoveFront();

			m_fNextTime = gpGlobals->time + 20.0f;
		}
	}
}

void CClient::setSteamID()
{
	if (m_pPlayer)
	{
		const char* steamid = (*g_engfuncs.pfnGetPlayerAuthId)(m_pPlayer);

		if (steamid && *steamid)
		{
			std::strncpy(m_szSteamId, steamid, STEAM_ID_LEN - 1);
			m_szSteamId[STEAM_ID_LEN - 1] = 0;
		}
	}
}

void CClient::checkBuiltSentry()
{
	m_fCheckSentryTime = gpGlobals->time + 0.1f;
}

void CClient::clearIgnoreSentries()
{
	ignoreSentries.Clear();
}

void CClient::addIgnoreSentry(edict_t* pEdict)
{
	ignoreSentries.Add(pEdict);
}

CClient* CClients::ClientConnected(edict_t* pPlayer)
{
	// Find a free client spot

	/*int i = 0;

	while ( (i < MAX_PLAYERS) && m_Clients[i].IsUsed() )
		i++;*/

	//	gBotGlobals.m_iNumClients ++;

	if (const int i = ENTINDEX(pPlayer) - 1; i >= 0 && i < MAX_PLAYERS)
	{
		CClient* pClient = GetClientByIndex(i);

		gBotGlobals.m_iJoiningClients[i] = 0;

		CBotCam::TuneOff(pPlayer);

		pClient->SetEdict(pPlayer);
		pClient->setSteamID();

		pClient->m_fJoinServerTime = gpGlobals->time;

		const int iPlayerRepId = GetPlayerRepId(STRING(pPlayer->v.netname));

		pClient->UpdatePlayerRepId(iPlayerRepId);

		if ( gBotGlobals.IsConfigSettingOn(BOT_CONFIG_AUTOWAYPOINT_HUMANS) )
		{
			if ( !(pPlayer->v.flags & FL_FAKECLIENT) )
				pClient->AutoWaypoint(1);
		}

		for (CBot& m_Bot : gBotGlobals.m_Bots)
		{
			CBot* pBot = &m_Bot;

			if (!pBot->m_bIsUsed || !pBot->m_pEdict)
				continue;
			if (pBot->m_pEdict == pPlayer)
				continue;
			if (pBot->m_iRespawnState != RESPAWN_IDLE)
				continue;

			pBot->m_Profile.m_Rep.AddLoadRep(pBot->m_Profile.m_iProfileId, iPlayerRepId);
		}

		if (const CAllowedPlayer* pUser = gBotGlobals.m_BotUsers.GetPlayer(pClient))
		{
			pUser->GiveClientAccess(pClient);
			BotMessage(pPlayer, 0, "You have been authenticated");
		}
		else
		{
			if (!IS_DEDICATED_SERVER())
			{
				if (gBotGlobals.m_pListenServerEdict == nullptr)
				{
					gBotGlobals.m_pListenServerEdict = pPlayer;
					pClient->SetAccessLevel(10);
				}
			}
		}

		return pClient;
	}
	BugMessage(pPlayer, "Could not allocate client space for %s", STRING(pPlayer->v.netname));

	return nullptr;
}

void CClients::ClientDisconnected(edict_t* pPlayer)
{
	//	gBotGlobals.m_iNumClients --;
	//	gBotGlobals.m_iJoiningClients --;

		//BotMessage(NULL,0,"Client left, number of clients = %d",UTIL_GetNumClients());

	if (CClient* pClient = GetClientByEdict(pPlayer))
	{
		ClientDisconnected(pClient);
	}
	else
	{
		BugMessage(pPlayer, "Could not find %s in list of clients, may be caused by a player that hasn't connected properly", STRING(pPlayer->v.netname));
	}
}

CClient* CClients::GetClientByRepId(const int iRepId)
{
	for (CClient& m_Client : m_Clients)
	{
		CClient* pClient = &m_Client;

		if (pClient->IsUsed())
		{
			if (pClient->GetPlayerRepId() == iRepId)
				return pClient;
		}
	}

	return nullptr;
}

void CClients::ClientDisconnected(CClient* pClient)
{
	const int iPlayerRepId = pClient->GetPlayerRepId();

	edict_t* pPlayer = pClient->GetPlayer();

	int iPlayerIndex = -1;

	////////////////////
	// squad leave fix

	// if leader of a squad, change the leader
	if (CBotSquad* pSquad = gBotGlobals.m_Squads.FindSquadByLeader(pPlayer))
	{
		gBotGlobals.m_Squads.ChangeLeader(pSquad);
	}
	////////////////////

	if (pPlayer != nullptr)
		iPlayerIndex = ENTINDEX(pPlayer) - 1;

	if (pPlayer == gBotGlobals.m_pListenServerEdict)
		gBotGlobals.m_pListenServerEdict = nullptr;

	// give a few seconds before adding more bots.
	gBotGlobals.m_fBotRejoinTime = gpGlobals->time + 5.0f;

	const bool RemoveGreeting = iPlayerIndex >= 0 && iPlayerIndex < MAX_PLAYERS;

	if (iPlayerRepId >= 0)
	{
		for (CBot& m_Bot : gBotGlobals.m_Bots)
		{
			CBot* pBot = &m_Bot;

			if (!pBot->m_bIsUsed || !pBot->m_pEdict)
				continue;

			pBot->m_Profile.m_Rep.RemoveSaveRep(pBot->m_Profile.m_iProfileId, iPlayerRepId);

			if (RemoveGreeting)
				pBot->m_iSaidGreetingsTo &= ~(1u << iPlayerIndex);
		}
	}

	pClient->RemoveTeleportVector();

	pClient->Init();
}