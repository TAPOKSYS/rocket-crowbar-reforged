/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 ****/


#include "cmdlib.h"
#include "mathlib.h"
#include "bspfile.h"
#include "threads.h"

#define BOGUS_RANGE 18000

#define SIDESPACE 24


typedef struct
{
	int numpoints;
	vec3_t points[8];
} winding_t;

#define MAX_POINTS_ON_WINDING 128

winding_t *BaseWindingForPlane( dplane_t *p );
winding_t *NewWinding( int points );
void FreeWinding( winding_t *w );
winding_t *CopyWinding( winding_t *w );
winding_t *ClipWinding( winding_t *in, dplane_t *split, qboolean keepon );
void DivideWinding( winding_t *in, dplane_t *split, winding_t **front, winding_t **back );


#define MAXEDGES 48
#define MAXPOINTS 28

typedef struct face_s
{
	struct face_s *next;

	int planenum;
	int texturenum;
	int contents;

	struct face_s *original;
	int outputnumber;
	int numpoints;
	vec3_t pts[MAXEDGES];
} face_t;

typedef struct surface_s
{
	struct surface_s *next;
	int planenum;
	vec3_t mins, maxs;
	struct node_s *onnode;
	face_t *faces;
} surface_t;

typedef struct
{
	vec3_t mins, maxs;
	surface_t *surfaces;
} surfchain_t;

#define PLANENUM_LEAF -1

typedef struct node_s
{
	surface_t *surfaces;

	vec3_t mins, maxs;

	int planenum;
	struct node_s *children[2];
	face_t *faces;

	int contents;
	face_t **markfaces;
	struct portal_s *portals;
	int visleafnum;
	int valid;
	int occupied;
} node_t;

#define NUM_HULLS 4

face_t *NewFaceFromFace( face_t *in );
void SplitFace( face_t *in, dplane_t *split, face_t **front, face_t **back );



void DivideFacet( face_t *in, dplane_t *split, face_t **front, face_t **back );
void CalcSurfaceInfo( surface_t *surf );
void SubdivideFace( face_t *f, face_t **prevptr );
node_t *SolidBSP( surfchain_t *surfhead );



void MergePlaneFaces( surface_t *plane );
face_t *MergeFaceToList( face_t *face, face_t *list );
face_t *FreeMergeListScraps( face_t *merged );
void MergeAll( surface_t *surfhead );



extern int c_cornerverts;
extern int c_tryedges;
extern face_t *edgefaces[MAX_MAP_EDGES][2];

extern int firstmodeledge;
extern int firstmodelface;

void SubdivideFaces( surface_t *surfhead );

surfchain_t *GatherNodeFaces( node_t *headnode );

void MakeFaceEdges( node_t *headnode );



typedef struct portal_s
{
	dplane_t plane;
	node_t *onnode;
	node_t *nodes[2];
	struct portal_s *next[2];
	winding_t *winding;
} portal_t;

extern node_t outside_node;

void AddPortalToNodes( portal_t *p, node_t *front, node_t *back );
void RemovePortalFromNode( portal_t *portal, node_t *l );
void MakeHeadnodePortals( node_t *node, vec3_t mins, vec3_t maxs );

void WritePortalfile( node_t *headnode );



void GrowNodeRegions( node_t *headnode );



void tjunc( node_t *headnode );



void WriteNodePlanes( node_t *headnode );
void WriteClipNodes( node_t *headnode );
void WriteDrawNodes( node_t *headnode );

void BeginBSPFile( void );
void FinishBSPFile( void );



extern vec3_t draw_mins, draw_maxs;

void Draw_ClearBounds( void );
void Draw_AddToBounds( vec3_t v );
void Draw_DrawFace( face_t *f );
void Draw_ClearWindow( void );
void Draw_SetRed( void );
void Draw_SetGrey( void );
void Draw_SetBlack( void );
void DrawPoint( vec3_t v );

void Draw_SetColor( int c );
void SetColor( int c );
void DrawPortal( portal_t *p );
void DrawLeaf( node_t *l, int color );

void DrawWinding( winding_t *w );
void DrawTri( vec3_t p1, vec3_t p2, vec3_t p3 );



node_t *FillOutside( node_t *node, qboolean leakfile );


extern qboolean drawflag;
extern qboolean nofill;
extern qboolean notjunc;
extern qboolean verbose;
extern qboolean nogfx;
extern qboolean leakonly;
extern qboolean watervis;

extern int subdivide_size;

extern int hullnum;

void qprintf( char *fmt, ... );

extern int valid;

extern char portfilename[1024];
extern char bspfilename[1024];
extern char pointfilename[1024];

extern qboolean worldmodel;

extern face_t *validfaces[MAX_MAP_PLANES];

surfchain_t *SurflistFromValidFaces( void );


face_t *AllocFace( void );
void FreeFace( face_t *f );

struct portal_s *AllocPortal( void );
void FreePortal( struct portal_s *p );

surface_t *AllocSurface( void );
void FreeSurface( surface_t *s );

node_t *AllocNode( void );



void CullStuff( void );
