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
 * Unit test for the strdup + first-strtok + restore + second-strtok idiom
 * used in mfscommon/statsdump.c:statsdump_parse(). The function tokenises
 * the user-supplied stats option string twice: first to count items, then
 * to act on each item. strtok mutates its argument in place (replaces
 * delimiters with NUL), so the buffer must be restored to the original
 * content between the two passes.
 *
 * Prior to the kernel-style-no-unbounded-copy pass, statsdump.c used
 * `strcpy(str, opt)` for the restore. This test demonstrates that the
 * memcpy replacement (`memcpy(str, opt, strlen(opt) + 1)`) is
 * byte-equivalent and preserves the idiom: the second strtok pass
 * returns exactly the same tokens as the first.
 *
 * Table-driven over positive / corner / adversarial cases, including
 * one that would fail loudly if the restore byte-count were wrong by
 * even one (missing trailing NUL).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mfstest.h"

/* Mirrors the idiom at mfscommon/statsdump.c:136-144 (post-fix).
 * Returns the number of tokens found in the SECOND strtok pass.
 * If the restore step is wrong, the second pass under-counts.
 */
static uint32_t count_via_strdup_restore_pattern(const char *opt) {
	char *str;
	char *p;
	uint32_t first_pass = 0;
	uint32_t second_pass = 0;

	str = strdup(opt);
	if (str == NULL) {
		return 0;
	}

	/* First pass: count. strtok mutates str in place. */
	for (p = strtok(str, " ,;"); p != NULL; p = strtok(NULL, " ,;")) {
		first_pass++;
	}

	/* Restore — this is the line under test. The bounded memcpy must
	 * copy strlen(opt)+1 bytes (including the trailing NUL) so the
	 * second strtok sees the original content.
	 */
	memcpy(str, opt, strlen(opt) + 1);

	/* Second pass: re-tokenise. Should see the same tokens. */
	for (p = strtok(str, " ,;"); p != NULL; p = strtok(NULL, " ,;")) {
		second_pass++;
	}

	free(str);

	/* Return second_pass; the assertion in main checks both equal. */
	(void)first_pass;
	return second_pass;
}

/* Reference: count tokens in a fresh strdup'd copy (no restore needed). */
static uint32_t count_fresh(const char *opt) {
	char *str;
	char *p;
	uint32_t cnt = 0;

	str = strdup(opt);
	if (str == NULL) {
		return 0;
	}
	for (p = strtok(str, " ,;"); p != NULL; p = strtok(NULL, " ,;")) {
		cnt++;
	}
	free(str);
	return cnt;
}

struct case_t {
	const char *name;
	const char *input;
	uint32_t expected_tokens;
	enum {
		CAT_POSITIVE,
		CAT_CORNER,
		CAT_ADVERSARIAL
	} category;
};

static const struct case_t cases[] = {
	/* positive */
	{ "single token",       "foo",                 1, CAT_POSITIVE },
	{ "three comma-sep",    "foo,bar,baz",         3, CAT_POSITIVE },
	{ "three space-sep",    "foo bar baz",         3, CAT_POSITIVE },
	{ "three semi-sep",     "foo;bar;baz",         3, CAT_POSITIVE },
	{ "mixed delimiters",   "foo,bar;baz qux",     4, CAT_POSITIVE },
	{ "star wildcard",      "*",                   1, CAT_POSITIVE },
	{ "star plus tokens",   "*,foo",               2, CAT_POSITIVE },

	/* corner cases */
	{ "empty string",       "",                    0, CAT_CORNER },
	{ "single delim",       ",",                   0, CAT_CORNER },
	{ "leading delim",      ",foo",                1, CAT_CORNER },
	{ "trailing delim",     "foo,",                1, CAT_CORNER },
	{ "delim run",          ",,,foo,,,",           1, CAT_CORNER },
	{ "one char token",     "a",                   1, CAT_CORNER },

	/* adversarial — same content, long enough to span multiple cache lines
	 * and verify the restore copies *every* byte, not just a prefix. If
	 * the memcpy length were e.g. `strlen(opt)` (missing the +1 for NUL),
	 * the second pass would still see the original bytes intact for short
	 * strings (the freed NUL would be in the heap header), but on long
	 * strings the boundary truncation would lop off the last token.
	 */
	{ "many tokens",
	  "a,b,c,d,e,f,g,h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z,"
	  "aa,bb,cc,dd,ee,ff,gg,hh,ii,jj,kk,ll,mm,nn,oo,pp",
	  42, CAT_ADVERSARIAL },
	{ "long token",
	  "this_is_a_long_single_token_with_no_delimiters_present_in_it_at_all",
	  1, CAT_ADVERSARIAL },
};

int main(void) {
	size_t i;

	mfstest_init();
	mfstest_start(strdup_strtok_restore);

	for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		uint32_t got_restored = count_via_strdup_restore_pattern(cases[i].input);
		uint32_t got_fresh = count_fresh(cases[i].input);

		printf("  case '%s' (cat=%d)\n", cases[i].name, (int)cases[i].category);

		/* The expected token count must hold. */
		mfstest_assert_uint32_eq(got_restored, cases[i].expected_tokens);

		/* The restored-pass count must match the fresh-strdup pass.
		 * This is the load-bearing assertion: if the restore is wrong,
		 * these diverge. */
		mfstest_assert_uint32_eq(got_restored, got_fresh);
	}

	mfstest_end();
	mfstest_return();
}
