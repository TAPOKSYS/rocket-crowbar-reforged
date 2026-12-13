#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"
#include "keydefs.h"
#include "demo_api.h"
#include "vgui/vgui_TeamFortressViewport.h"
#include <stdio.h>
#include <string.h>
#include <VGUI_App.h>
#include <VGUI_Font.h>

#include "rcr/difficulty/difficulty.h"
#include "rcr/difficulty/cl_difficulty.h"

#undef XRES
#undef YRES
#define XRES( x ) ( ( x ) * min( 2.5f, (float)ScreenWidth / 640 ) )
#define YRES( y ) ( ( y ) * min( 2.5f, (float)ScreenHeight / 480 ) )

#define MENU_RCR_DIFF 100
#define OPEN_DELAY    1.0f

static cvar_t *s_pCvarKey;
static bool s_bWanted;
static float s_flWantedAt;
static int s_iLevel = 2;
static int s_iBots;
static int s_iBotBits;
static class CDiffPanel *s_pPanel;

static const char *const s_pszLevels[4] = { "EASY", "MEDIUM", "HARD", "HARDCORE" };
static const char *const s_pszNotes[4]  = {
    "Weak bots  -  Strong aim assist",
    "Medium bots  -  Light aim assist",
    "Strong bots  -  No aim assist",
    "Strongest bots  -  No aim assist",
};

static float s_flShownAt = -100;
static bool s_bEngineMenu = false;

static bool IsOpen()
{
	return gViewPort && gViewPort->m_pCurrentMenu && gViewPort->m_pCurrentMenu->GetMenuID() == MENU_RCR_DIFF;
}

static const char *const s_pszWeaponNames[DIFF_WEAPONS] = {
    "Crowbar", "Pistol", "Magnum", "MP5", "Crossbow", "Shotgun", "RPG",
    "Gauss", "Egon", "Hivehand", "Grenades", "Satchel", "Snarks", "Lightsaber", "Sniper", "Blaster",
};

static bool BotBit( int bit )
{
	return ( s_iBotBits >> bit & 1 ) != 0;
}

enum { BTN_SHOOT = DIFF_BIT_SHOOT, BTN_FREEZE = DIFF_BIT_FREEZE, BTN_LESS, BTN_MORE, BTN_BOTS, BTN_BACK, BTN_CLOSE };

static void BotCommand( int button )
{
	char cmd[64];
	if ( button == BTN_LESS || button == BTN_MORE )
		snprintf( cmd, sizeof( cmd ), "rcr_bots count %d", s_iBots + ( button == BTN_MORE ? 1 : -1 ) );
	else if ( button == BTN_SHOOT || button == BTN_FREEZE )
		snprintf( cmd, sizeof( cmd ), "rcr_bots %s %d", button == BTN_SHOOT ? "shoot" : "freeze", !BotBit( button ) );
	else
		snprintf( cmd, sizeof( cmd ), "rcr_bots weapon %d %d", button, !BotBit( button ) );
	gEngfuncs.pfnServerCmd( cmd );
}

static void Answer( int level )
{
	char cmd[64];
	snprintf( cmd, sizeof( cmd ), "rcr_gamediff %d", level );
	gEngfuncs.pfnServerCmd( cmd );
	if ( IsOpen() )
		gViewPort->HideTopMenu();
}

class CDiffSignal : public ActionSignal
{
  private:
	int m_iLevel;

  public:
	explicit CDiffSignal( int level )
	    : m_iLevel( level )
	{
	}

	virtual void actionPerformed( Panel *panel )
	{
		Answer( m_iLevel );
	}
};

#define AMBER 255, 191, 0
#define DIM   150, 118, 40
#define LINE  90, 74, 36
#define TEXT  226, 216, 190
#define MUTED 148, 140, 122

static Font *TitleFont()
{
	CSchemeManager *pSchemes = gViewPort->GetSchemeManager();
	return pSchemes->getFont( pSchemes->getSchemeHandle( "Title Font" ) );
}

template <class Base>
class CDiffDraw : public Base
{
  public:
	using Base::Base;

  protected:
	void Fill( int r, int g, int b, int a, int x, int y, int wide, int tall )
	{
		this->drawSetColor( r, g, b, a );
		this->drawFilledRect( x, y, x + wide, y + tall );
	}

