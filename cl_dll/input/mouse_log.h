#ifndef MOUSE_LOG_H
#define MOUSE_LOG_H

struct MouseLogState
{
	int active;
	int menuCursor;
	int camera;
	int intermission;
};

void MouseLog_Frame( const MouseLogState &state );
void MouseLog_GameDelta( int dx, int dy );
void MouseLog_GameButtons( int mstate, bool ignored );
void MouseLog_Note( const char *text );
void MouseLog_Shutdown( void );

void IN_MouseLogFrame( void );

#endif
