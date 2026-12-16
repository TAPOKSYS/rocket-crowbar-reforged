#pragma once

struct edict_s;
class CBaseEntity;
class CBasePlayer;

bool TestMode_Command( struct edict_s *pEntity );
void TestMode_Set( struct edict_s *pEntity, bool enabled );
void TestMode_Send( struct edict_s *pEntity );
void TestMode_Disconnect( struct edict_s *pEntity );
void TestMode_Spawn( CBasePlayer *pPlayer );
bool TestMode_BlocksEffects( CBaseEntity *pEntity );
