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
 * Unit test for the memcpy-literal-append idiom used in
 *   mfsclient/tools_main.c:open_master_conn (line ~257) and
 *   mfsclient/tools_common.c:open_master_conn (line ~647)
 * both of which append "/.masterinfo" to an existing path in a
 * PATH_MAX+1 buffer, guarded by `rpathlen+strlen(SUFFIX)<PATH_MAX`.
 *
 * The fix replaced strcpy(rpath+rpathlen, "/.masterinfo") with
 * memcpy(rpath+rpathlen, "/.masterinfo", sizeof("/.masterinfo")).
 * sizeof of a string literal includes the trailing NUL, so the
 * 13-byte copy produces byte-identical output to strcpy and
 * preserves the no-unbounded-copy policy.
 */

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "mfstest.h"

#define SUFFIX "/.masterinfo"
#define SUFFIX_BYTES sizeof(SUFFIX)  /* 13 including the trailing NUL */

/* Mirrors the guarded-append idiom. Returns 0 if appended, -1 if guard fires. */
static int guarded_append_masterinfo(char *rpath, size_t rpath_cap) {
	size_t rpathlen = strlen(rpath);
	if (rpathlen + strlen(SUFFIX) < rpath_cap) {
		memcpy(rpath + rpathlen, SUFFIX, SUFFIX_BYTES);
		return 0;
	}
	return -1;
}

struct case_t {
	const char *name;
	const char *initial_path;
	int expected_rc;
	const char *expected_final_path; /* only checked if rc==0 */
	enum {
		CAT_POSITIVE,
		CAT_CORNER,
		CAT_ADVERSARIAL
	} category;
};

static const struct case_t cases[] = {
	/* positive */
	{ "typical /mnt/mfs",  "/mnt/mfs",   0, "/mnt/mfs/.masterinfo",  CAT_POSITIVE },
	{ "root only",         "/",          0, "//.masterinfo",         CAT_POSITIVE },
	{ "empty initial",     "",           0, "/.masterinfo",          CAT_CORNER },
	/* the adversarial case is built at runtime — path near PATH_MAX */
};

static void run_adversarial(void) {
	char rpath[PATH_MAX + 1];
	int rc;

	/* path of length PATH_MAX - 1: guard would compute
	 *   (PATH_MAX - 1) + 12 < PATH_MAX  →  false, gate fires */
	printf("  case 'near-PATH_MAX initial' (cat=2)\n");
	memset(rpath, 'a', PATH_MAX - 1);
	rpath[PATH_MAX - 1] = '\0';
	rc = guarded_append_masterinfo(rpath, sizeof(rpath));
	mfstest_assert_int32_eq(rc, -1);
	mfstest_assert_uint32_eq((uint32_t)strlen(rpath), (uint32_t)(PATH_MAX - 1));

	/* path of length PATH_MAX - 13: guard computes
	 *   (PATH_MAX - 13) + 12 < PATH_MAX  →  true, append succeeds */
	printf("  case 'just under PATH_MAX' (cat=2)\n");
	memset(rpath, 'b', PATH_MAX - 13);
	rpath[PATH_MAX - 13] = '\0';
	rc = guarded_append_masterinfo(rpath, sizeof(rpath));
	mfstest_assert_int32_eq(rc, 0);
	mfstest_assert_uint32_eq((uint32_t)strlen(rpath), (uint32_t)(PATH_MAX - 1));
	/* verify the trailing SUFFIX_BYTES bytes are "/.masterinfo\0" */
	mfstest_assert_int32_eq(memcmp(rpath + PATH_MAX - 13, SUFFIX, SUFFIX_BYTES), 0);
}

int main(void) {
	size_t i;
	char rpath[PATH_MAX + 1];

	mfstest_init();
	mfstest_start(memcpy_literal_append);

	/* compile-time sanity: SUFFIX is 13 bytes including NUL */
	mfstest_assert_uint32_eq((uint32_t)SUFFIX_BYTES, 13u);

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		int rc;

		printf("  case '%s' (cat=%d)\n", cases[i].name, (int)cases[i].category);

		memset(rpath, 0xCC, sizeof(rpath));
		strcpy(rpath, cases[i].initial_path);
		rc = guarded_append_masterinfo(rpath, sizeof(rpath));
		mfstest_assert_int32_eq(rc, cases[i].expected_rc);
		if (rc == 0) {
			mfstest_assert_int32_eq((int32_t)strcmp(rpath, cases[i].expected_final_path), 0);
		}
	}

	run_adversarial();

	mfstest_end();
	mfstest_return();
}
