#ifndef AIRCRAFT_FX_H
#define AIRCRAFT_FX_H

#include "core/extdll.h"
#include "core/util.h"

void Aircraft_FallingEffects( const Vector &vecOrigin, int modelIndexFireball, int modelIndexSmoke, int msgType = MSG_PVS );

void Aircraft_BreakModel( const Vector &vecPos, const Vector &vecSize, const Vector &vecVelocity,
                          int iRandomization, int iModelIndex, int iCount, int iDuration, int iFlags = 0x02 , int msgType = MSG_PVS );

void Aircraft_CrashBlastCylinder( const Vector &vecOrigin, int iSpriteTexture, int msgType = MSG_PVS );

void Aircraft_CrashExplosionSprite( const Vector &vecPos, int iSpriteIndex, int iScale, int iBrightness = 255, int msgType = MSG_PVS );

void Aircraft_CrashSmoke( const Vector &vecPos, int iSmokeIndex, int iScale, int iFramerate, int msgType = MSG_PVS );

#endif
