#include "core/extdll.h"
#include "core/util.h"
#include "rcr/grenade/sv_killname.h"

entvars_t *CGrenadeKillName::s_pev;
const char *CGrenadeKillName::s_psz;

const char *Grenade_AttackName( entvars_t *pevInflictor )
{
	return CGrenadeKillName::Of( pevInflictor );
}
