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
#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#include "cbase.h"
#else
#include "h_export_meta.h"
#include "meta_api.h"
#endif

#include "dir.h"
#include <cstring>


#ifndef __linux__


static bool FindNextDirectoryEntry(HANDLE hFile, WIN32_FIND_DATA* pFindFileData)
{
	while (FindNextFile(hFile, pFindFileData) != 0)
	{
		if ((pFindFileData->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == FILE_ATTRIBUTE_DIRECTORY)
			return true;
	}
	return false;
}

HANDLE FindDirectory(HANDLE hFile, char* dirname, const char* dirspec)
{
	WIN32_FIND_DATA FindFileData;

	dirname[0] = '\0';

	if (hFile == nullptr)
	{
		hFile = FindFirstFile(dirspec, &FindFileData);

		if (hFile == INVALID_HANDLE_VALUE)
			return nullptr;

		if ((FindFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != FILE_ATTRIBUTE_DIRECTORY)
		{
			if (!FindNextDirectoryEntry(hFile, &FindFileData))
			{
				FindClose(hFile);
				return nullptr;
			}
		}
	}
	else
	{
		if (!FindNextDirectoryEntry(hFile, &FindFileData))
		{
			FindClose(hFile);
			return nullptr;
		}
	}

	strncpy_s(dirname, MAX_PATH, FindFileData.cFileName, _TRUNCATE);
	return hFile;
}

#else


constexpr size_t MAX_PATHNAME_LENGTH = 256;

DIR* FindDirectory(DIR* directory, char* dirname, const char* dirspec)
{
	char pathname[MAX_PATHNAME_LENGTH];
	struct stat stat_str;

	if (directory == nullptr)
	{
		directory = opendir(dirspec);
		if (directory == nullptr)
			return nullptr;
	}

	while (true)
	{
		struct dirent* entry = readdir(directory);

		if (entry == nullptr)
		{
			closedir(directory);
			return nullptr;
		}

		const size_t dirspec_len = std::strlen(dirspec);
		const size_t name_len = std::strlen(entry->d_name);
		
		if (dirspec_len + 1 + name_len >= MAX_PATHNAME_LENGTH)
			continue;

		std::strcpy(pathname, dirspec);
		std::strcat(pathname, "/");
		std::strcat(pathname, entry->d_name);

		if (stat(pathname, &stat_str) == 0 && S_ISDIR(stat_str.st_mode))
		{
			std::strcpy(dirname, entry->d_name);
			return directory;
		}
	}
}

#endif

bool HasSubDirectories(const char* path)
{
#ifndef __linux__
	char search_path[MAX_PATH];

	strncpy_s(search_path, MAX_PATH, path, _TRUNCATE);
	strncat_s(search_path, MAX_PATH, "\\*", _TRUNCATE);

	WIN32_FIND_DATA find_data;
	const HANDLE directory = FindFirstFile(search_path, &find_data);

	if (directory == INVALID_HANDLE_VALUE)
		return false;

	bool found = false;

	do
	{
		if (std::strcmp(find_data.cFileName, ".") == 0 || std::strcmp(find_data.cFileName, "..") == 0)
			continue;

		if (find_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			found = true;
			break;
		}
	} while (FindNextFile(directory, &find_data) != 0);

	FindClose(directory);
	return found;
#else
	DIR* directory = opendir(path);

	if (directory == nullptr)
		return false;

	bool found = false;
	struct dirent* entry;

	while ((entry = readdir(directory)) != nullptr)
	{
		if (std::strcmp(entry->d_name, ".") == 0 || std::strcmp(entry->d_name, "..") == 0)
			continue;

		if (std::strlen(path) + 1 + std::strlen(entry->d_name) >= MAX_PATHNAME_LENGTH)
			continue;

		char pathname[MAX_PATHNAME_LENGTH];

		std::strcpy(pathname, path);
		std::strcat(pathname, "/");
		std::strcat(pathname, entry->d_name);

		struct stat stat_str;

		if (stat(pathname, &stat_str) == 0 && S_ISDIR(stat_str.st_mode))
		{
			found = true;
			break;
		}
	}

	closedir(directory);
	return found;
#endif
}