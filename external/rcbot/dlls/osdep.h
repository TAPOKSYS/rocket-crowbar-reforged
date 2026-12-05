

/*
 * Copyright (c) 2001-2006 Will Day <willday@hpgx.net>
 *
 *    This file is part of Metamod.
 *
 *    Metamod is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    Metamod is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with Metamod; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */

#ifndef OSDEP_H
#define OSDEP_H

#include <cstring>
#include <ctype.h>
#include <errno.h>


#include "comp_dep.h"
#include "types_meta.h"
#include "mreg.h"
#include "log_meta.h"

#ifdef linux
#define PLATFORM	"linux"
#  if defined(__x86_64__) || defined(__amd64__)
#define PLATFORM_SPC	"lin64"
#  else
#define PLATFORM_SPC	"lin32"
#  endif
#define PLATFORM_DLEXT	".so"
#elif defined(_WIN32)
#define PLATFORM	"mswin"
#define PLATFORM_SPC	"win32"
#define PLATFORM_DLEXT	".dll"
#elif defined (__APPLE__)
#define PLATFORM	"macosx"
#  if defined(__x86_64__) || defined(__amd64__)
#define PLATFORM_SPC	"mac64"
#  else
#define PLATFORM_SPC	"mac32"
#  endif
#define PLATFORM_DLEXT	".dylib"
#else
#error "OS unrecognized"
#endif



#undef DLLEXPORT
#ifdef _WIN32
#define DLLEXPORT	__declspec(dllexport)
#elif defined(linux) || defined (__APPLE__)
#define DLLEXPORT	__attribute__((visibility("default")))
#define WINAPI
#endif

#define C_DLLEXPORT		extern "C" DLLEXPORT

#ifdef FIX_VARARG_ENGINE_API_WARPERS
int DLLINTERNAL safe_vsnprintf(char* s, size_t n, const char* format, va_list ap);
int DLLINTERNAL safe_snprintf(char* s, size_t n, const char* format, ...);
#endif
void DLLINTERNAL safevoid_vsnprintf(char* s, size_t n, const char* format, va_list ap);
void DLLINTERNAL safevoid_snprintf(char* s, size_t n, const char* format, ...);

extern mBOOL dlclose_handle_invalid DLLHIDDEN;
#ifdef linux
#include <dlfcn.h>
typedef void* DLHANDLE;
typedef void* DLFUNC;
inline DLHANDLE DLLINTERNAL DLOPEN(const char* filename) {
	return(dlopen(filename, RTLD_NOW));
}
inline DLFUNC DLLINTERNAL DLSYM(DLHANDLE handle, const char* string) {
	return(dlsym(handle, string));
}
inline int DLLINTERNAL DLCLOSE(DLHANDLE handle) {
	if (!handle) {
		dlclose_handle_invalid = mTRUE;
		return(1);
	}

	dlclose_handle_invalid = mFALSE;
	return(dlclose(handle));
}
inline const char* DLLINTERNAL DLERROR(void) {
	if (dlclose_handle_invalid)
		return("Invalid handle.");
	return(dlerror());
}
#elif defined(_WIN32)
typedef HINSTANCE DLHANDLE;
typedef FARPROC DLFUNC;
inline DLHANDLE DLLINTERNAL DLOPEN(const char* filename) {
	return(LoadLibraryA(filename));
}
inline DLFUNC DLLINTERNAL DLSYM(DLHANDLE handle, const char* string) {
	return(GetProcAddress(handle, string));
}
inline int DLLINTERNAL DLCLOSE(DLHANDLE handle) {
	if (!handle) {
		dlclose_handle_invalid = mTRUE;
		return(1);
	}

	dlclose_handle_invalid = mFALSE;

	return(~FreeLibrary(handle));
}
char* DLLINTERNAL str_GetLastError();
inline const char* DLLINTERNAL DLERROR() {
	if (dlclose_handle_invalid)
		return("Invalid handle.");
	return(str_GetLastError());
}
#endif
const char* DLLINTERNAL DLFNAME(void* memptr);
mBOOL DLLINTERNAL IS_VALID_PTR(void* memptr);

mBOOL DLLINTERNAL os_safe_call(REG_CMD_FN pfn);

#ifdef _WIN32
#define strtok_r(s, delim, ptrptr)	my_strtok_r(s, delim, ptrptr)
char* DLLINTERNAL my_strtok_r(char* s, const char* delim, char** ptrptr);
#endif

#ifdef linux
#define strlwr(s) my_strlwr(s)
char* DLLINTERNAL my_strlwr(char* s);
#endif

#ifdef linux
#include <limits.h>
#elif defined(_WIN32)
#include <stdlib.h>
#define NAME_MAX	_MAX_FNAME

#ifndef PATH_MAX
#  define PATH_MAX	_MAX_PATH
#endif
#endif

#ifdef linux
#include <unistd.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#elif defined(_WIN32)
#define snprintf	_snprintf
#define vsnprintf	_vsnprintf
#define sleep(x)	Sleep((x)*1000)
#define unlink		_unlink
#define strlwr		_strlwr
#define strdup		_strdup
#define strcasecmp	_stricmp
#define strncasecmp	_strnicmp
#define getcwd		_getcwd
#include <io.h>
#include <direct.h>
#endif

#if !defined WIN32 && !defined _MSC_VER
#include <unistd.h>
#endif

#include <sys/stat.h>
#ifndef S_ISREG
#define S_ISREG(m)	((m) & S_IFREG)
#endif
#ifdef _WIN32
#ifndef S_IRUSR
#define S_IRUSR _S_IREAD
#endif
#ifndef S_IWUSR
#define S_IWUSR _S_IWRITE
#endif

#ifndef S_IRGRP
#define S_IRGRP S_IRUSR
#endif
#ifndef S_IWGRP
#define S_IWGRP S_IWUSR
#endif
#endif

#ifdef linux
#define normalize_pathname(a)
#elif defined(_WIN32)
void DLLINTERNAL normalize_pathname(char* path);
#endif

inline mBOOL DLLINTERNAL is_absolute_path(const char* path) {
	if (path[0] == '/') return(mTRUE);
#ifdef _WIN32
	if (path[1] == ':') return(mTRUE);
	if (path[0] == '\\') return(mTRUE);
#endif
	return(mFALSE);
}

#ifdef _WIN32
char* DLLINTERNAL realpath(const char* file_name, char* resolved_name);
#endif

inline const char* DLLINTERNAL str_os_error() {
#ifdef linux
	return(std::strerror(errno));
#elif defined(_WIN32)
	return(str_GetLastError());
#endif
}

#endif