	void Frame( int r, int g, int b, int x, int y, int wide, int tall )
	{
		this->drawSetColor( r, g, b, 0 );
		this->drawOutlinedRect( x, y, x + wide, y + tall );
	}

	int Write( Font *pFont, int r, int g, int b, int x, int y, const char *text )
	{
		int wide = 0, tall = 0;
		if ( !pFont )
			return 0;
		this->drawSetTextFont( pFont );
		this->drawSetTextColor( r, g, b, 0 );
		int total = 0;
		for ( const char *p = text; *p; p++ )
		{
			const char letter[2] = { *p, 0 };
			pFont->getTextSize( letter, wide, tall );
			this->drawPrintText( x + total, y, letter, 1 );
			total += wide;
		}
		return total;
	}

	static Font *SmallFont()
	{
		return App::getInstance()->getScheme()->getFont( Scheme::sf_primary1 );
	}
};

class CDiffBox : public CDiffDraw<Panel>
{
  private:
	bool m_bBotPage;

	void PaintBotPage( int pad )
	{
		Write( TitleFont(), AMBER, pad, YRES( 12 ), "BOT SETTINGS" );
		Write( SmallFont(), MUTED, pad, YRES( 34 ), "The bots' strength follows the game difficulty" );
		char number[8];
		snprintf( number, sizeof( number ), "%d", s_iBots );
		int numWide = 0, numTall = YRES( 20 );
		if ( Font *pTitle = TitleFont() )
		{
			this->drawSetTextFont( pTitle );
			for ( const char *c = number; *c; c++ )
			{
				const char letter[2] = { *c, 0 };
				int wide = 0, tall = 0;
				pTitle->getTextSize( letter, wide, tall );
				numWide += wide;
				numTall = tall;
			}
		}
		const int lineY = YRES( 70 ) - numTall / 2;
		Write( TitleFont(), TEXT, pad, lineY, "Number of bots" );
		Write( TitleFont(), AMBER, XRES( 245 ) - numWide / 2, lineY, number );
		Write( SmallFont(), MUTED, pad, YRES( 124 ), "Weapons the bots may use" );
	}

  public:
	CDiffBox( bool botPage, int x, int y, int wide, int tall )
	    : CDiffDraw<Panel>( x, y, wide, tall ), m_bBotPage( botPage )
	{
	}

  protected:
	virtual void paintBackground()
	{
		int wide, tall;
		getSize( wide, tall );
		const int pad = XRES( 16 );
		Fill( 14, 12, 9, 30, 0, 0, wide, tall );
		Frame( DIM, 0, 0, wide, tall );
		Fill( AMBER, 0, 0, 0, wide, YRES( 3 ) );
		if ( m_bBotPage )
		{
			PaintBotPage( pad );
		}
		else
		{
			Write( TitleFont(), AMBER, pad, YRES( 12 ), "GAME DIFFICULTY" );
			Write( SmallFont(), MUTED, pad, YRES( 34 ), "Choose how hard the match will be" );
		}

		const int line = tall - YRES( 32 );
		Fill( LINE, 0, pad, line, wide - 2 * pad, 1 );
		if ( m_bBotPage )
			return;
		static const char *const keys[2][2] = { { "1-4", "choose" }, { "ENTER", "keep" } };
		int x = pad;
		for ( int i = 0; i < 2; i++ )
		{
			int w = 0, h = 0;
			Font *pFont = SmallFont();
			if ( !pFont )
				return;
			pFont->getTextSize( keys[i][0], w, h );
			const int top = line + YRES( 8 ), box = YRES( 16 );
			Frame( DIM, x, top, w + XRES( 8 ), box );
			Write( pFont, AMBER, x + XRES( 4 ), top + ( box - h ) / 2, keys[i][0] );
			x += w + XRES( 13 );
			x += Write( pFont, MUTED, x, top + ( box - h ) / 2, keys[i][1] ) + XRES( 18 );
		}
	}
};

class CDiffCard : public CDiffDraw<CommandButton>
{
  private:
	int m_iLevel;

  public:
	CDiffCard( int level, int x, int y, int wide, int tall )
	    : CDiffDraw<CommandButton>( "", x, y, wide, tall, false ), m_iLevel( level )
	{
	}

