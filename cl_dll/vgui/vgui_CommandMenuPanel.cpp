#include "../hud/hud.h"
#include "cl_util.h"
#include "vgui_TeamFortressViewport.h"
#include "vgui_CommandMenuPanel.h"
#include <VGUI_Button.h>

using namespace vgui;

class CException;

void CCommandMenu::AddButton( CommandButton *pButton )
{
	if ( m_iButtons >= MAX_BUTTONS )
		return;

	m_aButtons[m_iButtons] = pButton;
	m_iButtons++;
	pButton->setParent( this );
	pButton->setFont( Scheme::sf_primary3 );

	if ( m_iButtons < 10 )
	{
		pButton->setBoundKey( m_iButtons + '0' );
	}
	else if ( m_iButtons == 10 )
	{
		pButton->setBoundKey( '0' );
	}
}

void CCommandMenu::RemoveAllButtons( void )
{













	removeAllChildren();
	m_iButtons = 0;
}

bool CCommandMenu::KeyInput( int keyNum )
{
	for ( int i = 0; i < m_iButtons; i++ )
	{
		if ( !m_aButtons[i]->IsNotValid() )
		{
			if ( m_aButtons[i]->getBoundKey() == keyNum )
			{
				if ( m_aButtons[i]->GetSubMenu() )
				{
					gViewPort->SetCurrentCommandMenu( m_aButtons[i]->GetSubMenu() );
					return false;
				}
				else
				{
					m_aButtons[i]->fireActionSignal();
					return true;
				}
			}
		}
	}

	return false;
}

void CCommandMenu::ClearButtonsOfArmedState( void )
{
	for ( int i = 0; i < GetNumButtons(); i++ )
	{
		m_aButtons[i]->setArmed( false );

		if ( m_aButtons[i]->GetSubMenu() )
		{
			m_aButtons[i]->GetSubMenu()->ClearButtonsOfArmedState();
		}
	}
}

CommandButton *CCommandMenu::FindButtonWithSubmenu( CCommandMenu *pSubMenu )
{
	for ( int i = 0; i < GetNumButtons(); i++ )
	{
		if ( m_aButtons[i]->GetSubMenu() == pSubMenu )
			return m_aButtons[i];
	}

	return NULL;
}

bool CCommandMenu::RecalculateVisibles( int iYOffset, bool bHideAll )
{
	int i, iCurrentY = 0;
	int iVisibleButtons = 0;

	for ( i = 0; i < m_iButtons; i++ )
	{
		int iClass = m_aButtons[i]->GetPlayerClass();

		if ( ( iClass && iClass != g_iPlayerClass ) || ( m_aButtons[i]->IsNotValid() ) || bHideAll )
		{
			m_aButtons[i]->setVisible( false );
			if ( m_aButtons[i]->GetSubMenu() != NULL )
			{
				( m_aButtons[i]->GetSubMenu() )->RecalculateVisibles( 0, true );
			}
		}
		else
		{
			if ( m_aButtons[i]->GetSubMenu() != NULL )
			{
				if ( !( m_aButtons[i]->GetSubMenu() )->RecalculateVisibles( 0, false ) )
				{
					m_aButtons[i]->setVisible( false );
					continue;
				}
			}

			m_aButtons[i]->setVisible( true );
			iVisibleButtons++;
		}
	}

	setSize( _size[0], ( iVisibleButtons * ( m_flButtonSizeY - 1 ) ) + 1 );

	if ( iYOffset )
	{
		m_iYOffset = iYOffset;
	}

	for ( i = 0; i < m_iButtons; i++ )
	{
		if ( m_aButtons[i]->isVisible() )
		{
			if ( m_aButtons[i]->GetSubMenu() != NULL )
				( m_aButtons[i]->GetSubMenu() )->RecalculateVisibles( iCurrentY + m_iYOffset, false );


			if ( m_iDirection )
			{
				m_aButtons[i]->setPos( 0, ( iVisibleButtons - 1 ) * ( m_flButtonSizeY - 1 ) - iCurrentY );
			}
			else
			{
				m_aButtons[i]->setPos( 0, iCurrentY );
			}

			iCurrentY += ( m_flButtonSizeY - 1 );
		}
	}

	return iVisibleButtons ? true : false;
}

