#ifndef CROSSBOW_GAS_TICK_H
#define CROSSBOW_GAS_TICK_H

constexpr float CROSSBOW_GAS_TICK = 0.5f;

inline bool Crossbow_GasTickReady( float flNow, float flLastTick )
{
	return flNow < flLastTick || flNow - flLastTick >= CROSSBOW_GAS_TICK - 0.001f;
}

#endif