	virtual void paint()
	{
	}

	virtual void paintBackground()
	{
		int wide, tall;
		getSize( wide, tall );
		const bool bCurrent = m_iLevel == s_iLevel, bOver = isArmed();
		const int side = XRES( 30 );

		if ( bCurrent )
			Fill( AMBER, 215, 0, 0, wide, tall );
		else
			Fill( 255, 255, 255, bOver ? 230 : 246, 0, 0, wide, tall );
		if ( bCurrent )
		{
			Fill( AMBER, 0, 0, 0, side, tall );
			Frame( AMBER, 0, 0, wide, tall );
			Frame( AMBER, 1, 1, wide - 2, tall - 2 );
		}
		else
		{
			Fill( 48, 40, 20, 0, 0, 0, side, tall );
			if ( bOver )
				Frame( AMBER, 0, 0, wide, tall );
			else
				Frame( LINE, 0, 0, wide, tall );
		}

		char number[2] = { (char)( '0' + m_iLevel ), 0 };
		int w = 0, h = 0;
		Font *pTitle = TitleFont();
		if ( pTitle )
			pTitle->getTextSize( number, w, h );
		if ( bCurrent )
			Write( pTitle, 20, 15, 0, ( side - w ) / 2, ( tall - h ) / 2, number );
		else
			Write( pTitle, AMBER, ( side - w ) / 2, ( tall - h ) / 2, number );

		const int left = side + XRES( 12 );
		if ( bCurrent || bOver )
			Write( pTitle, AMBER, left, tall / 8, s_pszLevels[m_iLevel - 1] );
		else
			Write( pTitle, TEXT, left, tall / 8, s_pszLevels[m_iLevel - 1] );
		if ( bCurrent )
			Write( SmallFont(), TEXT, left, tall * 5 / 8, s_pszNotes[m_iLevel - 1] );
		else
			Write( SmallFont(), MUTED, left, tall * 5 / 8, s_pszNotes[m_iLevel - 1] );

		for ( int i = 0; i < 4; i++ )
		{
			const int bar = YRES( 8 ) + i * YRES( 5 );
			const int x = wide - XRES( 62 ) + i * XRES( 13 ), y = tall * 2 / 3 - bar;
			if ( i >= m_iLevel )
				Fill( 52, 46, 32, 0, x, y, XRES( 9 ), bar );
			else if ( bCurrent )
				Fill( AMBER, 0, x, y, XRES( 9 ), bar );
			else
				Fill( DIM, 0, x, y, XRES( 9 ), bar );
		}
		if ( bCurrent )
		{
			Font *pFont = SmallFont();
			if ( pFont )
			{
				pFont->getTextSize( "CURRENT", w, h );
				Write( pFont, AMBER, wide - w - XRES( 8 ), tall - h - YRES( 2 ), "CURRENT" );
			}
		}
	}
};

class CDiffButton : public CDiffDraw<CommandButton>
{
  private:
	int m_iButton;
	const char *m_pszText;

  public:
	CDiffButton( int button, const char *text, int x, int y, int wide, int tall )
	    : CDiffDraw<CommandButton>( "", x, y, wide, tall, false ), m_iButton( button ), m_pszText( text )
	{
	}

	virtual void paint()
	{
	}

	virtual void paintBackground()
	{
		int wide, tall, w = 0, h = 0;
		getSize( wide, tall );
		Font *pFont       = SmallFont();
		const bool bSwitch = m_iButton <= BTN_FREEZE, bOn = bSwitch && BotBit( m_iButton ), bOver = isArmed();
		if ( !pFont )
			return;
		if ( bOn )
			Fill( AMBER, 215, 0, 0, wide, tall );
		else
			Fill( 255, 255, 255, bOver ? 230 : 246, 0, 0, wide, tall );
		if ( bOver )
			Frame( AMBER, 0, 0, wide, tall );
		else if ( bOn )
			Frame( DIM, 0, 0, wide, tall );
		else
			Frame( LINE, 0, 0, wide, tall );

		pFont->getTextSize( m_pszText, w, h );
		const int top = ( tall - h ) / 2;
		if ( !bSwitch )
		{
			Write( pFont, AMBER, ( wide - w ) / 2, top, m_pszText );
			return;
		}
		const char *state = bOn ? "ON" : "OFF";
		pFont->getTextSize( state, w, h );
		if ( bOn )
		{
			Write( pFont, TEXT, XRES( 7 ), top, m_pszText );
			Write( pFont, AMBER, wide - w - XRES( 7 ), top, state );
		}
		else
		{
			Write( pFont, MUTED, XRES( 7 ), top, m_pszText );
			Write( pFont, DIM, wide - w - XRES( 7 ), top, state );
		}
	}
};

