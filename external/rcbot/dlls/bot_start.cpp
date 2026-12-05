
#include "extdll.h"
#include "util.h"
#include "cbase.h"

#include "bot.h"
#include "bot_weapons.h"

extern int mod_id;
extern edict_t *pent_info_ctfdetect;

extern int max_team_players[4];
extern int team_class_limits[4];
extern int max_teams;


void BotStartGame( bot_t *pBot )
{
   char c_team[32];
   char c_class[32];
   char c_item[32];
   int index, count, retry_count;
   edict_t *pPlayer;
   int team;
   int class_not_allowed;

   edict_t *pEdict = pBot->pEdict;

   if (mod_id == TFC_DLL)
   {
      if ((pBot->start_action == MSG_TFC_IDLE) &&
          (pBot->create_time + 3.0 <= gpGlobals->time))
      {
         pBot->start_action = MSG_TFC_TEAM_SELECT;
      }


      if (pBot->start_action == MSG_TFC_TEAM_SELECT)
      {
         pBot->start_action = MSG_TFC_IDLE;
         pBot->create_time = gpGlobals->time;

         if ((pBot->bot_team != 1) && (pBot->bot_team != 2) &&
             (pBot->bot_team != 3) && (pBot->bot_team != 4) &&
             (pBot->bot_team != 5))
            pBot->bot_team = -1;

         if (pBot->bot_team == -1)
            pBot->bot_team = RANDOM_LONG(1, max_teams);

         retry_count = 0;

         while ((retry_count < 4) &&
                (max_team_players[pBot->bot_team-1] > 0))
         {
            count = 0;

            for (index = 1; index <= gpGlobals->maxClients; index++)
            {
               pPlayer = INDEXENT(index);

               if (pPlayer && !pPlayer->free)
               {
                  if (UTIL_GetTeam(pPlayer) == (pBot->bot_team - 1))
                     count++;
               }
            }

            if (count < max_team_players[pBot->bot_team-1])
               break;
            else
            {
               pBot->bot_team++;

               if (pBot->bot_team > max_teams)
                  pBot->bot_team = 1;

               retry_count++;
            }
         }

         if (pBot->bot_team == 1)
            strcpy(c_team, "1");
         else if (pBot->bot_team == 2)
            strcpy(c_team, "2");
         else if (pBot->bot_team == 3)
            strcpy(c_team, "3");
         else if (pBot->bot_team == 4)
            strcpy(c_team, "4");
         else
            strcpy(c_team, "5");

         FakeClientCommand(pEdict, "jointeam", c_team, NULL);

         return;
      }

      if (pBot->start_action == MSG_TFC_CLASS_SELECT)
      {
         pBot->start_action = MSG_TFC_IDLE;
         pBot->create_time = gpGlobals->time;

         if ((pBot->bot_class < 0) || (pBot->bot_class > 10))
            pBot->bot_class = -1;

         if (pBot->bot_class == -1)
            pBot->bot_class = RANDOM_LONG(1, 10);

         team = UTIL_GetTeam(pEdict);

         if (team_class_limits[team] == -1)
         {
            pBot->bot_class = 0;
         }
         else
         {
            if (pBot->bot_class == 10)
               class_not_allowed = team_class_limits[team] & (1<<7);
            else if (pBot->bot_class <= 7)
               class_not_allowed = team_class_limits[team] & (1<<(pBot->bot_class-1));
            else
               class_not_allowed = team_class_limits[team] & (1<<(pBot->bot_class));

            while (class_not_allowed)
            {
               pBot->bot_class = RANDOM_LONG(1, 10);

               if (pBot->bot_class == 10)
                  class_not_allowed = team_class_limits[team] & (1<<7);
               else if (pBot->bot_class <= 7)
                  class_not_allowed = team_class_limits[team] & (1<<(pBot->bot_class-1));
               else
                  class_not_allowed = team_class_limits[team] & (1<<(pBot->bot_class));
            }
         }

         if (pBot->bot_class == 0)
            strcpy(c_class, "civilian");
         else if (pBot->bot_class == 1)
            strcpy(c_class, "scout");
         else if (pBot->bot_class == 2)
            strcpy(c_class, "sniper");
         else if (pBot->bot_class == 3)
            strcpy(c_class, "soldier");
         else if (pBot->bot_class == 4)
            strcpy(c_class, "demoman");
         else if (pBot->bot_class == 5)
            strcpy(c_class, "medic");
         else if (pBot->bot_class == 6)
            strcpy(c_class, "hwguy");
         else if (pBot->bot_class == 7)
            strcpy(c_class, "pyro");
         else if (pBot->bot_class == 8)
            strcpy(c_class, "spy");
         else if (pBot->bot_class == 9)
            strcpy(c_class, "engineer");
         else
            strcpy(c_class, "randompc");

         FakeClientCommand(pEdict, c_class, NULL, NULL);

         pBot->not_started = 0;

         return;
      }
   }
   else if (mod_id == CSTRIKE_DLL)
   {

      if (pBot->start_action == MSG_CS_TEAM_SELECT)
      {
         pBot->start_action = MSG_CS_IDLE;

         if ((pBot->bot_team != 1) && (pBot->bot_team != 2) &&
             (pBot->bot_team != 5))
            pBot->bot_team = -1;

         if (pBot->bot_team == -1)
            pBot->bot_team = RANDOM_LONG(1, 2);

         if (pBot->bot_team == 1)
            strcpy(c_team, "1");
         else if (pBot->bot_team == 2)
            strcpy(c_team, "2");
         else
            strcpy(c_team, "5");

         FakeClientCommand(pEdict, "menuselect", c_team, NULL);

         return;
      }

      if (pBot->start_action == MSG_CS_CT_SELECT)
      {
         pBot->start_action = MSG_CS_IDLE;

         if ((pBot->bot_class < 1) || (pBot->bot_class > 4))
            pBot->bot_class = -1;

         if (pBot->bot_class == -1)
            pBot->bot_class = RANDOM_LONG(1, 4);

         if (pBot->bot_class == 1)
            strcpy(c_class, "1");
         else if (pBot->bot_class == 2)
            strcpy(c_class, "2");
         else if (pBot->bot_class == 3)
            strcpy(c_class, "3");
         else if (pBot->bot_class == 4)
            strcpy(c_class, "4");
         else
            strcpy(c_class, "5");

         FakeClientCommand(pEdict, "menuselect", c_class, NULL);

         pBot->not_started = 0;

         return;
      }

      if (pBot->start_action == MSG_CS_T_SELECT)
      {
         pBot->start_action = MSG_CS_IDLE;

         if ((pBot->bot_class < 1) || (pBot->bot_class > 4))
            pBot->bot_class = -1;

         if (pBot->bot_class == -1)
            pBot->bot_class = RANDOM_LONG(1, 4);

         if (pBot->bot_class == 1)
            strcpy(c_class, "1");
         else if (pBot->bot_class == 2)
            strcpy(c_class, "2");
         else if (pBot->bot_class == 3)
            strcpy(c_class, "3");
         else if (pBot->bot_class == 4)
            strcpy(c_class, "4");
         else
            strcpy(c_class, "5");

         FakeClientCommand(pEdict, "menuselect", c_class, NULL);

         pBot->not_started = 0;

         return;
      }
   }
   else if ((mod_id == GEARBOX_DLL) && (pent_info_ctfdetect != NULL))
   {

      if (pBot->start_action == MSG_OPFOR_TEAM_SELECT)
      {
         pBot->start_action = MSG_OPFOR_IDLE;

         if ((pBot->bot_team != 1) && (pBot->bot_team != 2) &&
             (pBot->bot_team != 3))
            pBot->bot_team = -1;

         if (pBot->bot_team == -1)
            pBot->bot_team = RANDOM_LONG(1, 2);

         if (pBot->bot_team == 1)
            strcpy(c_team, "1");
         else if (pBot->bot_team == 2)
            strcpy(c_team, "2");
         else
            strcpy(c_team, "3");

         FakeClientCommand(pEdict, "jointeam", c_team, NULL);

         return;
      }

      if (pBot->start_action == MSG_OPFOR_CLASS_SELECT)
      {
         pBot->start_action = MSG_OPFOR_IDLE;

         if ((pBot->bot_class < 0) || (pBot->bot_class > 10))
            pBot->bot_class = -1;

         if (pBot->bot_class == -1)
            pBot->bot_class = RANDOM_LONG(1, 10);

         if (pBot->bot_class == 1)
            strcpy(c_class, "1");
         else if (pBot->bot_class == 2)
            strcpy(c_class, "2");
         else if (pBot->bot_class == 3)
            strcpy(c_class, "3");
         else if (pBot->bot_class == 4)
            strcpy(c_class, "4");
         else if (pBot->bot_class == 5)
            strcpy(c_class, "5");
         else if (pBot->bot_class == 6)
            strcpy(c_class, "6");
         else
            strcpy(c_class, "7");

         FakeClientCommand(pEdict, "selectchar", c_class, NULL);

         pBot->not_started = 0;

         return;
      }
   }
   else if (mod_id == FRONTLINE_DLL)
   {

      if (pBot->start_action == MSG_FLF_TEAM_SELECT)
      {
         pBot->start_action = MSG_FLF_IDLE;

         if ((pBot->bot_team != 1) && (pBot->bot_team != 2) &&
             (pBot->bot_team != 5))
            pBot->bot_team = -1;

         if (pBot->bot_team == -1)
            pBot->bot_team = RANDOM_LONG(1, 2);

         if (pBot->bot_team == 1)
            strcpy(c_team, "1");
         else if (pBot->bot_team == 2)
            strcpy(c_team, "2");
         else
            strcpy(c_team, "5");

         FakeClientCommand(pEdict, "jointeam", c_team, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_CLASS_SELECT)
      {
         pBot->start_action = MSG_FLF_IDLE;

         team = UTIL_GetTeam(pEdict);

         if (team == 0)
         {
            if ((pBot->bot_class < 0) || (pBot->bot_class > 3))
               pBot->bot_class = -1;

            if (pBot->bot_class == -1)
               pBot->bot_class = RANDOM_LONG(1, 3);

            if (pBot->bot_class == 1)
               strcpy(c_class, "rebelsrecon");
            else if (pBot->bot_class == 2)
               strcpy(c_class, "rebelsassault");
            else
               strcpy(c_class, "rebelssupport");
         }
         else
         {
            if ((pBot->bot_class < 0) || (pBot->bot_class > 3))
               pBot->bot_class = -1;

            if (pBot->bot_class == -1)
               pBot->bot_class = RANDOM_LONG(1, 3);

            if (pBot->bot_class == 1)
               strcpy(c_class, "commandosrecon");
            else if (pBot->bot_class == 2)
               strcpy(c_class, "commandosassault");
            else
               strcpy(c_class, "commandossupport");
         }

         FakeClientCommand(pEdict, c_class, NULL, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_PISTOL_SELECT)
      {
         int prim_weapon_group, sec_weapon_group;

         pBot->start_action = MSG_FLF_IDLE;

         int flf_class = UTIL_GetClass(pEdict);

         if (flf_class == 0)
         {
            prim_weapon_group = RANDOM_LONG(1, 3);

            if (prim_weapon_group == 1)
               pBot->primary_weapon = FLF_WEAPON_SPAS12;
            else if (prim_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->primary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->primary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->primary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->primary_weapon = FLF_WEAPON_UMP45;
            }
            else
            {
               pBot->primary_weapon = FLF_WEAPON_MSG90;
            }

            if (prim_weapon_group == 1)
               sec_weapon_group = RANDOM_LONG(2, 3);
            else if (prim_weapon_group == 3)
               sec_weapon_group = RANDOM_LONG(1, 2);
            else
            {
               if (RANDOM_LONG(1, 100) <= 50)
                  sec_weapon_group = 1;
               else
                  sec_weapon_group = 3;
            }

            if (sec_weapon_group == 1)
               pBot->secondary_weapon = FLF_WEAPON_SPAS12;
            else if (sec_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->secondary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->secondary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->secondary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->secondary_weapon = FLF_WEAPON_UMP45;
            }
            else
            {
               pBot->secondary_weapon = FLF_WEAPON_MSG90;
            }
         }
         else if (flf_class == 1)
         {
            prim_weapon_group = RANDOM_LONG(1, 3);

            if (prim_weapon_group == 1)
               pBot->primary_weapon = FLF_WEAPON_SPAS12;
            else if (prim_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->primary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->primary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->primary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->primary_weapon = FLF_WEAPON_UMP45;
            }
            else
            {
               int weapon = RANDOM_LONG(1, 3);

               if (weapon == 1)
                  pBot->primary_weapon = FLF_WEAPON_M4;
               else if (weapon == 2)
                  pBot->primary_weapon = FLF_WEAPON_FAMAS;
               else
                  pBot->primary_weapon = FLF_WEAPON_AK5;
            }

            if (prim_weapon_group == 1)
               sec_weapon_group = RANDOM_LONG(2, 3);
            else if (prim_weapon_group == 2)
            {
               if (RANDOM_LONG(1, 100) <= 50)
                  sec_weapon_group = 1;
               else
                  sec_weapon_group = 3;
            }
            else
               sec_weapon_group = RANDOM_LONG(1, 2);

            if (sec_weapon_group == 1)
               pBot->secondary_weapon = FLF_WEAPON_SPAS12;
            else if (sec_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->secondary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->secondary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->secondary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->secondary_weapon = FLF_WEAPON_UMP45;
            }
            else
            {
               int weapon = RANDOM_LONG(1, 3);

               if (weapon == 1)
                  pBot->secondary_weapon = FLF_WEAPON_M4;
               else if (weapon == 2)
                  pBot->secondary_weapon = FLF_WEAPON_FAMAS;
               else
                  pBot->secondary_weapon = FLF_WEAPON_AK5;
            }
         }
         else
         {
            prim_weapon_group = RANDOM_LONG(1, 3);

            if (prim_weapon_group == 1)
               pBot->primary_weapon = FLF_WEAPON_SPAS12;
            else if (prim_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->primary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->primary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->primary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->primary_weapon = FLF_WEAPON_UMP45;
            }
            else if (prim_weapon_group == 3)
            {
               if (RANDOM_LONG(1, 100) <= 50)
               {
                  int weapon = RANDOM_LONG(1, 3);

                  if (weapon == 1)
                     pBot->primary_weapon = FLF_WEAPON_M4;
                  else if (weapon == 2)
                     pBot->primary_weapon = FLF_WEAPON_FAMAS;
                  else
                     pBot->primary_weapon = FLF_WEAPON_AK5;
               }
               else
               {
                  pBot->primary_weapon = FLF_WEAPON_HK21;
               }
            }

            if (prim_weapon_group == 1)
               sec_weapon_group = RANDOM_LONG(2, 3);
            else if (prim_weapon_group == 2)
            {
               if (RANDOM_LONG(1, 100) <= 50)
                  sec_weapon_group = 1;
               else
                  sec_weapon_group = 3;
            }
            else
               sec_weapon_group = RANDOM_LONG(1, 2);

            if (sec_weapon_group == 1)
               pBot->secondary_weapon = FLF_WEAPON_SPAS12;
            else if (sec_weapon_group == 2)
            {
               int weapon = RANDOM_LONG(1, 4);

               if (weapon == 1)
                  pBot->secondary_weapon = FLF_WEAPON_MP5A2;
               else if (weapon == 2)
                  pBot->secondary_weapon = FLF_WEAPON_MP5SD;
               else if (weapon == 3)
                  pBot->secondary_weapon = FLF_WEAPON_MAC10;
               else
                  pBot->secondary_weapon = FLF_WEAPON_UMP45;
            }
            else if (sec_weapon_group == 3)
            {
               if (RANDOM_LONG(1, 100) <= 50)
               {
                  int weapon = RANDOM_LONG(1, 3);

                  if (weapon == 1)
                     pBot->secondary_weapon = FLF_WEAPON_M4;
                  else if (weapon == 2)
                     pBot->secondary_weapon = FLF_WEAPON_FAMAS;
                  else
                     pBot->secondary_weapon = FLF_WEAPON_AK5;
               }
               else
               {
                  pBot->secondary_weapon = FLF_WEAPON_HK21;
               }
            }
         }

         int pistol = RANDOM_LONG(1, 2);

         if (pistol == 1)
            strcpy(c_item, "26");
         else
            strcpy(c_item, "23");

         FakeClientCommand(pEdict, "pistols", c_item, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_WEAPON_SELECT)
      {
         int weapon_class;

         pBot->start_action = MSG_FLF_IDLE;

         if (pBot->primary_weapon)
            weapon_class = pBot->primary_weapon;
         else
            weapon_class = pBot->secondary_weapon;

         if (weapon_class == FLF_WEAPON_SPAS12)
            strcpy(c_item, "shotgun");
         else if ((weapon_class == FLF_WEAPON_MP5A2) ||
                  (weapon_class == FLF_WEAPON_MP5SD) ||
                  (weapon_class == FLF_WEAPON_MAC10) ||
                  (weapon_class == FLF_WEAPON_UMP45))
            strcpy(c_item, "submachine");
         else if ((weapon_class == FLF_WEAPON_M4) ||
                  (weapon_class == FLF_WEAPON_FAMAS) ||
                  (weapon_class == FLF_WEAPON_AK5) ||
                  (weapon_class == FLF_WEAPON_MSG90))
            strcpy(c_item, "rifles");
         else
            strcpy(c_item, "heavyweapons");

         FakeClientCommand(pEdict, "wpnclass", c_item, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_SHOTGUN_SELECT)
      {
         int weapon_class;

         pBot->start_action = MSG_FLF_IDLE;

         if (pBot->primary_weapon)
         {
            weapon_class = pBot->primary_weapon;
            pBot->primary_weapon = 0;
         }
         else
         {
            weapon_class = pBot->secondary_weapon;

            pBot->not_started = 0;
         }

         sprintf(c_item, "%d", weapon_class);

         FakeClientCommand(pEdict, "shotgun", c_item, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_SUBMACHINE_SELECT)
      {
         int weapon_class;

         pBot->start_action = MSG_FLF_IDLE;

         if (pBot->primary_weapon)
         {
            weapon_class = pBot->primary_weapon;
            pBot->primary_weapon = 0;
         }
         else
         {
            weapon_class = pBot->secondary_weapon;

            pBot->not_started = 0;
         }

         sprintf(c_item, "%d", weapon_class);

         FakeClientCommand(pEdict, "submach", c_item, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_RIFLE_SELECT)
      {
         int weapon_class;

         pBot->start_action = MSG_FLF_IDLE;

         if (pBot->primary_weapon)
         {
            weapon_class = pBot->primary_weapon;
            pBot->primary_weapon = 0;
         }
         else
         {
            weapon_class = pBot->secondary_weapon;

            pBot->not_started = 0;
         }

         sprintf(c_item, "%d", weapon_class);

         FakeClientCommand(pEdict, "rifles", c_item, NULL);

         return;
      }

      if (pBot->start_action == MSG_FLF_HEAVYWEAPONS_SELECT)
      {
         int weapon_class;

         pBot->start_action = MSG_FLF_IDLE;

         if (pBot->primary_weapon)
         {
            weapon_class = pBot->primary_weapon;
            pBot->primary_weapon = 0;
         }
         else
         {
            weapon_class = pBot->secondary_weapon;

            pBot->not_started = 0;
         }

         sprintf(c_item, "%d", weapon_class);

         FakeClientCommand(pEdict, "heavyweapons", c_item, NULL);

         return;
      }

   }
   else
   {
      pBot->not_started = 0;
   }
}

