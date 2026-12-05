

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

#ifndef TYPES_META_H
#define TYPES_META_H

typedef enum mBOOL : std::uint8_t
{
	mFALSE = 0,
	mTRUE = 1,
} mBOOL;

typedef enum : std::uint8_t
{
	ME_NOERROR = 0,
	ME_FORMAT,
	ME_COMMENT,
	ME_ALREADY,
	ME_DELAYED,
	ME_NOTALLOWED,
	ME_SKIPPED,
	ME_BADREQ,
	ME_ARGUMENT,
	ME_NULLRESULT,
	ME_MAXREACHED,
	ME_NOTUNIQ,
	ME_NOTFOUND,
	ME_NOFILE,
	ME_NOMEM,
	ME_BADMEMPTR,
	ME_OSNOTSUP,
	ME_DLOPEN,
	ME_DLMISSING,
	ME_DLERROR,
	ME_IFVERSION,
} META_ERRNO;
extern META_ERRNO meta_errno;

#define RETURN_ERRNO(retval, errval) \
	do { meta_errno=errval; return(retval); } while(0)

#define RETURN_LOGERR_ERRNO(errargs, retval, errval) \
	do { META_ERROR errargs ; meta_errno=errval; return(retval); } while(0)

#endif
