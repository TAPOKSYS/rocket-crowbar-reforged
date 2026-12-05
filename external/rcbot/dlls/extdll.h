/***
*
*	Copyright (c) 1999, 2000 Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
#ifndef EXTDLL_H
#define EXTDLL_H

#ifndef NOMINMAX
#define NOMINMAX
#endif


#include <array>
#include <cassert>

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdarg>
#include <cctype>

#include <memory>
#include <string>

#ifdef _DEBUG
#define DEBUG 1
#endif

#ifdef _WIN32
#pragma warning(disable : 4244)
#pragma warning(disable : 4305)
#pragma warning(disable : 4201)
#pragma warning(disable : 4514)
#pragma warning(disable : 4100)

#define WIN32_LEAN_AND_MEAN
#define NOWINRES
#define NOSERVICE
#define NOMCX
#define NOIME
#include <Windows.h>
#undef near
#undef far
#undef FAR
#define FAR

#elif __linux__
#include <ctype.h>
#include <limits.h>

#define MAX_PATH PATH_MAX

#ifdef __CYGWIN__
#define ULONG unsigned long
#else
#define ULONG ulong
#endif

#ifndef __cplusplus
#define false 0
#define true  1
#endif

#include <algorithm>











#define itoa(a,b,c) std::sprintf(b, "%d", a)

typedef unsigned char BYTE;
#endif

typedef int	func_t;
typedef int	string_t;
typedef float vec_t;

#include "vector.h"

#define vec3_t Vector

#include "const.h"
#include "progdefs.h"
#include "edict.h"

#include "eiface.h"

#include "cdll_dll.h"

#endif
