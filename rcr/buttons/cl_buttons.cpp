#include "hud.h"
#include "cl_util.h"
#include <SDL2/SDL_video.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include "rcr/buttons/cl_buttons.h"
#include "rcr/buttons/match.h"

#ifdef _WIN32
#define GLCALL __stdcall
#else
#define GLCALL
#endif

namespace
{
const char *const PACK = "gfx/rcr/buttons.bin";
const unsigned GL_2D = 0x0DE1, GL_BINDING_2D = 0x8069, GL_WIDTH_ = 0x1000, GL_HEIGHT_ = 0x1001;
const unsigned GL_RGB_ = 0x1907, GL_RGBA_ = 0x1908, GL_BYTE_U = 0x1401, GL_PACK_ALIGN = 0x0D05, GL_UNPACK_ALIGN = 0x0CF5;
const unsigned LAST_TEXTURE = 16384;
const int BIGGEST_ORIGINAL = 256;

#ifdef _WIN32
#define GLCALL __stdcall
#else
#define GLCALL
#endif

struct Gl
{
	unsigned char ( GLCALL *IsTexture )( unsigned );
	void ( GLCALL *GetIntegerv )( unsigned, int * );
	void ( GLCALL *BindTexture )( unsigned, unsigned );
	void ( GLCALL *GetTexLevelParameteriv )( unsigned, int, unsigned, int * );
	void ( GLCALL *GetTexImage )( unsigned, int, unsigned, unsigned, void * );
	void ( GLCALL *TexImage2D )( unsigned, int, int, int, int, int, unsigned, unsigned, const void * );
	void ( GLCALL *PixelStorei )( unsigned, int );
} gl;

struct Entry
{
	char name[17];
	int w, h;
	const unsigned char *thumb, *rgb;
};

bool s_pending = true;

template <class F> bool Load( F &f, const char *name )
{
	f = reinterpret_cast<F>( SDL_GL_GetProcAddress( name ) );
	return f != nullptr;
}

bool LoadGl()
{
	return Load( gl.IsTexture, "glIsTexture" ) && Load( gl.GetIntegerv, "glGetIntegerv" ) && Load( gl.BindTexture, "glBindTexture" )
		&& Load( gl.GetTexLevelParameteriv, "glGetTexLevelParameteriv" ) && Load( gl.GetTexImage, "glGetTexImage" )
		&& Load( gl.TexImage2D, "glTexImage2D" ) && Load( gl.PixelStorei, "glPixelStorei" );
}

bool ReadPack( const unsigned char *data, int length, std::vector<Entry> &out )
{
	unsigned count = 0;
	if ( length < 8 || memcmp( data, "RCRB", 4 ) )
		return false;
	memcpy( &count, data + 4, 4 );
	int at = 8;
	for ( unsigned i = 0; i < count; ++i )
	{
		unsigned short size[2];
		if ( at + 20 + BUTTONS_THUMB_BYTES > length )
			return false;
		Entry e = {};
		memcpy( e.name, data + at, 16 );
		memcpy( size, data + at + 16, 4 );
		e.w = size[0];
		e.h = size[1];
		e.thumb = data + at + 20;
		e.rgb = e.thumb + BUTTONS_THUMB_BYTES;
		at += 20 + BUTTONS_THUMB_BYTES;
		if ( e.w <= 0 || e.h <= 0 || e.w > 1024 || e.h > 1024 || at + e.w * e.h * 3 > length )
			return false;
		at += e.w * e.h * 3;
		out.push_back( e );
	}
	return true;
}

void Upload( const Entry &e, float gamma )
{
	unsigned char curve[256];
	for ( int i = 0; i < 256; ++i )
		curve[i] = (unsigned char)( 255.0f * powf( i / 255.0f, gamma ) + 0.5f );
	int w = e.w, h = e.h;
	std::vector<unsigned char> level( w * h * 4 );
	for ( int i = 0; i < w * h; ++i )
	{
		for ( int c = 0; c < 3; ++c )
			level[i * 4 + c] = curve[e.rgb[i * 3 + c]];
		level[i * 4 + 3] = 255;
	}
	for ( int mip = 0; ; ++mip )
	{
		gl.TexImage2D( GL_2D, mip, GL_RGBA_, w, h, 0, GL_RGBA_, GL_BYTE_U, level.data() );
		if ( w == 1 && h == 1 )
			break;
		const int nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
		std::vector<unsigned char> next( nw * nh * 4 );
		for ( int y = 0; y < nh; ++y )
			for ( int x = 0; x < nw; ++x )
				for ( int c = 0; c < 4; ++c )
				{
					const int x1 = w > 1 ? x * 2 + 1 : 0, y1 = h > 1 ? y * 2 + 1 : 0;
					next[( y * nw + x ) * 4 + c] = (unsigned char)( ( level[( y * 2 * w + x * 2 ) * 4 + c] + level[( y * 2 * w + x1 ) * 4 + c]
						+ level[( y1 * w + x * 2 ) * 4 + c] + level[( y1 * w + x1 ) * 4 + c] + 2 ) / 4 );
				}
		level.swap( next );
		w = nw;
		h = nh;
	}
}

bool SensibleSize( int n ) { return n >= 16 && n <= BIGGEST_ORIGINAL; }

void Replace( FILE *log )
{
	int length = 0;
	unsigned char *data = gEngfuncs.COM_LoadFile( (char *)PACK, 5, &length );
	std::vector<Entry> pack;
	if ( !data || !ReadPack( data, length, pack ) )
	{
		if ( log )
			fprintf( log, "no good %s (length %d)\n", PACK, length );
		if ( data )
			gEngfuncs.COM_FreeFile( data );
		return;
	}
	int bound = 0, packAlign = 4, unpackAlign = 4, textures = 0, read = 0, replaced = 0;
	gl.GetIntegerv( GL_BINDING_2D, &bound );
	gl.GetIntegerv( GL_PACK_ALIGN, &packAlign );
	gl.GetIntegerv( GL_UNPACK_ALIGN, &unpackAlign );
	gl.PixelStorei( GL_PACK_ALIGN, 1 );
	gl.PixelStorei( GL_UNPACK_ALIGN, 1 );
	std::vector<unsigned char> pixels;
	for ( unsigned id = 1; id <= LAST_TEXTURE; ++id )
	{
		if ( !gl.IsTexture( id ) )
			continue;
		++textures;
		gl.BindTexture( GL_2D, id );
		int w = 0, h = 0;
		gl.GetTexLevelParameteriv( GL_2D, 0, GL_WIDTH_, &w );
		gl.GetTexLevelParameteriv( GL_2D, 0, GL_HEIGHT_, &h );
		if ( !SensibleSize( w ) || !SensibleSize( h ) )
			continue;
		pixels.resize( w * h * 3 );
		gl.GetTexImage( GL_2D, 0, GL_RGB_, GL_BYTE_U, pixels.data() );
		++read;
		unsigned char seen[BUTTONS_THUMB_BYTES];
		ButtonsThumb( pixels.data(), w, h, seen );
		const Entry *best = nullptr;
		float bestError = 0, bestGamma = 1;
		for ( const Entry &e : pack )
		{
			const float shape = (float)w * e.h / ( (float)h * e.w );
			float error, gamma;
			if ( shape < 0.45f || shape > 2.2f || !ButtonsMatch( e.thumb, seen, &error, &gamma ) )
				continue;
			if ( !best || error < bestError )
			{
				best = &e;
				bestError = error;
				bestGamma = gamma;
			}
		}
		if ( !best )
			continue;
		Upload( *best, bestGamma );
		++replaced;
		if ( log )
			fprintf( log, "  %-16s texture %u %dx%d -> %dx%d error %.1f gamma %.2f\n", best->name, id, w, h, best->w, best->h, bestError, bestGamma );
	}
	gl.BindTexture( GL_2D, (unsigned)bound );
	gl.PixelStorei( GL_PACK_ALIGN, packAlign );
	gl.PixelStorei( GL_UNPACK_ALIGN, unpackAlign );
	gEngfuncs.COM_FreeFile( data );
	if ( log )
		fprintf( log, "textures %d, looked at %d, replaced %d\n", textures, read, replaced );
}
}

void Buttons_NewMap()
{
	s_pending = true;
}

void Buttons_Frame()
{
	if ( !s_pending )
		return;
	const char *level = gEngfuncs.pfnGetLevelName();
	if ( !level || !level[0] )
		return;
	s_pending = false;
	char path[512];
	snprintf( path, sizeof( path ), "%s/buttons.log", gEngfuncs.pfnGetGameDirectory() );
	FILE *log = fopen( path, "a" );
	if ( log )
		fprintf( log, "map %s\n", level );
	if ( LoadGl() )
		Replace( log );
	else if ( log )
		fprintf( log, "no GL functions\n" );
	if ( log )
		fclose( log );
}
