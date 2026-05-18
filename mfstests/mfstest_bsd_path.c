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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bsd_path.h"
#include "mfstest.h"

struct case_t {
	const char *name;
	const char *input;
	const char *expected_base;
	const char *expected_dir;
	int expected_rc;
	enum {
		CAT_POSITIVE,
		CAT_CORNER,
		CAT_ADVERSARIAL
	} category;
};

static const struct case_t cases[] = {
	/* positive */
	{ "typical absolute",   "/etc/passwd",       "passwd", "/etc",  0, CAT_POSITIVE },
	{ "nested absolute",    "/usr/local/bin/x",  "x",      "/usr/local/bin", 0, CAT_POSITIVE },
	{ "single-segment",     "foo",               "foo",    ".",     0, CAT_POSITIVE },
	{ "relative",           "a/b",               "b",      "a",     0, CAT_POSITIVE },

	/* corner cases */
	{ "empty",              "",                  ".",      ".",     0, CAT_CORNER },
	{ "root only",          "/",                 "/",      "/",     0, CAT_CORNER },
	{ "trailing slash",     "/etc/",             "etc",    "/",     0, CAT_CORNER },
	{ "double trailing",    "/etc//",            "etc",    "/",     0, CAT_CORNER },
	{ "all slashes",        "///",               "/",      "/",     0, CAT_CORNER },
	{ "single char",        "a",                 "a",      ".",     0, CAT_CORNER },
	{ "dot path",           ".",                 ".",      ".",     0, CAT_CORNER },

	/* adversarial — a 1000-byte path component. Both bsd_basename and
	 * bsd_dirname have a `endp - X + 2 > PATH_MAX` guard at the
	 * variable-length copy site; we feed an input near the boundary
	 * and verify the guard fires. */
};

/* Built at runtime so we don't need a 4097-byte string literal in C
 * source. Tested separately from the table. */
static void run_adversarial_long_path(void) {
	char *long_input;
	char base[PATH_MAX + 1];
	char dir[PATH_MAX + 1];
	int rc;

	/* Build "/" + 5000 'a's = source longer than PATH_MAX (usually 4096). */
	long_input = malloc(5002);
	if (long_input == NULL) {
		printf("  case 'adversarial long path' SKIPPED (malloc failed)\n");
		return;
	}
	long_input[0] = '/';
	memset(long_input + 1, 'a', 5000);
	long_input[5001] = '\0';

	printf("  case 'adversarial long path' (cat=2)\n");

	/* bsd_basename should reject — the basename "a*5000" exceeds PATH_MAX. */
	rc = bsd_basename(long_input, base);
	mfstest_assert_int32_eq(rc, -1);

	/* bsd_dirname on the same input: the dirname is "/" so it succeeds
	 * and writes 2 bytes. The variable-length copy branch isn't reached. */
	rc = bsd_dirname(long_input, dir);
	mfstest_assert_int32_eq(rc, 0);
	mfstest_assert_int32_eq((int32_t)strcmp(dir, "/"), 0);

	free(long_input);
}

int main(void) {
	size_t i;
	char base[PATH_MAX + 1];
	char dir[PATH_MAX + 1];

	mfstest_init();
	mfstest_start(bsd_path);

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		int rc_base, rc_dir;

		printf("  case '%s' (cat=%d)\n", cases[i].name, (int)cases[i].category);

		/* Pre-fill buffers with sentinel bytes so a failure to write
		 * doesn't accidentally pass via leftover content. */
		memset(base, 0xCC, sizeof(base));
		memset(dir,  0xCC, sizeof(dir));

		rc_base = bsd_basename(cases[i].input, base);
		rc_dir  = bsd_dirname(cases[i].input, dir);

		mfstest_assert_int32_eq(rc_base, cases[i].expected_rc);
		mfstest_assert_int32_eq(rc_dir,  cases[i].expected_rc);

		if (cases[i].expected_rc == 0) {
			mfstest_assert_int32_eq((int32_t)strcmp(base, cases[i].expected_base), 0);
			mfstest_assert_int32_eq((int32_t)strcmp(dir,  cases[i].expected_dir),  0);
		}
	}

	run_adversarial_long_path();

	mfstest_end();
	mfstest_return();
}
