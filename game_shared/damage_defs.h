#ifndef DAMAGE_DEFS_H
#define DAMAGE_DEFS_H


#define DMG_GENERIC 0
#define DMG_CRUSH ( 1 << 0 )
#define DMG_BULLET ( 1 << 1 )
#define DMG_SLASH ( 1 << 2 )
#define DMG_BURN ( 1 << 3 )
#define DMG_FREEZE ( 1 << 4 )
#define DMG_FALL ( 1 << 5 )
#define DMG_BLAST ( 1 << 6 )
#define DMG_CLUB ( 1 << 7 )
#define DMG_SHOCK ( 1 << 8 )
#define DMG_SONIC ( 1 << 9 )
#define DMG_ENERGYBEAM ( 1 << 10 )
#define DMG_NEVERGIB ( 1 << 12 )
#define DMG_ALWAYSGIB ( 1 << 13 )

#define DMG_TIMEBASED ( ~( 0xff003fff ) )

#define DMG_DROWN ( 1 << 14 )
#define DMG_FIRSTTIMEBASED DMG_DROWN

#define DMG_PARALYZE ( 1 << 15 )
#define DMG_NERVEGAS ( 1 << 16 )
#define DMG_POISON ( 1 << 17 )
#define DMG_RADIATION ( 1 << 18 )
#define DMG_DROWNRECOVER ( 1 << 19 )
#define DMG_ACID ( 1 << 20 )
#define DMG_SLOWBURN ( 1 << 21 )
#define DMG_SLOWFREEZE ( 1 << 22 )
#define DMG_MORTAR ( 1 << 23 )

#define DMG_IGNITE ( 1 << 24 )
#define DMG_RADIUS_MAX ( 1 << 25 )
#define DMG_RADIUS_QUAKE ( 1 << 26 )
#define DMG_IGNOREARMOR ( 1 << 27 )
#define DMG_AIMED ( 1 << 28 )
#define DMG_WALLPIERCING ( 1 << 29 )
#define DMG_CALTROP ( 1 << 30 )
#define DMG_HALLUC ( 1 << 31 )

#define DMG_GIB_CORPSE ( DMG_CRUSH | DMG_FALL | DMG_BLAST | DMG_SONIC | DMG_CLUB )

#define DMG_SHOWNHUD ( DMG_POISON | DMG_ACID | DMG_FREEZE | DMG_SLOWFREEZE | DMG_DROWN | DMG_BURN | DMG_SLOWBURN | DMG_NERVEGAS | DMG_RADIATION | DMG_SHOCK )

#define PARALYZE_DURATION 2
#define PARALYZE_DAMAGE 1.0

#define NERVEGAS_DURATION 2
#define NERVEGAS_DAMAGE 5.0

#define POISON_DURATION 5
#define POISON_DAMAGE 2.0

#define RADIATION_DURATION 2
#define RADIATION_DAMAGE 1.0

#define ACID_DURATION 2
#define ACID_DAMAGE 5.0

#define SLOWBURN_DURATION 2
#define SLOWBURN_DAMAGE 1.0

#define SLOWFREEZE_DURATION 2
#define SLOWFREEZE_DAMAGE 1.0

#endif