void CCommandMenu::RecalculatePositions( int iYOffset )
{
	int iTop;
	int iAdjust = 0;

	m_iYOffset += iYOffset;

	if ( m_iDirection )
		iTop = ScreenHeight - ( m_iYOffset + _size[1] );
	else
		iTop = m_iYOffset;

	if ( iTop < 0 )
		iTop = 0;

	int iBottom = iTop + _size[1];

	if ( iBottom > ScreenHeight )
	{
		while ( iAdjust < ( iBottom - ScreenHeight ) )
		{
			iAdjust += m_flButtonSizeY - 1;
		}

		iTop -= iAdjust;

		if ( iTop < 0 )
		{
			iAdjust -= ( 0 - iTop );
			iTop = 0;
		}
	}

	setPos( _pos[0], iTop );

	for ( int i = 0; i < m_iButtons; i++ )
		m_aButtons[i]->UpdateSubMenus( iAdjust );
}

void CCommandMenu::MakeVisible( CCommandMenu *pChildMenu )
{














	setVisible( true );
	if ( m_pParentMenu )
		m_pParentMenu->MakeVisible( this );
}

void CCommandMenu::paintBackground()
{

	if ( m_iSpectCmdMenu )
		drawSetColor( 0, 0, 0, 64 );
	else
		drawSetColor( Scheme::sc_primary3 );

	drawFilledRect( 0, 0, _size[0], _size[1] );
}

void CMenuHandler_StringCommandClassSelect::actionPerformed( Panel *panel )
{
	CMenuHandler_StringCommand::actionPerformed( panel );


#if !defined _TFC
	bool bAutoKill = CVAR_GET_FLOAT( "hud_classautokill" ) != 0;
	if ( bAutoKill && g_iPlayerClass != 0 )
		gEngfuncs.pfnClientCmd( "kill" );
#endif
}

