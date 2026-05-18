TESTS = \
	mfstest_datapack \
	mfstest_clocks \
	mfstest_crc32 \
	mfstest_bitops \
	mfstest_delayrun \
	mfstest_bounded_snprintf \
	mfstest_bsd_path \
	mfstest_memcpy_literal_append \
	mfstest_modestr \
	mfstest_strdup_strtok_restore

AM_CPPFLAGS = -I$(top_srcdir)/mfscommon

noinst_PROGRAMS = $(TESTS)

mfstest_datapack_SOURCES = \
	mfstest_datapack.c mfstest.h \
	../mfscommon/datapack.h

mfstest_datapack_CFLAGS =

mfstest_clocks_SOURCES = \
	mfstest_clocks.c mfstest.h \
	../mfscommon/portable.h \
	../mfscommon/clocks.h ../mfscommon/clocks.c

mfstest_clocks_CFLAGS =

mfstest_crc32_SOURCES = \
	mfstest_crc32.c mfstest.h \
	../mfscommon/crc.h ../mfscommon/crc.c \
	../mfscommon/clocks.h ../mfscommon/clocks.c

mfstest_crc32_CFLAGS =

mfstest_bitops_SOURCES = \
	mfstest_bitops.c mfstest.h \
	../mfscommon/bitops.h \
	../mfscommon/clocks.h ../mfscommon/clocks.c

mfstest_bitops_CFLAGS =

mfstest_delayrun_SOURCES = \
	mfstest_delayrun.c mfstest.h \
	../mfscommon/portable.h \
	../mfscommon/delayrun.h ../mfscommon/delayrun.c \
	../mfscommon/mfslog.h ../mfscommon/mfslog.c \
	../mfscommon/clocks.h ../mfscommon/clocks.c \
	../mfscommon/strerr.h ../mfscommon/strerr.c

mfstest_delayrun_LDADD = $(PTHREAD_LIBS)
mfstest_delayrun_CFLAGS = $(PTHREAD_CFLAGS) -D_USE_PTHREADS
mfstest_delayrun_CPPFLAGS = $(PTHREAD_CPPFLAGS) -I$(top_srcdir)/mfscommon

mfstest_bounded_snprintf_SOURCES = \
	mfstest_bounded_snprintf.c mfstest.h

mfstest_bounded_snprintf_CFLAGS =

mfstest_bsd_path_SOURCES = \
	mfstest_bsd_path.c mfstest.h \
	../mfsclient/bsd_path.h ../mfsclient/bsd_path.c

mfstest_bsd_path_CFLAGS = -I$(top_srcdir)/mfsclient

mfstest_memcpy_literal_append_SOURCES = \
	mfstest_memcpy_literal_append.c mfstest.h

mfstest_memcpy_literal_append_CFLAGS =

mfstest_modestr_SOURCES = \
	mfstest_modestr.c mfstest.h \
	../mfsclient/modestr.h

mfstest_modestr_CFLAGS = -I$(top_srcdir)/mfsclient

# Unit test for the strdup+strtok+memcpy(str,opt,len+1) restore idiom
# used in mfscommon/statsdump.c:statsdump_parse(). Exercises the idiom
# in isolation; does not link against statsdump.c itself.
mfstest_strdup_strtok_restore_SOURCES = \
	mfstest_strdup_strtok_restore.c mfstest.h

mfstest_strdup_strtok_restore_CFLAGS =

distclean-local: distclean-am
	-rm -rf ./$(DEPDIR)
	-rm -f Makefile
