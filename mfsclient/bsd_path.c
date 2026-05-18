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

#include <limits.h>
#include <string.h>

#include "bsd_path.h"

int bsd_basename(const char *path,char *bname) {	//snapshot:make/remove_snapshot()
	const char *endp, *startp;

	// Empty or NULL string gets treated as "."
	if (path == NULL || *path == '\0') {
		memcpy(bname, ".", 2);
		return 0;
	}

	// Strip trailing slashes
	endp = path + strlen(path) - 1;
	while (endp > path && *endp == '/') {
		endp--;
	}

	// All slashes becomes "/"
	if (endp == path && *endp == '/') {
		memcpy(bname, "/", 2);
		return 0;
	}

	// Find the start of the base
	startp = endp;
	while (startp > path && *(startp - 1) != '/') {
		startp--;
	}
	if (endp - startp + 2 > PATH_MAX) {
		return -1;
	}
	(void)strncpy(bname, startp, endp - startp + 1);
	bname[endp - startp + 1] = '\0';
	return 0;
}

int bsd_dirname(const char *path,char *bname) {		//snapshot
	const char *endp;

	// Empty or NULL string gets treated as "."
	if (path == NULL || *path == '\0') {
		memcpy(bname, ".", 2);
		return 0;
	}

	// Strip trailing slashes
	endp = path + strlen(path) - 1;
	while (endp > path && *endp == '/') {
		endp--;
	}

	// Find the start of the dir
	while (endp > path && *endp != '/') {
		endp--;
	}

	// Either the dir is "/" or there are no slashes
	if (endp == path) {
		memcpy(bname, *endp == '/' ? "/" : ".", 2);
		return 0;
	} else {
		do {
			endp--;
		} while (endp > path && *endp == '/');
	}

	if (endp - path + 2 > PATH_MAX) {
		return -1;
	}
	(void)strncpy(bname, path, endp - path + 1);
	bname[endp - path + 1] = '\0';
	return 0;
}
