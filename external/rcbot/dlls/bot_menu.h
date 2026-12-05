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














#ifndef __BOT_MENU_H__
#define __BOT_MENU_H__

class CClient;
class CBotMenu;

typedef enum : std::uint8_t
{
	BOT_MENU_NONE = 0,
	BOT_MENU_WAYPOINT_MAIN,
	BOT_MENU_WAYPOINT_TEAM_SPEC,
	BOT_MENU_WAYPOINT_GIVE_FLAGS,
	BOT_MENU_WAYPOINT_GIVE_FLAGS2,
	BOT_MENU_WAYPOINT_GIVE_FLAGS3,
	BOT_MENU_WAYPOINT_GIVE_FLAGS4,
	BOT_MENU_WAYPOINT_GIVE_FLAGS5,
	BOT_MENU_WAYPOINT_GIVE_FLAGS6,
	BOT_MENU_WAYPOINT_EDIT_PATHS,
	BOT_MENU_WAYPOINT_CONFIRM_DELETE,
	BOT_MENU_BOT_MAIN,
	BOT_MENU_BOT_ADDBOT_TEAM,
	BOT_MENU_SQUAD,
	BOT_MENU_SQUAD_FORMATION,
	BOT_MENU_SQUAD_SPREAD,
	BOT_MENU_SQUAD_OPTIONS1,
	BOT_MENU_SQUAD_FORMATION2,
	BOT_MENU_SQUAD_MODES1,
	BOT_MENU_KICKBOT_TEAM,
	BOT_MENU_WAYPOINT_GIVE_FLAGS7,
	BOT_MENU_MAX_ITEMS
}eBotMenus;


class CBotMenuItem
{
public:

	~CBotMenuItem();

	void Init()
	{
		m_szMenuCaption = nullptr;
		m_pNextMenu = nullptr;
		m_pMenuFunction = nullptr;
	}

	CBotMenuItem()
	{
		this->Init();
	}

	CBotMenuItem(const char* szMenuCaption);

	CBotMenuItem(const char* szMenuCaption, CBotMenu* pNextMenu);

	CBotMenuItem(const char* szMenuCaption, void (*pMenuFunction)(CClient*));

	bool HasNextMenu() const
	{
		return m_pNextMenu != nullptr;
	}

	void Activate(CClient* pClient) const;

	const char* GetCaption() const
	{
		return m_szMenuCaption;
	}

private:
	char* m_szMenuCaption;

	CBotMenu* m_pNextMenu;

	void (*m_pMenuFunction)(CClient*);
};

class CBotMenu
{
public:

	~CBotMenu();

	CBotMenu()
	{
		this->InitMenu();
	}


	void DestroyMenu() const;
	void InitMenu();

	CBotMenu(const char* szCaption);

	void AddExitMenuItem(const int iMenuNum)
	{

		m_Menus[iMenuNum] = new CBotMenuItem("Exit");
	}

	void AddMenuItem(const int iMenuNum, const char* szMenuCaption, CBotMenu* pNextMenu)
	{

		m_Menus[iMenuNum] = new CBotMenuItem(szMenuCaption, pNextMenu);
	}

	void AddMenuItem(const int iMenuNum, const char* szMenuCaption, void (*m_pMenuFunction)(CClient*))
	{

		m_Menus[iMenuNum] = new CBotMenuItem(szMenuCaption, m_pMenuFunction);
	}

	void Activate(const int iMenuItem, CClient* pClient) const
	{
		if (iMenuItem < 0 || iMenuItem >= 10)
			return;

		if (m_Menus[iMenuItem])
			m_Menus[iMenuItem]->Activate(pClient);
	}

	void Render(CClient* pClient);

private:


	CBotMenuItem* m_Menus[10];

	char* m_szCaption;
};

void SetupMenus();
void BotMenu_Func_DeleteWaypoints(CClient* pClient);
void BotMenu_Func_Ladder_Waypoint(CClient* pClient);
void BotMenu_Func_Squad_Form(CClient* pClient);
void BotMenu_Func_Squad_Spread(CClient* pClient);
void BotMenu_Func_AddBotToTeam(CClient* pClient);
void BotMenu_Func_Jump_Waypoint(CClient* pClient);
void BotMenu_Func_CrouchJump_Waypoint(CClient* pClient);
void BotMenu_Func_Crouch_Waypoint(CClient* pClient);
void BotMenu_Func_Wall_Stick_Waypoint(CClient* pClient);
void BotMenu_Func_Remove_All_Paths(CClient* pClient);
void BotMenu_Func_Remove_Paths_To(CClient* pClient);
void BotMenu_Func_Remove_Paths_From(CClient* pClient);
void BotMenu_Func_Team_Waypoint(CClient* pClient);
void BotMenu_Func_Lift_Waypoint(CClient* pClient);
void BotMenu_Func_Fly_Waypoint(CClient* pClient);
void BotMenu_Func_Teleport_Waypoint(CClient* pClient);
void BotMenu_Func_Tank_Waypoint(CClient* pClient);
void BotMenu_Func_WaitLift_Waypoint(CClient* pClient);
void BotMenu_Func_EndLevel_Waypoint(CClient* pClient);
void BotMenu_Func_KickBot(CClient* pClient);
void BotMenu_Func_AddBot(CClient* pClient);
void BotMenu_Func_StayClose_Waypoint(CClient* pClient);
void BotMenu_Func_OpensLater_Waypoint(CClient* pClient);
void BotMenu_Func_HumanTower_Waypoint(CClient* pClient);
void BotMenu_Func_KickBotFromTeam(CClient* pClient);
void BotMenu_Func_Unreachable_Waypoint(CClient* pClient);
void BotMenu_Func_Squad_Leave(CClient* pClient);
void BotMenu_Func_Squad_Remove(CClient* pClient);
void BotMenu_Func_Squad_Form2(CClient* pClient);
void Bot_Menu_Important_Waypoint(CClient* pClient);
void BotMenu_Func_Squad_RemoveAllBotSquads(CClient* pClient);
void BotMenu_Func_SquadMode1(CClient* pClient);
void BotMenu_Func_Pushable_Waypoint(CClient* pClient);
void BotMenu_Func_Sci_Waypoint(CClient* pClient);
void BotMenu_Func_Barney_Waypoint(CClient* pClient);
void Bot_Menu_GrenThrow_Waypoint(CClient* pClient);
void BotMenu_CheckForLift_Waypoint(CClient* pClient);
void BotMenu_Func_Defend_Waypoint(CClient* pClient);

#endif
