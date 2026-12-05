//========= Copyright � 1996-2001, Valve LLC, All rights reserved. ============

#ifndef BASETYPES_H
#define BASETYPES_H
#ifdef _WIN32
#pragma once
#endif

#include "archtypes.h"

#ifndef NULL
#define NULL 0
#endif

#ifndef stackalloc
#define stackalloc _alloca
#endif

#pragma warning( disable : 4514 )
#pragma warning( disable : 4100 )
#pragma warning( disable : 4127 )
#pragma warning( disable : 4512 )
#pragma warning( disable : 4611 )
#pragma warning( disable : 4706 )
#pragma warning( disable : 4710 )
#pragma warning( disable : 4702 )
#pragma warning( disable : 4505 )
#pragma warning( disable : 4239 )
#pragma warning( disable : 4097 )
#pragma warning( disable : 4324 )

#define M_PI 3.14159265358979323846

#ifndef EXPORT
#ifdef _WIN32
#define EXPORT _declspec( dllexport )
#else
#define EXPORT __attribute__( ( visibility( "default" ) ) )
#endif
#endif

#include "minmax.h"

#ifndef FALSE
#define FALSE 0
#define TRUE ( !FALSE )
typedef int BOOL;
#endif
#ifndef WIN32
typedef uint32 ULONG;
#endif
typedef unsigned char BYTE;
typedef unsigned char byte;
typedef unsigned short word;
typedef unsigned short ucs2;

typedef unsigned int string_t;

typedef float vec_t;

typedef vec_t vec2_t[2];

#ifndef __cplusplus
#define true TRUE
#define false FALSE
#endif


#ifdef __cplusplus
inline uint32 const &FloatBits( vec_t const &f )
{
	return *reinterpret_cast< uint32 const * >( &f );
}

inline vec_t BitsToFloat( uint32 i )
{
	return *reinterpret_cast< vec_t * >( &i );
}

inline bool IsFinite( vec_t f )
{
	return ( ( FloatBits( f ) & 0x7F800000 ) != 0x7F800000 );
}

#define FLOAT32_NAN_BITS (uint32)0x7FC00000
#define FLOAT32_NAN BitsToFloat( FLOAT32_NAN_BITS )

#define VEC_T_NAN FLOAT32_NAN

#endif


#if defined( _WIN32 ) && !defined( WINDED )

#if defined( _M_IX86 )
#define __i386__ 1
#endif

#pragma warning( disable : 4244 )
#pragma warning( disable : 4305 )

#endif

#if !defined( id386 )
#if defined __i386__ && defined( _WIN32 ) && _MSC_VER <= 1200
#define id386 1
#else
#define id386 0
#endif
#endif

#ifndef UNUSED
#define UNUSED( x ) ( x = x )
#endif

typedef struct vrect_s
{
	int x, y, width, height;
	struct vrect_s *pnext;
} vrect_t;


#endif