int TeamFortressViewport::CreateCommandMenu( char *menuFile, int direction, int yOffset, bool flatDesign, float flButtonSizeX, float flButtonSizeY, int xOffset )
{

	int newIndex = m_iNumMenus;

	m_pCommandMenus[newIndex] = new CCommandMenu( NULL, direction, xOffset, yOffset, flButtonSizeX, 300 );
	m_pCommandMenus[newIndex]->setParent( this );
	m_pCommandMenus[newIndex]->setVisible( false );
	m_pCommandMenus[newIndex]->m_flButtonSizeY = flButtonSizeY;
	m_pCommandMenus[newIndex]->m_iSpectCmdMenu = direction;

	m_iNumMenus++;

	char token[1024];
	char *pfile = (char *)gEngfuncs.COM_LoadFile( menuFile, 5, NULL );
	if ( !pfile )
	{
		gEngfuncs.Con_DPrintf( "Unable to open %s\n", menuFile );
		SetCurrentCommandMenu( NULL );
		return newIndex;
	}

#ifdef _WIN32
	try
	{
#endif

		gHUD.m_TextMessage.LocaliseTextString( "#DetpackSet_For5Seconds", m_sDetpackStrings[0], MAX_BUTTON_SIZE );
		gHUD.m_TextMessage.LocaliseTextString( "#DetpackSet_For20Seconds", m_sDetpackStrings[1], MAX_BUTTON_SIZE );
		gHUD.m_TextMessage.LocaliseTextString( "#DetpackSet_For50Seconds", m_sDetpackStrings[2], MAX_BUTTON_SIZE );

		m_pCurrentCommandMenu     = m_pCommandMenus[newIndex];
		char szLastButtonText[32] = "file start";
		pfile                     = gEngfuncs.COM_ParseFile( pfile, token );
		while ( ( strlen( token ) > 0 ) && ( m_iNumMenus < MAX_MENUS ) )
		{
			while ( token[0] != '}' && ( strlen( token ) > 0 ) )
			{
				char cText[32]                  = "";
				char cBoundKey[32]              = "";
				char cCustom[32]                = "";
				static const int cCommandLength = 128;
				char cCommand[cCommandLength]   = "";
				char szMap[MAX_MAPNAME]         = "";
				int iPlayerClass                = 0;
				int iCustom                     = false;
				int iTeamOnly                   = -1;
				int iToggle                     = 0;
				int iButtonY;
				bool bGetExtraToken    = true;
				CommandButton *pButton = NULL;

				if ( !m_pCurrentCommandMenu )
				{
					gEngfuncs.Con_Printf( "Error in %s file after '%s'.\n", menuFile, szLastButtonText );
					m_iInitialized = false;
					return newIndex;
				}

				strncpy( cCustom, token, 32 );
				cCustom[31] = '\0';

				if ( !strcmp( cCustom, "CUSTOM" ) )
				{
					iCustom = true;

					pfile = gEngfuncs.COM_ParseFile( pfile, token );
				}
				else if ( !strcmp( cCustom, "MAP" ) )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
					strncpy( szMap, token, MAX_MAPNAME );
					szMap[MAX_MAPNAME - 1] = '\0';

					pfile = gEngfuncs.COM_ParseFile( pfile, token );
				}
				else if ( !strncmp( cCustom, "TEAM", 4 ) )
				{
					iTeamOnly = atoi( cCustom + 4 );

					pfile = gEngfuncs.COM_ParseFile( pfile, token );
				}
				else if ( !strncmp( cCustom, "TOGGLE", 6 ) )
				{
					iToggle = true;
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
				}
				else
				{
#ifdef _TFC
					for ( int i = 1; i <= PC_ENGINEER; i++ )
					{
						if ( !strcmp( token, sTFClasses[i] ) )
						{
							iPlayerClass = i;

							pfile = gEngfuncs.COM_ParseFile( pfile, token );
							break;
						}
					}
#endif
				}

				strncpy( cBoundKey, token, 32 );
				cText[31] = '\0';

				pfile = gEngfuncs.COM_ParseFile( pfile, token );
				CHudTextMessage::LocaliseTextString( token, cText, sizeof( cText ) );

				strncpy( szLastButtonText, cText, sizeof( szLastButtonText ) - 1 );
				szLastButtonText[sizeof( szLastButtonText ) - 1] = '\0';

				pfile = gEngfuncs.COM_ParseFile( pfile, token );
				strncpy( cCommand, token, cCommandLength );
				cCommand[cCommandLength - 1] = '\0';

				iButtonY = ( BUTTON_SIZE_Y - 1 ) * m_pCurrentCommandMenu->GetNumButtons();

				if ( iCustom )
				{
					pButton = CreateCustomButton( cText, cCommand, iButtonY );

					pfile = gEngfuncs.COM_ParseFile( pfile, token );

					if ( token[0] == '{' )
					{
						strncpy( cCommand, token, sizeof( cCommand ) - 1 );
						cCommand[sizeof( cCommand ) - 1] = '\0';
					}
					else
					{
						bGetExtraToken = false;
					}
				}
				else if ( szMap[0] != '\0' )
				{
					pButton = new MapButton( szMap, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY );
				}
				else if ( iTeamOnly != -1 )
				{
					pButton = new TeamOnlyCommandButton( iTeamOnly, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY, flatDesign );
				}
				else if ( iToggle && direction == 0 )
				{
					pButton = new ToggleCommandButton( cCommand, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY, flatDesign );
				}
				else if ( direction == 1 )
				{
					if ( iToggle )
						pButton = new SpectToggleButton( cCommand, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY, flatDesign );
					else
						pButton = new SpectButton( iPlayerClass, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY );
				}
				else
				{
					pButton = new CommandButton( iPlayerClass, cText, xOffset, iButtonY, flButtonSizeX, flButtonSizeY, flatDesign );
				}

				if ( pButton )
				{
					m_pCurrentCommandMenu->AddButton( pButton );
					pButton->setBoundKey( cBoundKey[0] );
					pButton->setParentMenu( m_pCurrentCommandMenu );

					pButton->setFont( Scheme::sf_primary3 );
				}

				if ( cCommand[0] == '{' )
				{
					if ( m_iNumMenus >= MAX_MENUS )
					{
						gEngfuncs.Con_Printf( "Too many menus in %s past '%s'\n", menuFile, szLastButtonText );
					}
					else
					{
						m_pCommandMenus[m_iNumMenus] = CreateSubMenu( pButton, m_pCurrentCommandMenu, iButtonY );
						m_pCurrentCommandMenu        = m_pCommandMenus[m_iNumMenus];
						m_iNumMenus++;
					}
				}
				else if ( !iCustom )
				{
					if ( iToggle )
						pButton->addActionSignal( new CMenuHandler_ToggleCvar( cCommand ) );
					else
						pButton->addActionSignal( new CMenuHandler_StringCommand( cCommand ) );
					pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
				}

				if ( bGetExtraToken )
				{
					pfile = gEngfuncs.COM_ParseFile( pfile, token );
				}
			}

			m_pCurrentCommandMenu = m_pCurrentCommandMenu->GetParentMenu();

			pfile = gEngfuncs.COM_ParseFile( pfile, token );
		}
#ifdef _WIN32
	}
	catch ( CException *e )
	{
		e;
		e              = NULL;
		m_iInitialized = false;
		return newIndex;
	}
