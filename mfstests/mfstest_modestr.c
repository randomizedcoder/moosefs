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

/*
 * Unit test for mfs_makemodestr() in mfsclient/modestr.h — the
 * function FUSE callbacks use to render a uint16_t Unix mode as an
 * 11-byte "?rwxrwxrwx" string. Hot path.
 *
 * Three layers of coverage:
 *
 *  1. Spot-check the file-type prefix character for each S_IFMT value.
 *  2. Spot-check setuid/setgid/sticky lower/uppercase logic.
 *  3. Exhaustive sweep over all 65,536 uint16_t mode values, comparing
 *     against a reference implementation built independently in this
 *     file. This is the load-bearing assertion: any divergence between
 *     the production memcpy-based code and a hand-derived expected
 *     output is caught.
 */

#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "modestr.h"
#include "mfstest.h"

struct typecase {
	uint16_t ifmt;
	char prefix;
};

static const struct typecase typecases[] = {
	{ S_IFSOCK, 's' },
	{ S_IFLNK,  'l' },
	{ S_IFREG,  '-' },
	{ S_IFBLK,  'b' },
	{ S_IFDIR,  'd' },
	{ S_IFCHR,  'c' },
	{ S_IFIFO,  'f' },
	{ 0,        '?' }, /* unknown -> '?' (left untouched) */
};

/* Independent reference implementation. Mirrors the spec rather than
 * the production code's flow, so it catches divergence between the
 * two if the production code is mutated. */
static void ref_makemodestr(char out[11], uint16_t mode) {
	uint32_t bit;
	switch (mode & S_IFMT) {
		case S_IFSOCK: out[0] = 's'; break;
		case S_IFLNK:  out[0] = 'l'; break;
		case S_IFREG:  out[0] = '-'; break;
		case S_IFBLK:  out[0] = 'b'; break;
		case S_IFDIR:  out[0] = 'd'; break;
		case S_IFCHR:  out[0] = 'c'; break;
		case S_IFIFO:  out[0] = 'f'; break;
		default:       out[0] = '?'; break;
	}
	for (bit = 0; bit < 9; bit++) {
		uint32_t slot = 9 - bit; /* slot 1..9 within out */
		int present = (mode & (1u << bit)) != 0;
		out[slot] = present ? ("xwrxwrxwr"[bit]) : '-';
	}
	if (mode & S_ISUID) {
		out[3] = (mode & S_IXUSR) ? 's' : 'S';
	}
	if (mode & S_ISGID) {
		out[6] = (mode & S_IXGRP) ? 's' : 'S';
	}
	if (mode & S_ISVTX) {
		out[9] = (mode & S_IXOTH) ? 't' : 'T';
	}
	out[10] = '\0';
}

int main(void) {
	size_t ti;
	uint32_t mode;
	char prod[11];
	char ref[11];

	mfstest_init();
	mfstest_start(mfs_makemodestr);

	/* Layer 1: file-type prefix */
	for (ti = 0; ti < sizeof(typecases) / sizeof(typecases[0]); ti++) {
		memset(prod, 0xCC, sizeof(prod));
		mfs_makemodestr(prod, typecases[ti].ifmt);
		mfstest_assert_uint8_eq((uint8_t)prod[0], (uint8_t)typecases[ti].prefix);
	}

	/* Layer 2: setuid/setgid/sticky uppercase variants */
	mfs_makemodestr(prod, S_IFREG | S_ISUID);            /* x bit clear -> 'S' */
	mfstest_assert_uint8_eq((uint8_t)prod[3], (uint8_t)'S');
	mfs_makemodestr(prod, S_IFREG | S_ISUID | S_IXUSR);  /* x bit set   -> 's' */
	mfstest_assert_uint8_eq((uint8_t)prod[3], (uint8_t)'s');
	mfs_makemodestr(prod, S_IFREG | S_ISGID);
	mfstest_assert_uint8_eq((uint8_t)prod[6], (uint8_t)'S');
	mfs_makemodestr(prod, S_IFREG | S_ISGID | S_IXGRP);
	mfstest_assert_uint8_eq((uint8_t)prod[6], (uint8_t)'s');
	mfs_makemodestr(prod, S_IFDIR | S_ISVTX);
	mfstest_assert_uint8_eq((uint8_t)prod[9], (uint8_t)'T');
	mfs_makemodestr(prod, S_IFDIR | S_ISVTX | S_IXOTH);
	mfstest_assert_uint8_eq((uint8_t)prod[9], (uint8_t)'t');

	/* Layer 3: exhaustive sweep — compare production against the
	 * independent reference for every uint16_t mode value. The
	 * mfstest framework prints details only on failure, so a clean
	 * pass just bumps the passed-counter 65536 times. */
	printf("  exhaustive sweep over all 65536 mode values...\n");
	for (mode = 0; mode <= 0xFFFFu; mode++) {
		memset(prod, 0xCC, sizeof(prod));
		memset(ref,  0xCC, sizeof(ref));
		mfs_makemodestr(prod, (uint16_t)mode);
		ref_makemodestr(ref, (uint16_t)mode);
		/* Trailing NUL: both should have it at index 10. */
		mfstest_assert_uint8_eq((uint8_t)prod[10], 0u);
		/* The first 10 chars must match the reference. */
		mfstest_assert_int32_eq(memcmp(prod, ref, 10), 0);
	}

	mfstest_end();
	mfstest_return();
}
