/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 ****/

#include "bsp5.h"







int WriteClipNodes_r( node_t *node )
{
	int i, c;
	dclipnode_t *cn;
	int num;

	if ( node->planenum == -1 )
	{
		num = node->contents;
		free( node->markfaces );
		free( node );
		return num;
	}

	if ( numclipnodes == MAX_MAP_CLIPNODES )
		Error( "MAX_MAP_CLIPNODES" );
	c  = numclipnodes;
	cn = &dclipnodes[numclipnodes];
	numclipnodes++;
	if ( node->planenum & 1 )
		Error( "WriteClipNodes_r: odd planenum" );
	cn->planenum = node->planenum;
	for ( i = 0; i < 2; i++ )
		cn->children[i] = WriteClipNodes_r( node->children[i] );

	free( node );
	return c;
}








void WriteClipNodes( node_t *nodes )
{
	WriteClipNodes_r( nodes );
}






void WriteDrawLeaf( node_t *node )
{
	face_t **fp, *f;
	dleaf_t *leaf_p;

	leaf_p = &dleafs[numleafs];
	numleafs++;

	leaf_p->contents = node->contents;

	VectorCopy( node->mins, leaf_p->mins );
	VectorCopy( node->maxs, leaf_p->maxs );

	leaf_p->visofs = -1;

	leaf_p->firstmarksurface = nummarksurfaces;

	for ( fp = node->markfaces; *fp; fp++ )
	{
		f = *fp;
		do
		{
			dmarksurfaces[nummarksurfaces] = f->outputnumber;
			if ( nummarksurfaces >= MAX_MAP_MARKSURFACES )
				Error( "nummarksurfaces == MAX_MAP_MARKSURFACES" );
			nummarksurfaces++;
			f = f->original;
		} while ( f );
	}
	free( node->markfaces );

	leaf_p->nummarksurfaces = nummarksurfaces - leaf_p->firstmarksurface;
}





void WriteFace( face_t *f )
{
	dface_t *df;
	int i;
	int e;

	f->outputnumber = numfaces;

	df = &dfaces[numfaces];
	if ( numfaces >= MAX_MAP_FACES )
		Error( "numfaces == MAX_MAP_FACES" );
	numfaces++;

	df->planenum  = f->planenum & ( ~1 );
	df->side      = f->planenum & 1;
	df->firstedge = numsurfedges;
	df->numedges  = f->numpoints;
	df->texinfo   = f->texturenum;
	for ( i = 0; i < f->numpoints; i++ )
	{
		e = GetEdge( f->pts[i], f->pts[( i + 1 ) % f->numpoints], f );
		if ( numsurfedges >= MAX_MAP_SURFEDGES )
			Error( "numsurfedges == MAX_MAP_SURFEDGES" );
		dsurfedges[numsurfedges] = e;
		numsurfedges++;
	}
}





void WriteDrawNodes_r( node_t *node )
{
	dnode_t *n;
	int i;
	face_t *f, *next;

	if ( numnodes == MAX_MAP_NODES )
		Error( "numnodes == MAX_MAP_NODES" );
	n = &dnodes[numnodes];
	numnodes++;

	VectorCopy( node->mins, n->mins );
	VectorCopy( node->maxs, n->maxs );

	if ( node->planenum & 1 )
		Error( "WriteDrawNodes_r: odd planenum" );
	n->planenum  = node->planenum;
	n->firstface = numfaces;

	for ( f = node->faces; f; f = f->next )
		WriteFace( f );

	n->numfaces = numfaces - n->firstface;

	for ( i = 0; i < 2; i++ )
	{
		if ( node->children[i]->planenum == -1 )
		{
			if ( node->children[i]->contents == CONTENTS_SOLID )
				n->children[i] = -1;
			else
			{
				n->children[i] = -( numleafs + 1 );
				WriteDrawLeaf( node->children[i] );
			}
		}
		else
		{
			n->children[i] = numnodes;
			WriteDrawNodes_r( node->children[i] );
		}
	}
}





void FreeDrawNodes_r( node_t *node )
{
	int i;
	face_t *f, *next;

	for ( i = 0; i < 2; i++ )
		if ( node->children[i]->planenum != -1 )
			FreeDrawNodes_r( node->children[i] );

	for ( f = node->faces; f; f = next )
	{
		next = f->next;
		FreeFace( f );
	}

	free( node );
}








void WriteDrawNodes( node_t *headnode )
{
	if ( headnode->contents < 0 )
		WriteDrawLeaf( headnode );
	else
	{
		WriteDrawNodes_r( headnode );
		FreeDrawNodes_r( headnode );
	}
}






void BeginBSPFile( void )
{
	nummodels       = 0;
	numfaces        = 0;
	numnodes        = 0;
	numclipnodes    = 0;
	numvertexes     = 0;
	nummarksurfaces = 0;
	numsurfedges    = 0;

	numedges = 1;

	numleafs           = 1;
	dleafs[0].contents = CONTENTS_SOLID;
}





void FinishBSPFile( void )
{
	int i;

	qprintf( "--- FinishBSPFile ---\n" );

	if ( verbose )
		PrintBSPFileSizes();
	WriteBSPFile( bspfilename );
}
