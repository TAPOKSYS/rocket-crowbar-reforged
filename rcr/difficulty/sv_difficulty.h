#pragma once

class CBasePlayer;
struct edict_s;
struct entvars_s;

void Difficulty_RegisterWeapons( void );
void Difficulty_Register( void );
void Difficulty_Hello( struct entvars_s *pevPlayer );
void Difficulty_Disconnect( struct edict_s *pEntity );
void Difficulty_Frame( void );
bool Difficulty_Command( struct edict_s *pEntity );
bool Difficulty_IsAdmin( struct edict_s *pEntity );

class CAimAssist
{
  public:
	explicit CAimAssist( CBasePlayer *pPlayer );
	~CAimAssist();

  private:
	CBasePlayer *m_pPlayer;
	float m_flPitch, m_flYaw;
};
