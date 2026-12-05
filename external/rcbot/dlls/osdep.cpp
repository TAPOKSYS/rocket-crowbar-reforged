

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

#ifdef linux
#define _GNU_SOURCE
#include <dlfcn.h>
#include <signal.h>
#include <setjmp.h>
#endif

#include <string.h>

#include <extdll.h>

#include "osdep.h"
#include "mreg.h"
#include "log_meta.h"
#include "types_meta.h"
#include "support_meta.h"


#ifdef _WIN32
char *my_strtok_r(char *s, const char *delim, char **ptrptr) {
	char *begin=NULL;
	char *end=NULL;
	char *rest=NULL;
	if(s)
		begin=s;
	else
		begin=*ptrptr;
	if(!begin)
		return(NULL);
	end=strpbrk(begin, delim);
	if(end) {
		*end='\0';
		rest=end+1;
		*ptrptr=rest+strspn(rest, delim);
	}
	else
		*ptrptr=NULL;
	return(begin);
}
#endif


#ifdef _WIN32
char *str_GetLastError(void) {
	static char buf[MAX_STRBUF_LEN];
	FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
			NULL, GetLastError(), 
			MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			(LPTSTR) &buf, 0, NULL);
	return(buf);
}
#endif


#ifdef linux
const char *DLFNAME(void *memptr) {
	Dl_info dli;
	memset(&dli, 0, sizeof(dli));
	if(dladdr(memptr, &dli))
		return(dli.dli_fname);
	else
		RETURN_ERRNO(NULL, ME_NOTFOUND);
}
#elif defined(_WIN32)
const char *DLFNAME(void *memptr) {
	MEMORY_BASIC_INFORMATION MBI;
	static char fname[PATH_MAX];

	memset(fname, 0, sizeof(fname));

	if (!VirtualQuery(memptr, &MBI, sizeof(MBI)))
		RETURN_ERRNO(NULL, ME_NOTFOUND);
	if (MBI.State != MEM_COMMIT)
		RETURN_ERRNO(NULL, ME_NOTFOUND);
	if(!MBI.AllocationBase)
		RETURN_ERRNO(NULL, ME_NOTFOUND);
	
	if(!GetModuleFileName((HMODULE)MBI.AllocationBase, fname, 
				sizeof(fname)-1))
		RETURN_ERRNO(NULL, ME_NOTFOUND);
	if(!fname[0])
		RETURN_ERRNO(NULL, ME_NOTFOUND);
	
	normalize_pathname(fname);
	return(fname);
}
#endif


#ifdef linux
mBOOL IS_VALID_PTR(void *memptr) {
	Dl_info dli;
	memset(&dli, 0, sizeof(dli));
	if(dladdr(memptr, &dli))
		return(mTRUE);
	else
		RETURN_ERRNO(mFALSE, ME_NOTFOUND);
}
#elif defined(_WIN32)
mBOOL IS_VALID_PTR(void *memptr) {
	if(IsBadCodePtr((FARPROC) memptr))
		RETURN_ERRNO(mFALSE, ME_BADMEMPTR);
	else
		return(mTRUE);
}
#endif

mBOOL os_safe_call(REG_CMD_FN pfn) {
	if(!IS_VALID_PTR((void *) pfn))
		return(mFALSE);

	pfn();
	return(mTRUE);
}

#ifdef __GNUC__
void meta_new_handler(void) {
	return;
}
#elif defined(_MSC_VER)
int meta_new_handler(size_t size) {
	return(0);
}
#endif
