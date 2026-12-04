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

#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include <string.h>

#include "rcr/shotgun/cl_hud.h"
#include "hud/weapon_hud.h"
#include <stdio.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"

static HSPRITE s_hSci, s_hRunner;

void Shotgun_LoadBadge( const char *pszDir )
{
	s_hSci = s_hRunner = 0;
	if ( !pszDir )
		return;
	char szPath[64];
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_shotgun_sci.spr", pszDir );
	s_hSci = SPR_Load( szPath );
	snprintf( szPath, sizeof( szPath ), "sprites/%s/hud_shotgun_runner.spr", pszDir );
	s_hRunner = SPR_Load( szPath );
}

int Shotgun_Badge( bool bPowerUp )
{
	return bPowerUp ? s_hRunner : s_hSci;
}

static int ShotgunClip( void )
{
	const WEAPON *pHeld = gHUD.m_Ammo.Held();
	return ( pHeld && !strcmp( pHeld->szName, "weapon_shotgun" ) ) ? pHeld->iClip : -1;
}

static float s_flCrateStart = -100.0f;

void HUD_StartCrateCharge( void )
{
	s_flCrateStart = gEngfuncs.GetClientTime();
}

float HUD_CrateCharge( void )
{
	const float t = gEngfuncs.GetClientTime() - s_flCrateStart;
	if ( t < 0.0f || t >= 2.0f || gHUD.m_Health.m_iHealth <= 0 || ShotgunClip() < 0 )
		return -1.0f;
	return t / 2.0f;
}

int HUD_ShotgunLamps( void )
{
	const float f = HUD_CrateCharge();
	const int n   = f >= 0.0f ? 1 + (int)( f * 6.0f ) : ShotgunClip();
	return n < 0 ? 0 : ( n > 6 ? 6 : n );
}

int HUD_HasPowerUp( void );
extern engine_studio_api_t IEngineStudio;

void Shotgun_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
	if ( strcmp( pszPart, "rl_sgpwr" ) )
		return;
	float flLevel = 1.0f;
	if ( pEntity == gEngfuncs.GetViewModel() && HUD_HasPowerUp() )
		flLevel = 0.35f + 0.65f * ( 0.5f + 0.5f * cosf( fmodf( gEngfuncs.GetClientTime(), 2.0f ) * (float)M_PI ) );
	static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
	alight_t light;
	light.ambientlight = (int)( 255.0f * flLevel );
	light.shadelight = 0;
	light.color[0] = light.color[1] = light.color[2] = 1.0f;
	light.plightvec = s_vecDown;
	IEngineStudio.StudioSetupLighting( &light );
}

static WeaponHud s_hud( "weapon_shotgun", "v_shotgun", NULL, NULL, Shotgun_ViewModel, Shotgun_LoadBadge, Shotgun_Badge, "hud_shotgun_right_0", "hud_shotgun_right_1", "hud_shotgun_lr" );
