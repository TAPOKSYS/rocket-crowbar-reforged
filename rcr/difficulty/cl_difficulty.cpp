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
enum class DiffPage { Match, Bots, Weapons, Count };
static bool s_bWanted;
static bool s_bOpenBots;
static int s_iActiveBots = -1;
static float s_flNextBotStatus;
static float s_flWantedAt;
static int s_iLevel = 2;
static int s_iBots;
static unsigned int s_iBotBits;
static bool s_bTestMode;

void Rcr_StopFlashRing();
static char s_botWeaponNames[DIFF_WEAPON_LIMIT][DIFF_WEAPON_KEY_CAPACITY];
static class CDiffPanel *s_pPanel;

static const char *const s_pszLevels[4] = { "EASY", "MEDIUM", "HARD", "HARDCORE" };
static const char *const s_pszNotes[4]  = {
    "STRONG AIM ASSIST",
    "LIGHT AIM ASSIST",
    "NO AIM ASSIST",
    "NO AIM ASSIST",
};

static float s_flShownAt = -100;
static bool s_bEngineMenu = false;

static bool IsOpen()
{
	return gViewPort && gViewPort->m_pCurrentMenu && gViewPort->m_pCurrentMenu->GetMenuID() == MENU_RCR_DIFF;
}

static bool BotBit( int bit )
{
	return ( s_iBotBits & ( 1u << bit ) ) != 0;
}

enum
{
	BTN_SHOOT = DIFF_BIT_SHOOT, BTN_FREEZE = DIFF_BIT_FREEZE, BTN_TEST,
	BTN_LESS, BTN_MORE, BTN_MATCH, BTN_BOTS, BTN_WEAPONS, BTN_CLOSE
};

static void BotCommand( int button )
{
	char cmd[64];
	if ( button == BTN_LESS || button == BTN_MORE )
		snprintf( cmd, sizeof( cmd ), "rcr_bots count %d", s_iBots + ( button == BTN_MORE ? 1 : -1 ) );
	else if ( button == BTN_TEST )
		snprintf( cmd, sizeof( cmd ), "rcr_bots test %d", !s_bTestMode );
	else if ( button == BTN_SHOOT || button == BTN_FREEZE )
		snprintf( cmd, sizeof( cmd ), "rcr_bots %s %d", button == BTN_SHOOT ? "shoot" : "freeze", !BotBit( button ) );
	else
		snprintf( cmd, sizeof( cmd ), "rcr_bots weapon_id %d %d", button, !BotBit( button ) );
	gEngfuncs.pfnServerCmd( cmd );
}

static void Answer( int level, bool close = true )
{
	char cmd[64];
	snprintf( cmd, sizeof( cmd ), "rcr_gamediff %d", level );
	gEngfuncs.pfnServerCmd( cmd );
	if ( close && IsOpen() )
		gViewPort->HideTopMenu();
}

static void ChooseLevel( int level );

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
		ChooseLevel( m_iLevel );
	}
};

#define AMBER 239, 177, 82
#define DIM   152, 115, 64
#define LINE  60, 63, 64
#define TEXT  238, 232, 221
#define MUTED 177, 175, 168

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

	int TextWidth( Font *font, const char *text )
	{
		this->drawSetTextFont( font );
		int total = 0;
		for ( const char *p = text; *p; ++p )
		{
			const char glyph[] = { *p, 0 };
			int wide, tall;
			font->getTextSize( glyph, wide, tall );
			total += wide;
		}
		return total;
	}

	void Write( Font *pFont, int r, int g, int b, int x, int y, const char *text, int maxWidth = 0 )
	{
		int wide = 0, tall = 0;
		if ( !pFont )
			return;
		this->drawSetTextFont( pFont );
		this->drawSetTextColor( r, g, b, 0 );
		int total = 0;
		for ( const char *p = text; *p; p++ )
		{
			const char letter[2] = { *p, 0 };
			pFont->getTextSize( letter, wide, tall );
			if ( maxWidth > 0 && total + wide > maxWidth )
				break;
			this->drawPrintText( x + total, y, letter, 1 );
			total += wide;
		}
	}

	static Font *SmallFont()
	{
		return App::getInstance()->getScheme()->getFont( Scheme::sf_primary1 );
	}
};

