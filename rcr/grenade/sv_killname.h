#ifndef GRENADE_SV_KILLNAME_H
#define GRENADE_SV_KILLNAME_H

class CGrenadeKillName
{
  public:
	CGrenadeKillName( entvars_t *pevInflictor, const char *pszName ) : m_pevWas( s_pev ), m_pszWas( s_psz )
	{
		s_pev = pevInflictor;
		s_psz = pszName;
	}
	~CGrenadeKillName()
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

const char *Grenade_AttackName( entvars_t *pevInflictor );

#endif
