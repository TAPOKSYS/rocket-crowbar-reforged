#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "weapons/weapon_base.h"
#include "weapons/ammo_base.h"
#include "items/item_registry.h"
#include "core/player.h"
#include "gameplay/gamerules.h"

#define SNIPER_AMMO_GIVE 5

IMPLEMENT_SIMPLE_AMMO( CSniperAmmo, ammo_sniper, "models/w_sniperammo.mdl", "357", SNIPER_AMMO_GIVE, _357_MAX_CARRY, "items/9mmclip1.wav" )
