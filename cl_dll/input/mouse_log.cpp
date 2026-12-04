
#include "port.h"

#include "hud/hud.h"
#include "cl_util.h"
#include "mouse_log.h"

#include <SDL2/SDL_events.h>
#include <SDL2/SDL_mouse.h>
#include <SDL2/SDL_keyboard.h>
#include <SDL2/SDL_video.h>
#include <SDL2/SDL_timer.h>

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

extern cl_enginefunc_t gEngfuncs;

namespace
{
const unsigned QUIET_MS  = 3000;
const unsigned REPEAT_MS = 10000;
const unsigned STALL_MS  = 1000;
const long MAX_BYTES     = 5 * 1024 * 1024;

struct Counters
{
	int sdlMotion, sdlButtons, sdlWheel, sdlKeys;
	int gameMoves, gameButtons, gameButtonsIgnored;
};

Counters s_count;
FILE *s_file        = NULL;
bool s_openFailed   = false;
bool s_watching     = false;
bool s_haveState    = false;
bool s_reported     = false;
char s_state[160]   = "";
unsigned s_lastMove = 0;
unsigned s_nextLine = 0;
unsigned s_lastTick = 0;
int s_activity      = 0;
int s_buttons       = 0;

void Write( const char *fmt, ... )
{
	if ( !s_file )
	{
		if ( s_openFailed )
			return;

		char path[512], old[520];
		snprintf( path, sizeof( path ), "%s/mouse.log", gEngfuncs.pfnGetGameDirectory() );
		snprintf( old, sizeof( old ), "%s.old", path );

		FILE *probe = fopen( path, "rb" );
		if ( probe )
		{
			fseek( probe, 0, SEEK_END );
			const long size = ftell( probe );
			fclose( probe );
			if ( size > MAX_BYTES )
			{
				remove( old );
				rename( path, old );
			}
		}

		s_file = fopen( path, "a" );
		if ( !s_file )
		{
			s_openFailed = true;
			gEngfuncs.Con_Printf( "mouse log: cannot open %s\n", path );
			return;
		}
		fputs( "\n=== new run ===\n", s_file );
	}

	char stamp[32];
	const time_t now = time( NULL );
	strftime( stamp, sizeof( stamp ), "%d.%m %H:%M:%S", localtime( &now ) );
	fprintf( s_file, "%s ", stamp );

	va_list args;
	va_start( args, fmt );
	vfprintf( s_file, fmt, args );
	va_end( args );

	fputc( '\n', s_file );
	fflush( s_file );
}

int SDLCALL Watch( void *, SDL_Event *event )
{
	switch ( event->type )
	{
	case SDL_MOUSEMOTION: ++s_count.sdlMotion; break;
	case SDL_MOUSEBUTTONDOWN: ++s_count.sdlButtons; break;
	case SDL_MOUSEWHEEL: ++s_count.sdlWheel; break;
	case SDL_KEYDOWN:
		if ( !event->key.repeat )
			++s_count.sdlKeys;
		break;
	case SDL_WINDOWEVENT:
		switch ( event->window.event )
		{
		case SDL_WINDOWEVENT_FOCUS_GAINED: Write( "window: gained keyboard focus" ); break;
		case SDL_WINDOWEVENT_FOCUS_LOST: Write( "window: lost keyboard focus" ); break;
		case SDL_WINDOWEVENT_ENTER: Write( "window: pointer entered" ); break;
		case SDL_WINDOWEVENT_LEAVE: Write( "window: pointer left" ); break;
		case SDL_WINDOWEVENT_MINIMIZED: Write( "window: minimized" ); break;
		case SDL_WINDOWEVENT_RESTORED: Write( "window: restored" ); break;
		}
		break;
	}
	return 1;
}

int Activity( void )
{
	return s_count.sdlMotion + s_count.sdlButtons + s_count.sdlWheel + s_count.sdlKeys + s_count.gameButtons;
}

void WritePause( const char *title, unsigned ms )
{
	Write( "%s %.1f s | SDL: moves=%d buttons=%d wheel=%d keys=%d | game: moves=%d buttons=%d dropped=%d | %s",
	    title, ms / 1000.0, s_count.sdlMotion, s_count.sdlButtons, s_count.sdlWheel, s_count.sdlKeys,
	    s_count.gameMoves, s_count.gameButtons, s_count.gameButtonsIgnored, s_state );
}

void StartPause( unsigned now )
{
	memset( &s_count, 0, sizeof( s_count ) );
	s_lastMove = now;
	s_nextLine = now + QUIET_MS;
	s_activity = 0;
	s_reported = false;
}
}

void MouseLog_Frame( const MouseLogState &state )
{
	const unsigned now = SDL_GetTicks();

	if ( !s_watching )
	{
		SDL_AddEventWatch( Watch, NULL );
		s_watching = true;
		StartPause( now );
		s_lastTick = now;
	}

	char text[sizeof( s_state )];
	snprintf( text, sizeof( text ),
	    "active=%d menu_cursor=%d camera=%d intermission=%d grab=%d key_focus=%d mouse_focus=%d",
	    state.active, state.menuCursor, state.camera, state.intermission, (int)SDL_GetRelativeMouseMode(),
	    SDL_GetKeyboardFocus() != NULL, SDL_GetMouseFocus() != NULL );

	if ( !s_haveState || strcmp( text, s_state ) != 0 )
	{
		strcpy( s_state, text );
		s_haveState = true;
		Write( "state: %s", s_state );
	}

	if ( now - s_lastTick > STALL_MS )
		Write( "frames stalled for %.1f s (hang or loading)", ( now - s_lastTick ) / 1000.0 );
	s_lastTick = now;

	if ( (int)( now - s_nextLine ) >= 0 )
	{
		if ( Activity() != s_activity )
		{
			WritePause( "NO MOVEMENT", now - s_lastMove );
			s_activity = Activity();
			s_reported = true;
		}
		s_nextLine = now + REPEAT_MS;
	}
}

void MouseLog_GameDelta( int dx, int dy )
{
	if ( !dx && !dy )
		return;

	++s_count.gameMoves;
	if ( s_reported )
		WritePause( "movement returned, pause", SDL_GetTicks() - s_lastMove );
	StartPause( SDL_GetTicks() );
}

void MouseLog_GameButtons( int mstate, bool ignored )
{
	int pressed = mstate & ~s_buttons;
	s_buttons   = mstate;
	for ( ; pressed; pressed &= pressed - 1 )
	{
		++s_count.gameButtons;
		if ( ignored )
			++s_count.gameButtonsIgnored;
	}
}

void MouseLog_Note( const char *text )
{
	Write( "%s", text );
}

void MouseLog_Shutdown( void )
{
	if ( s_watching )
		SDL_DelEventWatch( Watch, NULL );
	s_watching = false;
	if ( s_file )
		fclose( s_file );
	s_file = NULL;
}
