#include "core/extdll.h"
#include "core/util.h"
#include "rcr/crossbow/sv_killname.h"

entvars_t *CCrossbowKillName::s_pev;
const char *CCrossbowKillName::s_psz;

const char *Crossbow_AttackName( entvars_t *pevInflictor )
{
	return CCrossbowKillName::Of( pevInflictor );
}
