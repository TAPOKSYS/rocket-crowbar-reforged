#include "core/extdll.h"
#include "core/util.h"
#include "rcr/egon/sv_killname.h"

entvars_t *CEgonKillName::s_pev;
const char *CEgonKillName::s_psz;

const char *Egon_AttackName( entvars_t *pevInflictor )
{
	return CEgonKillName::Of( pevInflictor );
}
