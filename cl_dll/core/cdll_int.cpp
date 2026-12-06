/***
 *
 *	Copyright (c) 1999, Valve LLC. All rights reserved.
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

#include "hud/hud.h"
#include "input/mouse_log.h"
#include "cl_util.h"
#include "netadr.h"
#include "studio/studio_death_angles.h"
#undef INTERFACE_H
#include "../public/interface.h"

extern "C"
{
#include "pm_shared.h"
}

#include <string.h>
#include "hud/hud_servers.h"
#include "vgui/vgui_int.h"
#include "interface.h"

#ifdef _WIN32
#include "winsani_in.h"
#include <windows.h>
#include "winsani_out.h"
#endif
#include "Exports.h"
#
#include "tri.h"
#include "vgui/vgui_TeamFortressViewport.h"
#include "../public/interface.h"

cl_enginefunc_t gEngfuncs;
CHud gHUD;
TeamFortressViewport *gViewPort = NULL;

#include "particleman.h"
#include "rcr/buttons/cl_buttons.h"
#include "rcr/version/cl_version.h"
#include "rcr/difficulty/cl_difficulty.h"
#include "rcr/glock/cl_drips.h"
CSysModule *g_hParticleManModule = NULL;
IParticleMan *g_pParticleMan     = NULL;

void CL_LoadParticleMan( void );
void CL_UnloadParticleMan( void );

void InitInput( void );
void EV_HookEvents( void );
void IN_Commands( void );







int CL_DLLEXPORT HUD_GetHullBounds( int hullnumber, float *mins, float *maxs )
{

	int iret = 0;

	switch ( hullnumber )
	{
	case 0:
		mins = Vector( -16, -16, -36 );
		maxs = Vector( 16, 16, 36 );
		iret = 1;
		break;
	case 1:
		mins = Vector( -16, -16, -18 );
		maxs = Vector( 16, 16, 18 );
		iret = 1;
		break;
	case 2:
		mins = Vector( 0, 0, 0 );
		maxs = Vector( 0, 0, 0 );
		iret = 1;
		break;
	}

	return iret;
}








int CL_DLLEXPORT HUD_ConnectionlessPacket( const struct netadr_s *net_from, const char *args, char *response_buffer, int *response_buffer_size )
{

	int max_buffer_size = *response_buffer_size;

	*response_buffer_size = 0;

	return 0;
}

void CL_DLLEXPORT HUD_PlayerMoveInit( struct playermove_s *ppmove )
{

	PM_Init( ppmove );
}

char CL_DLLEXPORT HUD_PlayerMoveTexture( char *name )
{

	return PM_FindTextureType( name );
}

void CL_DLLEXPORT HUD_PlayerMove( struct playermove_s *ppmove, int server )
{

	PM_Move( ppmove, server );
}

int CL_DLLEXPORT Initialize( cl_enginefunc_t *pEnginefuncs, int iVersion )
{
	gEngfuncs = *pEnginefuncs;


	if ( iVersion != CLDLL_INTERFACE_VERSION )
		return 0;

	memcpy( &gEngfuncs, pEnginefuncs, sizeof( cl_enginefunc_t ) );

	EV_HookEvents();
	CL_LoadParticleMan();

	return 1;
}










int CL_DLLEXPORT HUD_VidInit( void )
{
	gHUD.VidInit();

	VGui_Startup();

	Buttons_NewMap();
	Version_NewMap();
	Difficulty_NewMap();

	return 1;
}










void CL_DLLEXPORT HUD_Init( void )
{
	InitInput();
	gHUD.Init();
	Scheme_Init();
	StudioResetDeadPlayerAngles();
}









int CL_DLLEXPORT HUD_Redraw( float time, int intermission )
{

	Buttons_Frame();

	gHUD.Redraw( time, intermission );
	Version_Draw( time, intermission );
	Difficulty_Think( intermission );
	Glock_DripsDraw( time );

	return 1;
}













int CL_DLLEXPORT HUD_UpdateClientData( client_data_t *pcldata, float flTime )
{

	IN_Commands();

	return gHUD.UpdateClientData( pcldata, flTime );
}








void CL_DLLEXPORT HUD_Reset( void )
{

	gHUD.VidInit();
}








void CL_DLLEXPORT HUD_Frame( double time )
{

	ServersThink( time );

	GetClientVoiceMgr()->Frame( time );

	IN_MouseLogFrame();
}








void CL_DLLEXPORT HUD_VoiceStatus( int entindex, qboolean bTalking )
{

	GetClientVoiceMgr()->UpdateSpeakerStatus( entindex, bTalking );
}








void CL_DLLEXPORT HUD_DirectorMessage( int iSize, void *pbuf )
{

	gHUD.m_Spectator.DirectorMessage( iSize, pbuf );
}

void CL_UnloadParticleMan( void )
{
	Sys_UnloadModule( g_hParticleManModule );

	g_pParticleMan       = NULL;
	g_hParticleManModule = NULL;
}

void CL_LoadParticleMan( void )
{
	char szPDir[512];

	if ( gEngfuncs.COM_ExpandFilename( PARTICLEMAN_DLLNAME, szPDir, sizeof( szPDir ) ) == FALSE )
	{
		g_pParticleMan       = NULL;
		g_hParticleManModule = NULL;
		return;
	}

	g_hParticleManModule                 = Sys_LoadModule( szPDir );
	CreateInterfaceFn particleManFactory = Sys_GetFactory( g_hParticleManModule );

	if ( particleManFactory == NULL )
	{
		g_pParticleMan       = NULL;
		g_hParticleManModule = NULL;
		return;
	}

	g_pParticleMan = (IParticleMan *)particleManFactory( PARTICLEMAN_INTERFACE, NULL );

	if ( g_pParticleMan )
	{
		g_pParticleMan->SetUp( &gEngfuncs );

		g_pParticleMan->AddCustomParticleClassSize( sizeof( CBaseParticle ) );
	}
}

cldll_func_dst_t *g_pcldstAddrs;

extern "C" void CL_DLLEXPORT F( void *pv )
{
	cldll_func_t *pcldll_func = (cldll_func_t *)pv;

	g_pcldstAddrs = ( (cldll_func_dst_t *)pcldll_func->pHudVidInitFunc );

	cldll_func_t cldll_func =
	    {
	        Initialize,
	        HUD_Init,
	        HUD_VidInit,
	        HUD_Redraw,
	        HUD_UpdateClientData,
	        HUD_Reset,
	        HUD_PlayerMove,
	        HUD_PlayerMoveInit,
	        HUD_PlayerMoveTexture,
	        IN_ActivateMouse,
	        IN_DeactivateMouse,
	        IN_MouseEvent,
	        IN_ClearStates,
	        IN_Accumulate,
	        CL_CreateMove,
	        CL_IsThirdPerson,
	        CL_CameraOffset,
	        KB_Find,
	        CAM_Think,
	        V_CalcRefdef,
	        HUD_AddEntity,
	        HUD_CreateEntities,
	        HUD_DrawNormalTriangles,
	        HUD_DrawTransparentTriangles,
	        HUD_StudioEvent,
	        HUD_PostRunCmd,
	        HUD_Shutdown,
	        HUD_TxferLocalOverrides,
	        HUD_ProcessPlayerState,
	        HUD_TxferPredictionData,
	        Demo_ReadBuffer,
	        HUD_ConnectionlessPacket,
	        HUD_GetHullBounds,
	        HUD_Frame,
	        HUD_Key_Event,
	        HUD_TempEntUpdate,
	        HUD_GetUserEntity,
	        HUD_VoiceStatus,
	        HUD_DirectorMessage,
	        HUD_GetStudioModelInterface,
	        HUD_ChatInputPosition,
	    };

	*pcldll_func = cldll_func;
}

#include "cl_dll/IGameClientExports.h"

class CClientExports : public IGameClientExports
{
  public:
	virtual const char *GetServerHostName()
	{



		return "";
	}

	virtual bool IsPlayerGameVoiceMuted( int playerIndex )
	{
		if ( GetClientVoiceMgr() )
			return GetClientVoiceMgr()->IsPlayerBlocked( playerIndex );
		return false;
	}

	virtual void MutePlayerGameVoice( int playerIndex )
	{
		if ( GetClientVoiceMgr() )
		{
			GetClientVoiceMgr()->SetPlayerBlockedState( playerIndex, true );
		}
	}

	virtual void UnmutePlayerGameVoice( int playerIndex )
	{
		if ( GetClientVoiceMgr() )
		{
			GetClientVoiceMgr()->SetPlayerBlockedState( playerIndex, false );
		}
	}
};

EXPOSE_SINGLE_INTERFACE( CClientExports, IGameClientExports, GAMECLIENTEXPORTS_INTERFACE_VERSION );
