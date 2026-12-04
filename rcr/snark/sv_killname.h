#ifndef SNARK_SV_KILLNAME_H
#define SNARK_SV_KILLNAME_H

class CSnarkKillName
{
  public:
	CSnarkKillName( entvars_t *pevInflictor, const char *pszName ) : m_pevWas( s_pev ), m_pszWas( s_psz )
	{
		s_pev = pevInflictor;
		s_psz = pszName;
	}
	~CSnarkKillName()
	{
		s_pev = m_pevWas;
		s_psz = m_pszWas;
	}
	static const char *Of( entvars_t *pevInflictor ) { return pevInflictor && pevInflictor == s_pev ? s_psz : NULL; }

  private:
	entvars_t *m_pevWas;
	const char *m_pszWas;
	static entvars_t *s_pev;
	static const char *s_psz;
};

const char *Snark_AttackName( entvars_t *pevInflictor );

#endif