class CDiffBox : public CDiffDraw<Panel>
{
  private:
	DiffPage m_page;

	void PaintBots( int wide, int pad )
	{
		const int section = ( wide - 2 * pad - XRES( 12 ) ) / 2;
		const int targetX = pad + section + XRES( 12 );
		Fill( 28, 31, 33, 0, pad, YRES( 96 ), wide - 2 * pad, YRES( 86 ) );
		Fill( LINE, 0, pad + section + XRES( 6 ), YRES( 108 ), 1, YRES( 62 ) );
		Fill( LINE, 0, pad, YRES( 181 ), wide - 2 * pad, 1 );
		Write( SmallFont(), MUTED, pad + XRES( 12 ), YRES( 108 ), "ACTIVE BOTS" );
		Write( SmallFont(), MUTED, targetX + XRES( 12 ), YRES( 108 ), "BOT TARGET" );

		char active[12] = "--";
		if ( s_iActiveBots >= 0 )
			snprintf( active, sizeof( active ), "%d", s_iActiveBots );
		char target[12];
		snprintf( target, sizeof( target ), "%d", s_iBots );
		Write( TitleFont(), TEXT, pad + XRES( 12 ), YRES( 137 ), active );
		Write( TitleFont(), AMBER, targetX + XRES( 12 ), YRES( 137 ), target );
		Write( SmallFont(), TEXT, pad, YRES( 208 ), "BOT BEHAVIOR" );
		Fill( LINE, 0, pad, YRES( 268 ), wide - 2 * pad, 1 );
		Write( SmallFont(), TEXT, pad, YRES( 278 ), "ADMIN TOOLS" );
		Write( SmallFont(), MUTED, pad + section + XRES( 12 ), YRES( 306 ), "YOUR PLAYER ONLY" );
	}

  public:
	CDiffBox( DiffPage page, int x, int y, int wide, int tall )
	    : CDiffDraw<Panel>( x, y, wide, tall ), m_page( page )
	{
	}

  protected:
	virtual void paintBackground()
	{
		int wide, tall;
		getSize( wide, tall );
		const int pad = XRES( 18 );
		Fill( 22, 25, 27, 8, 0, 0, wide, tall );
		Fill( 32, 35, 38, 0, 0, 0, wide, YRES( 83 ) );
		Frame( LINE, 0, 0, wide, tall );
		Fill( AMBER, 0, pad, YRES( 17 ), XRES( 2 ), YRES( 18 ) );
		Write( TitleFont(), TEXT, pad + XRES( 10 ), YRES( 16 ), "MATCH SETTINGS" );
		Fill( LINE, 0, pad, YRES( 81 ), wide - 2 * pad, 1 );
		Fill( LINE, 0, pad, tall - YRES( 43 ), wide - 2 * pad, 1 );

		if ( m_page == DiffPage::Bots )
			PaintBots( wide, pad );
		else if ( m_page == DiffPage::Match )
			Write( SmallFont(), MUTED, pad, tall - YRES( 28 ), "1-4  SELECT DIFFICULTY" );
		else
		{
			int count = 0, enabled = 0;
			for ( int id = 1; id < DIFF_WEAPON_LIMIT; ++id )
			{
				if ( s_botWeaponNames[id][0] )
				{
					++count;
					enabled += BotBit( id );
				}
			}
			char summary[40];
			snprintf( summary, sizeof( summary ), "%d / %d WEAPONS ALLOWED", enabled, count );
			Write( SmallFont(), MUTED, pad, tall - YRES( 28 ), summary );
			if ( count == 0 )
				Write( SmallFont(), MUTED, pad, YRES( 104 ), "NO WEAPONS AVAILABLE" );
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
		{
			Fill( 58, 47, 33, 0, 0, 0, wide, tall );
			Fill( AMBER, 0, 0, 0, XRES( 2 ), tall );
		}
		else
			Fill( 36, 39, 42, bOver ? 0 : 55, 0, 0, wide, tall );
		if ( bOver )
			Frame( AMBER, 0, 0, wide, tall );

		char number[2] = { (char)( '0' + m_iLevel ), 0 };
		int w = 0, h = 0;
		Font *pTitle = TitleFont();
		if ( pTitle )
			pTitle->getTextSize( number, w, h );
		if ( bCurrent )
			Write( pTitle, AMBER, ( side - w ) / 2, ( tall - h ) / 2, number );
		else
			Write( pTitle, MUTED, ( side - w ) / 2, ( tall - h ) / 2, number );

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
	}
};

class CDiffButton : public CDiffDraw<CommandButton>
{
  private:
	int m_iButton;
	bool m_bSelected;
	char m_pszText[64];

