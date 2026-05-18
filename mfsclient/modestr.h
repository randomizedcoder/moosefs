/*
 * Copyright (C) 2026 Jakub Kruszona-Zawadzki, Saglabs SA
 *
 * This file is part of MooseFS.
 *
 * MooseFS is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 2 (only).
 *
 * MooseFS is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 * <https://www.gnu.org/licenses/>.
 */

#ifndef _MODESTR_H_
#define _MODESTR_H_

#include <inttypes.h>
#include <string.h>
#include <sys/stat.h>

/*
 * Render a Unix mode bitmask as an 11-byte "?rwxrwxrwx\0" string,
 * where the leading '?' is replaced with one of s/l/-/b/d/c/f based
 * on the file type, and the rwx triplets are replaced with '-' for
 * cleared bits and 's'/'t' (or 'S'/'T') for setuid/setgid/sticky.
 *
 * Hot path: called from every FUSE getattr / setattr / mknod / mkdir
 * callback. Header-only static inline so each caller inlines it.
 */
static inline void mfs_makemodestr(char modestr[11],uint16_t mode) {
	uint32_t i;
	memcpy(modestr,"?rwxrwxrwx",sizeof("?rwxrwxrwx"));
	switch (mode & S_IFMT) {
	case S_IFSOCK:
		modestr[0] = 's';
		break;
	case S_IFLNK:
		modestr[0] = 'l';
		break;
	case S_IFREG:
		modestr[0] = '-';
		break;
	case S_IFBLK:
		modestr[0] = 'b';
		break;
	case S_IFDIR:
		modestr[0] = 'd';
		break;
	case S_IFCHR:
		modestr[0] = 'c';
		break;
	case S_IFIFO:
		modestr[0] = 'f';
		break;
	}
	if (mode & S_ISUID) {
		modestr[3] = 's';
	}
	if (mode & S_ISGID) {
		modestr[6] = 's';
	}
	if (mode & S_ISVTX) {
		modestr[9] = 't';
	}
	for (i=0 ; i<9 ; i++) {
		if ((mode & (1<<i))==0) {
			if (modestr[9-i]=='s' || modestr[9-i]=='t') {
				modestr[9-i]&=0xDF;
			} else {
				modestr[9-i]='-';
			}
		}
	}
}

#endif
