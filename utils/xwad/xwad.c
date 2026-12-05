#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdarg.h>

#include "cmdlib.h"

#include "wadlib.h"
#include "lbmlib.h"
#include "mathlib.h"
#include "bsplib.h"

#define MAXLUMP ( 640 * 480 * 85 / 64 )

byte inbuffer[MAXLUMP];
byte outbuffer[( 640 + 320 ) * 480];

extern FILE *wadhandle;

int main( int argc, char **argv )
{
	int i, j;
	miptex_t *qtex;
	int t;
	int width, height;
	int width2;
	byte *psrc, *pdest;
	char filename[1024];

	if ( argc < 2 )
	{
		printf( "%s <wadfile> [image names]\n", argv[0] );
		exit( 1 );
	}

	W_OpenWad( argv[1] );

	for ( i = 0; i < numlumps; i++ )
	{
		for ( j = 2; j < argc; j++ )
		{
			if ( stricmp( lumpinfo[i].name, argv[j] ) == 0 )
				break;
		}
		if ( argc == 2 || j < argc )
		{
			printf( "extracting %s @ %d  size %d\n", lumpinfo[i].name, lumpinfo[i].filepos, lumpinfo[i].size );
			fseek( wadhandle, lumpinfo[i].filepos, SEEK_SET );
			SafeRead( wadhandle, inbuffer, lumpinfo[i].size );

			qtex   = (miptex_t *)inbuffer;
			width  = LittleLong( qtex->width );
			height = LittleLong( qtex->height );

			width2 = width + width / 2;
			memset( outbuffer, 0, height * width2 );

			psrc  = inbuffer + LittleLong( qtex->offsets[0] );
			pdest = outbuffer;
			for ( t = 0; t < height; t++ )
			{
				memcpy( pdest + t * width2, psrc + t * width, width );
			}

			psrc  = inbuffer + LittleLong( qtex->offsets[1] );
			pdest = outbuffer + width;
			for ( t = 0; t < height / 2; t++ )
			{
				memcpy( pdest + t * width2, psrc + t * width / 2, width / 2 );
			}

			psrc  = inbuffer + LittleLong( qtex->offsets[2] );
			pdest = outbuffer + ( height / 2 ) * width2 + width;
			for ( t = 0; t < height / 4; t++ )
			{
				memcpy( pdest + t * width2, psrc + t * width / 4, width / 4 );
			}

			psrc  = inbuffer + LittleLong( qtex->offsets[3] );
			pdest = outbuffer + ( height / 2 ) * width2 + width + width / 4;
			for ( t = 0; t < height / 8; t++ )
			{
				memcpy( pdest + t * width2, psrc + t * width / 8, width / 8 );
			}

			sprintf( filename, "%s.bmp", qtex->name );

			WriteBMPfile( filename, outbuffer, width2, height, inbuffer + LittleLong( qtex->offsets[3] ) + width * height / 64 + 2 );
		}
	}

	return 0;
}

























