  public:
	CDiffButton( int button, const char *text, int x, int y, int wide, int tall, bool selected )
	    : CDiffDraw<CommandButton>( "", x, y, wide, tall, false ), m_iButton( button ), m_bSelected( selected )
	{
		snprintf( m_pszText, sizeof( m_pszText ), "%s", text );
	}

	virtual void paint()
	{
	}

	virtual void paintBackground()
	{
		int wide, tall;
		getSize( wide, tall );
		Font *font = SmallFont();
		if ( !font )
			return;

		const bool tab = m_iButton >= BTN_MATCH && m_iButton <= BTN_WEAPONS;
		const bool hovered = isArmed();
		if ( m_bSelected )
		{
			Fill( 43, 41, 36, 0, 0, 0, wide, tall );
			Fill( AMBER, 0, 0, tall - YRES( 2 ), wide, YRES( 2 ) );
		}
		else if ( hovered )
			Fill( 51, 56, 59, 0, 0, 0, wide, tall );
		else if ( !tab )
			Fill( 33, 37, 40, 0, 0, 0, wide, tall );

		int glyphWidth, glyphHeight;
		font->getTextSize( "H", glyphWidth, glyphHeight );
		const int top = ( tall - glyphHeight ) / 2;
		if ( m_iButton > BTN_TEST )
		{
			const int left = ( wide - TextWidth( font, m_pszText ) ) / 2;
			if ( m_bSelected || hovered )
				Write( font, AMBER, left, top, m_pszText );
			else
				Write( font, TEXT, left, top, m_pszText );
			return;
		}

		const bool on = m_iButton == BTN_TEST ? s_bTestMode : BotBit( m_iButton );
		const int pad = XRES( 8 );
		const int stateWidth = max( static_cast<int>( XRES( 30 ) ), TextWidth( font, "OFF" ) + 2 * static_cast<int>( XRES( 4 ) ) );
		const int stateLeft = wide - pad - stateWidth;
		const int stateHeight = min( tall - 2, max( static_cast<int>( YRES( 14 ) ), glyphHeight + 2 ) );
		const int stateTop = ( tall - stateHeight ) / 2;
		const char *state = on ? "ON" : "OFF";
		const int stateText = stateLeft + ( stateWidth - TextWidth( font, state ) ) / 2;
		Write( font, TEXT, pad, top, m_pszText, stateLeft - 2 * pad );
		if ( on )
		{
			Fill( 70, 53, 32, 0, stateLeft, stateTop, stateWidth, stateHeight );
			Write( font, AMBER, stateText, top, state );
		}
		else
		{
			Fill( 24, 27, 30, 0, stateLeft, stateTop, stateWidth, stateHeight );
			Write( font, MUTED, stateText, top, state );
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
	CDiffPage *m_pages[static_cast<int>( DiffPage::Count )];
	DiffPage m_page;
	bool m_bOpenedForBots;

	static void Add( CDiffPage *pPage, int button, const char *text, int x, int y, int wide, int tall, bool selected = false )
	{
		CDiffButton *pButton = new CDiffButton( button, text, x, y, wide, tall, selected );
		pButton->addActionSignal( new CDiffPageSignal( button ) );
		pButton->setParent( pPage );
	}

  public:
	explicit CDiffPanel( bool openBots )
	    : CMenuPanel( 0, true, 0, 0, ScreenWidth, ScreenHeight ), m_bOpenedForBots( openBots )
	{
		const int wide = XRES( 464 ), tall = YRES( 368 );
		const int x = ( ScreenWidth - wide ) / 2, y = ( ScreenHeight - tall ) / 2;
		const int pad = XRES( 18 ), inner = wide - 2 * pad;
		const int half = ( inner - XRES( 12 ) ) / 2;
		const char *const labels[] = { "DIFFICULTY", "BOTS", "WEAPONS" };
		for ( int i = 0; i < static_cast<int>( DiffPage::Count ); ++i )
		{
			CDiffPage *page = new CDiffPage();
			m_pages[i] = page;
			page->setParent( this );
			CDiffBox *box = new CDiffBox( static_cast<DiffPage>( i ), x, y, wide, tall );
			box->setParent( page );
			for ( int tab = 0; tab < static_cast<int>( DiffPage::Count ); ++tab )
			{
				const int tabWidth = ( inner - 2 * XRES( 4 ) ) / 3;
				Add( page, BTN_MATCH + tab, labels[tab], x + pad + tab * ( tabWidth + XRES( 4 ) ),
				    y + YRES( 49 ), tabWidth, YRES( 32 ), tab == i );
			}
			Add( page, BTN_CLOSE, "CLOSE", x + wide - pad - XRES( 72 ), y + tall - YRES( 36 ),
			    XRES( 72 ), YRES( 26 ) );
		}

		CDiffPage *levels = m_pages[static_cast<int>( DiffPage::Match )];
		for ( int i = 0; i < 4; ++i )
		{
			CDiffCard *card = new CDiffCard( i + 1, x + pad, y + YRES( 96 ) + i * YRES( 56 ), inner, YRES( 48 ) );
			card->addActionSignal( new CDiffSignal( i + 1 ) );
			card->setParent( levels );
		}

		CDiffPage *bots = m_pages[static_cast<int>( DiffPage::Bots )];
		const int stepX = x + wide - pad - XRES( 85 );
		Add( bots, BTN_LESS, "-", stepX, y + YRES( 134 ), XRES( 32 ), YRES( 30 ) );
		Add( bots, BTN_MORE, "+", stepX + XRES( 40 ), y + YRES( 134 ), XRES( 32 ), YRES( 30 ) );
		Add( bots, BTN_SHOOT, "SHOOTING", x + pad, y + YRES( 228 ), half, YRES( 30 ) );
		Add( bots, BTN_FREEZE, "FREEZE", x + pad + half + XRES( 12 ), y + YRES( 228 ), half, YRES( 30 ) );
		Add( bots, BTN_TEST, "TEST MODE", x + pad, y + YRES( 294 ), half, YRES( 30 ) );

		CDiffPage *weapons = m_pages[static_cast<int>( DiffPage::Weapons )];
		const int third = ( inner - 2 * XRES( 6 ) ) / 3;
		int position = 0;
		for ( int id = 1; id < DIFF_WEAPON_LIMIT; ++id )
		{
			if ( !s_botWeaponNames[id][0] )
				continue;
			Add( weapons, id, s_botWeaponNames[id], x + pad + ( position % 3 ) * ( third + XRES( 6 ) ),
			    y + YRES( 96 ) + ( position / 3 ) * YRES( 22 ), third, YRES( 20 ) );
			++position;
		}

		ShowPage( openBots ? DiffPage::Bots : DiffPage::Match );
	}

	void ShowPage( DiffPage page )
	{
		m_page = page;
		for ( int i = 0; i < static_cast<int>( DiffPage::Count ); ++i )
			m_pages[i]->setVisible( i == static_cast<int>( page ) );
	}

	DiffPage CurrentPage() const { return m_page; }
	bool OpenedForBots() const { return m_bOpenedForBots; }
};

static void ClosePanel()
{
	if ( s_pPanel->OpenedForBots() )
		gViewPort->HideTopMenu();
	else
		Answer( 0 );
}

static void ChooseLevel( int level )
{
	if ( IsOpen() )
		Answer( level, !s_pPanel->OpenedForBots() );
}

void CDiffPageSignal::actionPerformed( Panel *panel )
{
	if ( !IsOpen() )
		return;
	if ( m_iButton == BTN_CLOSE )
		ClosePanel();
	else if ( m_iButton >= BTN_MATCH && m_iButton <= BTN_WEAPONS )
		s_pPanel->ShowPage( static_cast<DiffPage>( m_iButton - BTN_MATCH ) );
	else
		BotCommand( m_iButton );
}

static void Show()
{
	s_flShownAt = gEngfuncs.GetAbsoluteTime();
	s_iActiveBots = -1;
	s_flNextBotStatus = s_flShownAt;
	CDiffPanel *pPanel = new CDiffPanel( s_bOpenBots );
	s_pPanel = pPanel;
	pPanel->setParent( gViewPort );
	pPanel->SetMenuID( MENU_RCR_DIFF );
	pPanel->SetActive( true );
	gViewPort->HideCommandMenu();
	gViewPort->SetCurrentMenu( pPanel );
	gViewPort->UpdateCursorState();
}

static const char *WeaponLabel( const char *key )
{
	static const struct { const char *key, *label; } labels[] = {
		{ "glock", "Pistol" }, { "python", "Magnum" }, { "mp5", "MP5" },
		{ "rpg", "RPG" }, { "hornetgun", "Hivehand" }, { "handgrenade", "Grenades" },
		{ "snark", "Snarks" }, { "tripmine", "Trip mine" },
	};
	for ( const auto &entry : labels )
		if ( strcmp( entry.key, key ) == 0 )
			return entry.label;
	return key;
}

static int MsgFunc_RcrBotW( const char *, int size, void *buffer )
{
	BEGIN_READ( buffer, size );
	const int id = READ_BYTE();
	if ( id == DIFF_CATALOG_SWITCHES )
		s_iBotBits = READ_LONG();
	else if ( id == DIFF_CATALOG_TEST_MODE )
	{
		const bool enabled = READ_BYTE() == 1;
		if ( enabled && !s_bTestMode )
		{
			Rcr_StopFlashRing();
			gHUD.m_Health.Reset();
		}
		s_bTestMode = enabled;
	}
	else if ( id == DIFF_CATALOG_ACTIVE_BOTS )
		s_iActiveBots = READ_BYTE();
	else if ( id == DIFF_CATALOG_RESET )
		memset( s_botWeaponNames, 0, sizeof( s_botWeaponNames ) );
	else if ( id > 0 && id < DIFF_WEAPON_LIMIT )
	{
		char *name = s_botWeaponNames[id];
		snprintf( name, sizeof( s_botWeaponNames[id] ), "%s", WeaponLabel( READ_STRING() ) );
		for ( char *letter = name; *letter; ++letter )
		{
			if ( *letter == '_' )
				*letter = ' ';
			else if ( *letter >= 'a' && *letter <= 'z' )
				*letter -= 'a' - 'A';
		}
	}
	return 1;
}

static int MsgFunc_RcrDiff( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int action = READ_BYTE();
	if ( action == DIFF_MSG_HELLO )
		s_bTestMode = false;
	const int level  = READ_BYTE();
	if ( level >= 1 && level <= 4 )
		s_iLevel = level;
	s_iBots    = READ_BYTE();
	if ( action == DIFF_MSG_BOTS )
		return 1;
	if ( action == DIFF_MSG_OPEN || action == DIFF_MSG_OPEN_BOTS )
	{
		s_bOpenBots  = action == DIFF_MSG_OPEN_BOTS;
		s_bWanted    = true;
		s_flWantedAt = -1;
	}
	else if ( s_pCvarKey && s_pCvarKey->string[0] )
	{
		const char *key = s_pCvarKey->string;
		size_t length = 0;
		for ( ; key[length]; ++length )
		{
			const unsigned char ch = key[length];
			if ( length >= 64 || ch < ' ' || ch == 127 || ch == '"' || ch == ';' || ch == '\\' )
			{
				gEngfuncs.Con_Printf( "Game difficulty: admin key cannot be sent as a console argument.\n" );
				return 1;
			}
		}
		char cmd[128];
		snprintf( cmd, sizeof( cmd ), "rcr_adminkey \"%s\"", key );
		gEngfuncs.pfnServerCmd( cmd );
	}
	return 1;
}

static void AskCommand()
{
	gEngfuncs.pfnServerCmd( "rcr_gamediff_ask" );
}

static void AskBotMenu()
{
	if ( IsOpen() )
		s_pPanel->ShowPage( DiffPage::Bots );
	else
		gEngfuncs.pfnServerCmd( "rcr_bot_menu" );
}

void Difficulty_Init()
{
	s_pCvarKey = gEngfuncs.pfnRegisterVariable( "rcr_adminkey", "", FCVAR_ARCHIVE );
	gEngfuncs.pfnHookUserMsg( "RcrDiff", MsgFunc_RcrDiff );
	gEngfuncs.pfnHookUserMsg( "RcrBotW", MsgFunc_RcrBotW );
	gEngfuncs.pfnAddCommand( "rcr_difficulty", AskCommand );
	gEngfuncs.pfnAddCommand( "rcr_bot_menu", AskBotMenu );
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
			ClosePanel();
			gEngfuncs.pfnClientCmd( "gameui_hide" );
		}
	}
	if ( IsOpen() && !intermission && s_pPanel->CurrentPage() == DiffPage::Bots )
	{
		const float now = gEngfuncs.GetAbsoluteTime();
		if ( now >= s_flNextBotStatus )
		{
			s_flNextBotStatus = now + 2.0f;
			gEngfuncs.pfnServerCmd( "rcr_bots status" );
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
	if ( !s_bOpenBots && now - s_flWantedAt < OPEN_DELAY )
		return;
	s_bWanted = false;
	Show();
}

int Difficulty_Key( int down, int keynum, const char *binding )
{
	if ( !down || gEngfuncs.Con_IsVisible() )
		return 1;
	if ( !IsOpen() )
	{
		if ( keynum != 'b' || ( binding && binding[0] ) || !gViewPort ||
		    gViewPort->m_pCurrentMenu || gHUD.m_iIntermission || gEngfuncs.pDemoAPI->IsPlayingback() )
			return 1;
		AskBotMenu();
		return 0;
	}

	const DiffPage page = s_pPanel->CurrentPage();
	if ( keynum == 'b' )
		s_pPanel->ShowPage( page == DiffPage::Bots ? DiffPage::Match : DiffPage::Bots );
	else if ( keynum == K_BACKSPACE && page != DiffPage::Match )
		s_pPanel->ShowPage( page == DiffPage::Weapons ? DiffPage::Bots : DiffPage::Match );
	else if ( page == DiffPage::Match && keynum >= '1' && keynum <= '4' )
		ChooseLevel( keynum - '0' );
	else if ( page == DiffPage::Match && ( keynum == K_ENTER || keynum == K_KP_ENTER ) )
		ChooseLevel( s_iLevel );
	else if ( keynum == K_ESCAPE )
		ClosePanel();
	else
		return 1;
	return 0;
}