#endif

	SetCurrentMenu( NULL );
	SetCurrentCommandMenu( NULL );
	gEngfuncs.COM_FreeFile( pfile );

	m_iInitialized = true;
	return newIndex;
}

CCommandMenu *TeamFortressViewport::CreateDisguiseSubmenu( CommandButton *pButton, CCommandMenu *pParentMenu, const char *commandText, int iYOffset, int iXOffset )
{
	CCommandMenu *pMenu          = CreateSubMenu( pButton, pParentMenu, iYOffset, iXOffset );
	m_pCommandMenus[m_iNumMenus] = pMenu;
	m_iNumMenus++;

#ifdef _TFC
	for ( int i = PC_SCOUT; i <= PC_ENGINEER; i++ )
	{
		CommandButton *pDisguiseButton = new CommandButton( CHudTextMessage::BufferedLocaliseTextString( sLocalisedClasses[i] ), 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );

		char sz[256];
		snprintf( sz, sizeof( sz ), "%s %d", commandText, i );
		pDisguiseButton->addActionSignal( new CMenuHandler_StringCommand( sz ) );

		pMenu->AddButton( pDisguiseButton );
	}
#endif

	return pMenu;
}

CommandButton *TeamFortressViewport::CreateCustomButton( char *pButtonText, char *pButtonName, int iYOffset )
{
	CommandButton *pButton = NULL;
	CCommandMenu *pMenu    = NULL;

	if ( !strcmp( pButtonName, "!CHANGETEAM" ) )
	{
		pButton = new CommandButton( pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );

		pMenu                        = CreateSubMenu( pButton, m_pCurrentCommandMenu, iYOffset );
		m_pCommandMenus[m_iNumMenus] = pMenu;
		m_iNumMenus++;

		for ( int i = 0; i < 4; i++ )
		{
			char sz[256];
			snprintf( sz, sizeof( sz ), "jointeam %d", i + 1 );
			m_pTeamButtons[i] = new TeamButton( i + 1, "teamname", 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
			m_pTeamButtons[i]->addActionSignal( new CMenuHandler_StringCommandWatch( sz ) );
			pMenu->AddButton( m_pTeamButtons[i] );
		}

		m_pTeamButtons[4] = new TeamButton( 5, gHUD.m_TextMessage.BufferedLocaliseTextString( "#Team_AutoAssign" ), 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		m_pTeamButtons[4]->addActionSignal( new CMenuHandler_StringCommand( "jointeam 5" ) );
		pMenu->AddButton( m_pTeamButtons[4] );

		m_pTeamButtons[5] = new SpectateButton( CHudTextMessage::BufferedLocaliseTextString( "#Menu_Spectate" ), 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, false );
		m_pTeamButtons[5]->addActionSignal( new CMenuHandler_StringCommand( "spectate" ) );
		pMenu->AddButton( m_pTeamButtons[5] );
	}
	else if ( !strcmp( pButtonName, "!CHANGECLASS" ) )
	{
		pButton = new ClassButton( -1, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, false );

		pMenu                        = CreateSubMenu( pButton, m_pCurrentCommandMenu, iYOffset );
		m_pCommandMenus[m_iNumMenus] = pMenu;
		m_iNumMenus++;

#ifdef _TFC
		for ( int i = PC_SCOUT; i <= PC_RANDOM; i++ )
		{
			char sz[256];

			CHudTextMessage::LocaliseTextString( sLocalisedClasses[i], sz, 256 );
			ClassButton *pClassButton = new ClassButton( i, sz, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, false );

			snprintf( sz, sizeof( sz ), "%s", sTFClassSelection[i] );
			pClassButton->addActionSignal( new CMenuHandler_StringCommandClassSelect( sz ) );
			pMenu->AddButton( pClassButton );
		}
#endif
	}
#ifdef _TFC
	else if ( !strcmp( pButtonName, "!MAPBRIEFING" ) )
	{
		pButton = new CommandButton( pButtonText, 0, BUTTON_SIZE_Y * m_pCurrentCommandMenu->GetNumButtons(), CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_TextWindow( MENU_MAPBRIEFING ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!CLASSDESC" ) )
	{
		pButton = new ClassButton( 0, pButtonText, 0, BUTTON_SIZE_Y * m_pCurrentCommandMenu->GetNumButtons(), CMENU_SIZE_X, BUTTON_SIZE_Y, false );
		pButton->addActionSignal( new CMenuHandler_TextWindow( MENU_CLASSHELP ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!SERVERINFO" ) )
	{
		pButton = new ClassButton( 0, pButtonText, 0, BUTTON_SIZE_Y * m_pCurrentCommandMenu->GetNumButtons(), CMENU_SIZE_X, BUTTON_SIZE_Y, false );
		pButton->addActionSignal( new CMenuHandler_TextWindow( MENU_INTRO ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!SPY" ) )
	{
		pButton = new DisguiseButton( 0, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
	}
	else if ( !strcmp( pButtonName, "!FEIGN" ) )
	{
		pButton = new FeignButton( FALSE, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "feign" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!FEIGNSILENT" ) )
	{
		pButton = new FeignButton( FALSE, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "sfeign" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!FEIGNSTOP" ) )
	{
		pButton = new FeignButton( TRUE, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "feign" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DISGUISEENEMY" ) )
	{
		pButton = new DisguiseButton( DISGUISE_TEAM2, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		CreateDisguiseSubmenu( pButton, m_pCurrentCommandMenu, "disguise_enemy", iYOffset );
	}
	else if ( !strcmp( pButtonName, "!DISGUISEFRIENDLY" ) )
	{
		pButton = new DisguiseButton( DISGUISE_TEAM1 | DISGUISE_TEAM2, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		CreateDisguiseSubmenu( pButton, m_pCurrentCommandMenu, "disguise_friendly", iYOffset );
	}
	else if ( !strcmp( pButtonName, "!DISGUISE" ) )
	{
		pButton                      = new DisguiseButton( DISGUISE_TEAM3 | DISGUISE_TEAM4, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		CCommandMenu *pDisguiseMenu  = CreateSubMenu( pButton, m_pCurrentCommandMenu, iYOffset );
		m_pCommandMenus[m_iNumMenus] = pDisguiseMenu;
		m_iNumMenus++;

		for ( int i = 1; i <= 4; i++ )
		{
			m_pDisguiseButtons[i] = new DisguiseButton( ( ( i < 4 ) ? DISGUISE_TEAM3 : 0 ) | DISGUISE_TEAM4, "Disguise", 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );

			pDisguiseMenu->AddButton( m_pDisguiseButtons[i] );
			m_pDisguiseButtons[i]->setParentMenu( pDisguiseMenu );

			char sz[256];
			snprintf( sz, sizeof( sz ), "disguise %d", i );
			CreateDisguiseSubmenu( m_pDisguiseButtons[i], pDisguiseMenu, sz, iYOffset, CMENU_SIZE_X - 1 );
		}
	}
	else if ( !strcmp( pButtonName, "!DETPACKSTART" ) )
	{
		pButton = new DetpackButton( 2, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );

		pMenu                        = CreateSubMenu( pButton, m_pCurrentCommandMenu, iYOffset );
		m_pCommandMenus[m_iNumMenus] = pMenu;
		m_iNumMenus++;

		CommandButton *pDetButton;
		pDetButton = new CommandButton( m_sDetpackStrings[0], 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pDetButton->addActionSignal( new CMenuHandler_StringCommand( "detstart 5" ) );
		pMenu->AddButton( pDetButton );
		pDetButton = new CommandButton( m_sDetpackStrings[1], 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pDetButton->addActionSignal( new CMenuHandler_StringCommand( "detstart 20" ) );
		pMenu->AddButton( pDetButton );
		pDetButton = new CommandButton( m_sDetpackStrings[2], 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pDetButton->addActionSignal( new CMenuHandler_StringCommand( "detstart 50" ) );
		pMenu->AddButton( pDetButton );
	}
	else if ( !strcmp( pButtonName, "!DETPACKSTOP" ) )
	{
		pButton = new DetpackButton( 1, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "detstop" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!BUILD" ) )
	{
		pButton = new BuildButton( BUILDSTATE_BASE, 0, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
	}
	else if ( !strcmp( pButtonName, "!BUILDSENTRY" ) )
	{
		pButton = new BuildButton( BUILDSTATE_CANBUILD, BuildButton::SENTRYGUN, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "build 2" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!BUILDDISPENSER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_CANBUILD, BuildButton::DISPENSER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "build 1" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!ROTATESENTRY180" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::SENTRYGUN, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "rotatesentry180" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!ROTATESENTRY" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::SENTRYGUN, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "rotatesentry" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DISMANTLEDISPENSER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::DISPENSER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "dismantle 1" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DISMANTLESENTRY" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::SENTRYGUN, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "dismantle 2" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DETONATEDISPENSER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::DISPENSER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "detdispenser" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DETONATESENTRY" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::SENTRYGUN, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "detsentry" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!BUILDENTRYTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_CANBUILD, BuildButton::ENTRY_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "build 4" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DISMANTLEENTRYTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::ENTRY_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "dismantle 4" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DETONATEENTRYTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::ENTRY_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "detentryteleporter" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!BUILDEXITTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_CANBUILD, BuildButton::EXIT_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "build 5" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DISMANTLEEXITTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::EXIT_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "dismantle 5" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!DETONATEEXITTELEPORTER" ) )
	{
		pButton = new BuildButton( BUILDSTATE_HASBUILDING, BuildButton::EXIT_TELEPORTER, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "detexitteleporter" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
	else if ( !strcmp( pButtonName, "!BUILDSTOP" ) )
	{
		pButton = new BuildButton( BUILDSTATE_BUILDING, 0, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y );
		pButton->addActionSignal( new CMenuHandler_StringCommand( "build" ) );
		pButton->addInputSignal( new CMenuHandler_PopupSubMenuInput( pButton, m_pCurrentCommandMenu ) );
	}
#endif

	return pButton;
}

CCommandMenu *TeamFortressViewport::CreateSubMenu( CommandButton *pButton, CCommandMenu *pParentMenu, int iYOffset, int iXOffset )
{
	int iXPos      = 0;
	int iYPos      = 0;
	int iWide      = CMENU_SIZE_X;
	int iTall      = 0;
	int iDirection = 0;

	if ( pParentMenu )
	{
		iXPos      = m_pCurrentCommandMenu->GetXOffset() + ( CMENU_SIZE_X - 1 ) + iXOffset;
		iYPos      = m_pCurrentCommandMenu->GetYOffset() + iYOffset;
		iDirection = pParentMenu->GetDirection();
	}

	CCommandMenu *pMenu = new CCommandMenu( pParentMenu, iDirection, iXPos, iYPos, iWide, iTall );
	pMenu->setParent( this );
	pButton->AddSubMenu( pMenu );
	pButton->setFont( Scheme::sf_primary3 );
	pMenu->m_flButtonSizeY = m_pCurrentCommandMenu->m_flButtonSizeY;

	InputSignal *pISignal = new CMenuHandler_PopupSubMenuInput( pButton, pMenu );
	pButton->addInputSignal( pISignal );

	CImageLabel *pLabel = new CImageLabel( "arrowright", XRES( CMENU_SIZE_X - SUBMENU_SIZE_X ), YRES( SUBMENU_SIZE_Y ) );
	pLabel->setParent( pButton );
	pLabel->addInputSignal( pISignal );

	pLabel->getPos( iXPos, iYPos );
	pLabel->setPos( pButton->getWide() - pLabel->getImageWide() - 4, -4 );

	if ( !pButton->m_bNoHighlight )
		pLabel->addInputSignal( new CHandler_CommandButtonHighlight( pButton ) );

	return pMenu;
}