class CDiffPage : public Panel
{
  public:
	CDiffPage()
	    : Panel( 0, 0, ScreenWidth, ScreenHeight )
	{
	}

  protected:
	virtual void paintBackground()
	{
	}
};

class CDiffPageSignal : public ActionSignal
{
  private:
	int m_iButton;

  public:
	explicit CDiffPageSignal( int button )
	    : m_iButton( button )
	{
	}

	virtual void actionPerformed( Panel *panel );
};

class CDiffPanel : public CMenuPanel
{
  private:
	CDiffPage *m_pLevels, *m_pBots;
	bool m_bBotPage;

	static void Add( CDiffPage *pPage, int button, const char *text, int x, int y, int wide, int tall )
	{
		CDiffButton *pButton = new CDiffButton( button, text, x, y, wide, tall );
		pButton->addActionSignal( new CDiffPageSignal( button ) );
		pButton->setParent( pPage );
	}

  public:
	CDiffPanel()
	    : CMenuPanel( 0, true, 0, 0, ScreenWidth, ScreenHeight )
	{
		const int wide = XRES( 340 ), tall = YRES( 316 );
		const int x = ( ScreenWidth - wide ) / 2, y = ( ScreenHeight - tall ) / 2;
		const int pad = XRES( 16 ), inner = wide - 2 * pad;
		const int footer = y + tall - YRES( 24 );

		m_pLevels = new CDiffPage();
		m_pLevels->setParent( this );
		CDiffBox *pBox = new CDiffBox( false, x, y, wide, tall );
		pBox->setParent( m_pLevels );

		for ( int i = 0; i < 4; i++ )
		{
			CDiffCard *pCard = new CDiffCard( i + 1, x + pad, y + YRES( 54 ) + i * YRES( 52 ), inner, YRES( 45 ) );
			pCard->addActionSignal( new CDiffSignal( i + 1 ) );
			pCard->setParent( m_pLevels );
		}
		Add( m_pLevels, BTN_BOTS, "B  BOTS", x + wide - pad - XRES( 60 ), footer, XRES( 60 ), YRES( 16 ) );
		Add( m_pLevels, BTN_CLOSE, "BACK", x + wide - pad - XRES( 60 ) - XRES( 6 ) - XRES( 48 ), footer, XRES( 48 ), YRES( 16 ) );

		m_pBots = new CDiffPage();
		m_pBots->setParent( this );
		pBox = new CDiffBox( true, x, y, wide, tall );
		pBox->setParent( m_pBots );

		Add( m_pBots, BTN_LESS, "-", x + XRES( 200 ), y + YRES( 60 ), XRES( 24 ), YRES( 20 ) );
		Add( m_pBots, BTN_MORE, "+", x + XRES( 266 ), y + YRES( 60 ), XRES( 24 ), YRES( 20 ) );
		const int half = ( inner - XRES( 6 ) ) / 2;
		Add( m_pBots, BTN_SHOOT, "Shooting", x + pad, y + YRES( 90 ), half, YRES( 22 ) );
		Add( m_pBots, BTN_FREEZE, "Freeze bots", x + pad + half + XRES( 6 ), y + YRES( 90 ), half, YRES( 22 ) );
		const int third = ( inner - XRES( 12 ) ) / 3;
		for ( int i = 0; i < DIFF_WEAPONS; i++ )
			Add( m_pBots, i, s_pszWeaponNames[i], x + pad + ( i % 3 ) * ( third + XRES( 6 ) ),
			    y + YRES( 142 ) + ( i / 3 ) * YRES( 24 ), third, YRES( 20 ) );
		Add( m_pBots, BTN_BACK, "B  BACK", x + wide - pad - XRES( 60 ), footer, XRES( 60 ), YRES( 16 ) );

		ShowPage( false );
	}

