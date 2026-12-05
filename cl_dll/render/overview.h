//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============

#ifndef OVERVIEW_H
#define OVERVIEW_H
#pragma once

class CHudOverview : public CHudBase
{
  public:
	int Init();
	int VidInit();

	int Draw( float flTime );
	void InitHUDData( void );

  private:
	HSPRITE m_hsprPlayer;
	HSPRITE m_hsprViewcone;
};

#endif
