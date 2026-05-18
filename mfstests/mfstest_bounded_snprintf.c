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
 * Unit test for the guarded-snprintf bounded-copy idiom used in
 * mfsclient/tools_patadmin.c:pattern_parse_options() — specifically
 * the two sites that copy CLI option values into the pattern struct's
 * glob_name (MAXPATTERNLENG=256) and sclass_name (MAXSCLASSNAMELENG=256)
 * fields.
 *
 * The fix replaced strcpy() with snprintf(dst, sizeof(dst), "%s", src)
 * for defense-in-depth: the upstream guard (strlen(src) >= MAX → error)
 * still fires and produces the user-visible error message, but if a
 * future refactor accidentally removed the guard, snprintf would still
 * truncate safely rather than overflow.
 *
 * This test exercises the bounded-snprintf primitive in isolation —
 * positive / negative-from-guard / corner / adversarial-no-guard.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mfstest.h"

/* Matches MAXPATTERNLENG and MAXSCLASSNAMELENG in
 * mfscommon/MFSCommunication.h:74,79. */
#define TEST_MAX 256

/* Mirrors the guarded-snprintf idiom as used in tools_patadmin.c.
 * Returns 0 on accept (input fits), -1 on guard rejection.
 * The post-fix snprintf always null-terminates dst and never
 * overflows, even if the guard is removed. */
static int guarded_bounded_copy(char *dst, size_t dst_size, const char *src) {
	if (strlen(src) >= dst_size) {
		return -1;
	}
	snprintf(dst, dst_size, "%s", src);
	return 0;
}

/* Same idiom without the guard — simulates the hypothetical future where
 * a refactor drops the upstream length check. The snprintf must still
 * leave dst null-terminated and never write past dst_size. */
static void unguarded_bounded_copy(char *dst, size_t dst_size, const char *src) {
	snprintf(dst, dst_size, "%s", src);
}

struct case_t {
	const char *name;
	const char *input;
	int expected_guarded_rc;       /* 0 or -1 */
	size_t expected_guarded_len;   /* strlen(dst) after guarded copy on success */
	size_t expected_unguarded_len; /* strlen(dst) after unguarded copy — always <= TEST_MAX-1 */
	enum {
		CAT_POSITIVE,
		CAT_NEGATIVE,
		CAT_CORNER,
		CAT_ADVERSARIAL
	} category;
};

static const struct case_t cases[] = {
	/* positive */
	{ "short name",       "foo",         0,   3,   3,   CAT_POSITIVE },
	{ "medium name",      "my-glob-*.c", 0,  11,  11,  CAT_POSITIVE },

	/* negative — input hits the guard */
	{ "exactly max",      NULL,          -1,  0,   TEST_MAX - 1, CAT_NEGATIVE }, /* built at runtime: 256 chars */
	{ "one over max",     NULL,          -1,  0,   TEST_MAX - 1, CAT_NEGATIVE }, /* 257 chars */

	/* corner */
	{ "empty",            "",            0,   0,   0,   CAT_CORNER },
	{ "single char",      "a",           0,   1,   1,   CAT_CORNER },
	{ "max-1",            NULL,          0,   TEST_MAX - 1, TEST_MAX - 1, CAT_CORNER }, /* 255 chars — exactly fits */

	/* adversarial — used only via the unguarded path; tests that
	 * snprintf alone is sufficient to prevent overflow */
	{ "1MB",              NULL,          -1,  0,   TEST_MAX - 1, CAT_ADVERSARIAL }, /* built at runtime: 1048576 chars */
};

/* Build any case with input == NULL into a malloc'd buffer. */
static char *build_input(const char *name) {
	size_t n;
	char *p;

	if (strcmp(name, "exactly max") == 0) {
		n = TEST_MAX;
	} else if (strcmp(name, "one over max") == 0) {
		n = TEST_MAX + 1;
	} else if (strcmp(name, "max-1") == 0) {
		n = TEST_MAX - 1;
	} else if (strcmp(name, "1MB") == 0) {
		n = 1 << 20;
	} else {
		return NULL;
	}

	p = malloc(n + 1);
	if (p == NULL) {
		return NULL;
	}
	memset(p, 'a', n);
	p[n] = '\0';
	return p;
}

int main(void) {
	size_t i;

	mfstest_init();
	mfstest_start(bounded_snprintf);

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		char dst[TEST_MAX];
		const char *input;
		char *allocated = NULL;
		int rc;

		printf("  case '%s' (cat=%d)\n", cases[i].name, (int)cases[i].category);

		if (cases[i].input != NULL) {
			input = cases[i].input;
		} else {
			allocated = build_input(cases[i].name);
			input = allocated;
			if (input == NULL) {
				printf("    SKIPPED: could not build input\n");
				continue;
			}
		}

		/* Guarded path: matches the as-shipped tools_patadmin.c behaviour. */
		memset(dst, 0xCC, sizeof(dst));
		rc = guarded_bounded_copy(dst, sizeof(dst), input);
		mfstest_assert_int32_eq(rc, cases[i].expected_guarded_rc);
		if (rc == 0) {
			mfstest_assert_int32_eq((int32_t)strlen(dst), (int32_t)cases[i].expected_guarded_len);
		}

		/* Unguarded path: snprintf alone must still keep us safe — this is
		 * the defense-in-depth assertion. dst is always null-terminated
		 * and strlen(dst) is bounded by sizeof(dst)-1. */
		memset(dst, 0xCC, sizeof(dst));
		unguarded_bounded_copy(dst, sizeof(dst), input);
		mfstest_assert_int32_eq((int32_t)strlen(dst), (int32_t)cases[i].expected_unguarded_len);
		mfstest_assert_uint32_le((uint32_t)strlen(dst), (uint32_t)(sizeof(dst) - 1));

		free(allocated);
	}

	mfstest_end();
	mfstest_return();
}