	void ShowPage( bool bBots )
	{
		m_bBotPage = bBots;
		m_pLevels->setVisible( !bBots );
		m_pBots->setVisible( bBots );
	}

	bool OnBotPage() const
	{
		return m_bBotPage;
	}
};

void CDiffPageSignal::actionPerformed( Panel *panel )
{
	if ( !IsOpen() )
		return;
	if ( m_iButton == BTN_CLOSE )
		Answer( 0 );
	else if ( m_iButton == BTN_BOTS || m_iButton == BTN_BACK )
		s_pPanel->ShowPage( m_iButton == BTN_BOTS );
	else
		BotCommand( m_iButton );
}

static void Show()
{
	s_flShownAt = gEngfuncs.GetAbsoluteTime();
	CDiffPanel *pPanel = new CDiffPanel();
	s_pPanel           = pPanel;
	pPanel->setParent( gViewPort );
	pPanel->SetMenuID( MENU_RCR_DIFF );
	pPanel->SetActive( true );
	gViewPort->HideCommandMenu();
	gViewPort->SetCurrentMenu( pPanel );
	gViewPort->UpdateCursorState();
}

static int MsgFunc_RcrDiff( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int action = READ_BYTE();
	const int level  = READ_BYTE();
	if ( level >= 1 && level <= 4 )
		s_iLevel = level;
	s_iBots    = READ_BYTE();
	s_iBotBits = READ_LONG();
	if ( action == DIFF_MSG_BOTS )
		return 1;
	if ( action == DIFF_MSG_OPEN )
	{
		s_bWanted    = true;
		s_flWantedAt = -1;
	}
	else if ( s_pCvarKey && s_pCvarKey->string[0] )
	{
		char cmd[128];
		snprintf( cmd, sizeof( cmd ), "rcr_adminkey \"%.64s\"", s_pCvarKey->string );
		gEngfuncs.pfnServerCmd( cmd );
	}
	return 1;
}

static void AskCommand()
{
	gEngfuncs.pfnServerCmd( "rcr_gamediff_ask" );
}

void Difficulty_Init()
{
	s_pCvarKey = gEngfuncs.pfnRegisterVariable( "rcr_adminkey", "", FCVAR_ARCHIVE );
	gEngfuncs.pfnHookUserMsg( "RcrDiff", MsgFunc_RcrDiff );
	gEngfuncs.pfnAddCommand( "rcr_difficulty", AskCommand );
}

void Difficulty_NewMap()
{
	s_bWanted = false;
}

void Difficulty_EngineMenu()
{
	if ( IsOpen() && gEngfuncs.GetAbsoluteTime() - s_flShownAt > 0.3f )
		s_bEngineMenu = true;
}

void Difficulty_Think( int intermission )
{
	if ( s_bEngineMenu )
	{
		s_bEngineMenu = false;
		if ( IsOpen() )
		{
			Answer( 0 );
			gEngfuncs.pfnClientCmd( "gameui_hide" );
		}
	}
	if ( !s_bWanted || intermission || !gViewPort || gEngfuncs.pDemoAPI->IsPlayingback() )
		return;
	if ( IsOpen() )
	{
		s_bWanted = false;
		return;
	}
	if ( gViewPort->m_pCurrentMenu )
	{
		s_flWantedAt = -1;
		return;
	}
	const float now = gEngfuncs.GetAbsoluteTime();
	if ( s_flWantedAt < 0 )
		s_flWantedAt = now;
	if ( now - s_flWantedAt < OPEN_DELAY )
		return;
	s_bWanted = false;
	Show();
}

int Difficulty_Key( int down, int keynum )
{
	if ( !down || !IsOpen() || gEngfuncs.Con_IsVisible() )
		return 1;
	if ( s_pPanel->OnBotPage() )
	{
		if ( keynum != 'b' && keynum != K_BACKSPACE )
			return 1;
		s_pPanel->ShowPage( false );
	}
	else if ( keynum == 'b' )
		s_pPanel->ShowPage( true );
	else if ( keynum >= '1' && keynum <= '4' )
		Answer( keynum - '0' );
	else if ( keynum == K_ENTER || keynum == K_KP_ENTER )
		Answer( s_iLevel );
	else if ( keynum == K_ESCAPE )
		Answer( 0 );
	else
		return 1;
	return 0;
}
