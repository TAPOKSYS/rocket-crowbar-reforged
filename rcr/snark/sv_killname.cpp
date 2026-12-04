#include "core/extdll.h"
#include "core/util.h"
#include "rcr/snark/sv_killname.h"

entvars_t *CSnarkKillName::s_pev;
const char *CSnarkKillName::s_psz;

const char *Snark_AttackName( entvars_t *pevInflictor )
{
	return CSnarkKillName::Of( pevInflictor );
}
