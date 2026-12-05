

/*
 * Copyright (c) 2001-2003 Will Day <willday@hpgx.net>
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

#ifndef SUPPORT_META_H
#define SUPPORT_META_H

#include <string>
#include <cstring>
#include <algorithm>
#include <sys/types.h>
#include <sys/stat.h>

#include "osdep.h"

void do_exit(int exitval) noexcept;



#if 0
#define STRNCPY(dst, src, size) \
	do { strcpy(dst, "\0"); strncat(dst, src, size-1); } while(0)
#endif

#if 0
#define STRNCPY(dst, src, size) \
	(strcpy(dst, "\0"), strncat(dst, src, size-1))
#endif

inline char* STRNCPY(char* dst, const char* src, const int size) noexcept {
    std::fill_n(dst, size, '\0');
    std::copy_n(src, min(size - 1, static_cast<int>(std::strlen(src))), dst);
    return dst;
}

inline int strmatch(const char* s1, const char* s2) noexcept {
    return (s1 && s2) ? !std::strcmp(s1, s2) : 0;
}

inline int strnmatch(const char* s1, const char* s2, const size_t n) noexcept {
    return (s1 && s2) ? !std::strncmp(s1, s2, n) : 0;
}

inline int strcasematch(const char* s1, const char* s2) noexcept {
    return (s1 && s2) ? !strcasecmp(s1, s2) : 0;
}

inline int strncasematch(const char* s1, const char* s2, const size_t n) noexcept {
    return (s1 && s2) ? !strncasecmp(s1, s2, n) : 0;
}

inline int old_valid_file(char* path) noexcept {
    int len;
    char* cp = reinterpret_cast<char*>(LOAD_FILE_FOR_ME(path, &len));
    const int ret = (cp && len) ? 1 : 0;
    FREE_FILE(cp);
    return ret;
}

int valid_gamedir_file(const char* path);
char* full_gamedir_path(const char* path, char* fullpath);

#define STRINGIZE(name, len) (#name + (len))

constexpr int MAX_DESC_LEN = 256;

constexpr int MAX_STRBUF_LEN = 1024;

#endif
