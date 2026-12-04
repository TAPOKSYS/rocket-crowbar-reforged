// The one contract between the game (hl.so) and the bot (rcbot.so). Both include this file.
// Change the table -> raise RCBOT_HOST_VERSION: a mismatched pair then runs without bots.
#ifndef RCBOT_HOST_H
#define RCBOT_HOST_H

#define RCBOT_HOST_VERSION 3

struct edict_s;
struct entvars_s;

typedef struct rcbot_host_s
{
	int version;
	int size;

	int (*GetEntityAPI)(void* pDllFunctions, int interfaceVersion); // the game's own table
	void (*player)(struct entvars_s* pev);

	int (*TripBeams)(float (*pOut)[7], int iMax);
	int (*TripAmmo)(struct edict_s* pEdict);
	void (*TripCount)(const struct edict_s* pOwner, int* piOwn, int* piAll);
	bool (*DoorEnds)(struct edict_s* pDoor, float* pClosed, float* pOpen);
	bool (*ButtonReady)(struct edict_s* pButton);
	bool (*Allied)(struct edict_s* pOne, struct edict_s* pOther); // a headcrab's servant and his master
	bool (*Servant)(struct edict_s* pEdict); // serves a headcrab's master now
} rcbot_host_t;

#endif
