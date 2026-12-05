/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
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

#ifndef RC_COMPRESS_H
#define RC_COMPRESS_H

#include <cstdio>
#include <cstdint>

constexpr char RCZ_MAGIC[4] = { 'R', 'C', 'Z', '\0' };
constexpr uint32_t RCZ_VERSION = 1;

#pragma pack(push, 1)
struct RCZHeader
{
	char magic[4];
	uint32_t version;
	uint32_t uncompressedSize;
	uint32_t compressedSize;
};
#pragma pack(pop)

bool RCZ_CompressToFile(const char* filename, const void* pData, uint32_t dataSize);

bool RCZ_DecompressFromFile(const char* filename, void* pOutData, uint32_t expectedSize);

bool RCZ_IsCompressedFile(const char* filename);

bool RCZ_CompressToFileHandle(std::FILE* fp, const void* pData, uint32_t dataSize);

bool RCZ_DecompressFromFileHandle(std::FILE* fp, void* pOutData, uint32_t expectedSize);

bool RCZ_DecompressFileToMemory(const char* filename, unsigned char** ppOutData, uint32_t* pOutSize);

#endif
