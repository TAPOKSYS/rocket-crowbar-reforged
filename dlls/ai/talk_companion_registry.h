/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/

#pragma once

#include <string>
#include <vector>

class TalkCompanionRegistry
{
  public:
	static void Register( const char *pszClassname );

	static bool Unregister( const char *pszClassname );

	static bool IsRegistered( const char *pszClassname );

	static int GetCompanionCount();

	static const char *GetCompanion( int index );

	static const std::vector<std::string> &GetCompanions();

	static void Clear();

	static void ResetToDefaults();
};

#define REGISTER_TALK_COMPANION( entityName )                                 \
	static struct TalkCompanionAutoReg_##entityName                           \
	{                                                                         \
		TalkCompanionAutoReg_##entityName()                                   \
		{                                                                     \
			TalkCompanionRegistry::Register( #entityName );                   \
		}                                                                     \
	} s_autoRegTalkCompanion_##entityName;
