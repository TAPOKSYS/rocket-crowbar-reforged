#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "rcr/version/version.h"
#include "rcr/version/sv_version.h"

extern int gmsgRcrVer;

void Version_Precache( void )
{
	ALERT( at_console, "Rocket Crowbar Reforged %s\n", RCR_VERSION );
}

void Version_Send( entvars_t *pevPlayer )
{
	if ( pevPlayer->flags & FL_FAKECLIENT )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgRcrVer, NULL, pevPlayer );
	WRITE_STRING( RCR_VERSION );
	MESSAGE_END();
}
