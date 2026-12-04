#pragma once

class CBaseEntity;
class CBasePlayer;

CBasePlayer *Satchel_LivingPlayer( edict_t *pEdict );
bool Satchel_IsEnemy( CBaseEntity *pOwner, CBaseEntity *pOther );
struct SatchelSteer
{
	int iSide;
	float flUntil;
};
Vector Satchel_Round( CBaseEntity *pSelf, const Vector &vecGoal, SatchelSteer *pSteer );
bool Satchel_Crawl( CBaseEntity *pSelf, const Vector &vecGoal, float flSpeed, float flTime, float *pflFall,
                    float flLedge = 0 );

bool Satchel_Fly( CBaseEntity *pSelf, Vector &vecVelocity, float flTime );
Vector Satchel_CrabThrow( CBaseEntity *pOwner );
