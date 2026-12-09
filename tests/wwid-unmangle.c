// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Copyright (c) 2018 SUSE Linux GmbH
 */

#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "cmocka-compat.h"
#include "structs.h"
#include "discovery.h"
#include "util.h"

#include "globals.c"

// #include "globals.c"
static char wwid_buf[WWID_SIZE];

int __wrap_check_wwids_file(const char *wwid, int write)
{
	return mock_type(int);
}

static void test_wwid_null(void **state)
{
	size_t res = maybe_unmangle_wwid(wwid_buf, NULL);

	assert_int_equal(res, 0);
	assert_string_equal(wwid_buf, "");
}

static void test_wwid_zero(void **state)
{
	size_t res = maybe_unmangle_wwid(wwid_buf, "");

	assert_int_equal(res, 0);
	assert_string_equal(wwid_buf, "");
}

/* contains no mangled chars */
static void test_wwid_no_unmangle_01(void **state)
{
	const char *const wwid = "simple";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains invalid character, not unmangled */
static void test_wwid_no_unmangle_02(void **state)
{
	const char *const wwid = "simple wwid";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains unicode character, not unmangled */
static void test_wwid_no_unmangle_03(void **state)
{
	const char *const wwid = "utf8→wwid";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains invalid character, not unmangled */
static void test_wwid_no_unmangle_04(void **state)
{
	const char *const wwid = "simple;wwid";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains invalid character, not unmangled */
static void test_wwid_no_unmangle_05(void **state)
{
	const char *const wwid = "simple\\wwid";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains unicode character, not unmangled */
static void test_wwid_no_unmangle_06(void **state)
{
	const char *const wwid = "utf8→wwid\x20space";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains invalid character, not unmangled */
static void test_wwid_no_unmangle_07(void **state)
{
	const char *const wwid = "invalid,wwid\x20space";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* contains invalid mangled char */
static void test_wwid_no_unmangle_08(void **state)
{
	const char *const wwid = "invalid\\x1wwid";
	size_t res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

/* test that WWID_SIZE doesn't overflow */
static void test_wwid_overlong_01(void **state)
{
	char wwid[WWID_SIZE + 2];
	size_t res;
	memset(wwid, 'A', sizeof(wwid) - 1);

	wwid[sizeof(wwid) - 1] = '\0';
	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(wwid));
	wwid[WWID_SIZE - 1] = '\0';
	assert_string_equal(wwid_buf, wwid);
}

/* mangle sequence at the end, fits after mangling */
static void test_wwid_overlong_02(void **state)
{
	char wwid[WWID_SIZE];
	size_t res;
	memset(wwid, 'A', sizeof(wwid) - 1);

	wwid[sizeof(wwid) - 1] = '\0';
	strlcpy(wwid + sizeof(wwid) - 5, "\\x20", 5);
	memcpy(wwid, "\\x20", 4);

	will_return_int(__wrap_check_wwids_file, 0);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	wwid[3] = ' ';
	strlcpy(wwid + sizeof(wwid) - 5, " ", 5);
	assert_int_equal(res, strlen(wwid + 3));
	assert_string_equal(wwid_buf, wwid + 3);
}

/* truncated mangle sequence at the end, will not be unmangled */
static void test_wwid_overlong_03(void **state)
{
	char wwid[WWID_SIZE + 5];
	size_t res;
	memset(wwid, 'A', sizeof(wwid) - 1);

	wwid[sizeof(wwid) - 1] = '\0';
	strlcpy(wwid + sizeof(wwid) - 4, "\\x20", 4);
	memcpy(wwid, "\\x20", 4);

	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(wwid));
	wwid[WWID_SIZE - 1] = '\0';
	assert_string_equal(wwid_buf, wwid);
}

/* overlong string fits after unmangling */
static void test_wwid_overlong_04(void **state)
{
	char wwid[WWID_SIZE + 3];
	size_t res;
	memset(wwid, 'A', sizeof(wwid) - 1);

	wwid[sizeof(wwid) - 1] = '\0';
	strlcpy(wwid, "\\x20", sizeof(wwid));

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	wwid[3] = ' ';
	assert_int_equal(res, strlen(wwid + 3));
	assert_string_equal(wwid_buf, wwid + 3);
}

static void test_wwid_unmangle_01(void **state)
{
	const char *const wwid = "wwid\\x20with\\x20spaces";
	const char *const expected = "wwid with spaces";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

static void test_wwid_unmangle_02(void **state)
{
	const char *const wwid = "wwid\\x2cwith\\x2ccommas";
	const char *const expected = "wwid,with,commas";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

static void test_wwid_unmangle_03(void **state)
{
	const char *const wwid = "\\x20\\x20wwid\\x20\\x20\\x20with\\x20spaces\\x20";
	const char *const expected = "  wwid   with spaces ";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

static void test_wwid_unmangle_04(void **state)
{
	const char *const wwid = "wwid\\x20with\\x5cbackslash";
	const char *const expected = "wwid with\\backslash";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

/* mangled space, unmangled twice */
static void test_wwid_unmangle_05(void **state)
{
	const char *const wwid = "wwid\\x20with\\x5cx20mangled\\x20space";
	const char *const expected = "wwid with mangled space";
	size_t res;

	skip();

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

/* mangled backslash, unmangled twice */
static void test_wwid_unmangle_06(void **state)
{
	const char *const wwid = "wwid\\x20with\\x5cx5cmangled\\x20backslash";
	const char *const expected = "wwid with\\mangled backslash";
	size_t res;

	skip();

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

static void test_wwid_unmangle_07(void **state)
{
	const char *const wwid = "wwid\\x20with\\x09unprintable";
	const char *const expected = "wwid with_unprintable";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

/* contains hex sequence before unicode character, not unmangled */
static void test_wwid_unmangle_08(void **state)
{
	const char *const wwid = "utf8\\x20→wwid";
	const char *const unmangled = "utf8 →wwid";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(unmangled));
	assert_string_equal(wwid_buf, unmangled);
}

/* contains unicode character before hex sequence, not unmangled */
static void test_wwid_unmangle_09(void **state)
{
	const char *const wwid = "utf8→\\x20wwid";
	const char *const unmangled = "utf8→ wwid";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(unmangled));
	assert_string_equal(wwid_buf, unmangled);
}

/*
 * contains both invalid character and hex sequence
 * will be unmangled, replacing the illegal character
 * with '_'.
 */
static void test_wwid_unmangle_10(void **state)
{
	const char *const wwid = "invalid\\x20;wwid";
	const char *const unmangled = "invalid _wwid";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(unmangled));
	assert_string_equal(wwid_buf, unmangled);
}

/* like test_wwid_unmangle_10, invalid character before hex sequence */
static void test_wwid_unmangle_11(void **state)
{
	const char *const wwid = "invalid;wwid\\x20";
	const char *const unmangled = "invalid_wwid ";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 1);
	res = maybe_unmangle_wwid(wwid_buf, wwid);
	assert_int_equal(res, strlen(unmangled));
	assert_string_equal(wwid_buf, unmangled);
}

static void test_wwid_unmangled_exists(void **state)
{
	const char *const wwid = "wwid\\x20with\\x20spaces";
	const char *const expected = "wwid with spaces";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 0);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(expected));
	assert_string_equal(wwid_buf, expected);
}

static void test_wwid_orig_exists(void **state)
{
	const char *const wwid = "wwid\\x20with\\x20spaces";
	size_t res;

	will_return_int(__wrap_check_wwids_file, 1);
	will_return_int(__wrap_check_wwids_file, 0);
	res = maybe_unmangle_wwid(wwid_buf, wwid);

	assert_int_equal(res, strlen(wwid));
	assert_string_equal(wwid_buf, wwid);
}

static int test_uevent_wwid_mangle(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_wwid_null),
		cmocka_unit_test(test_wwid_zero),
		cmocka_unit_test(test_wwid_no_unmangle_01),
		cmocka_unit_test(test_wwid_no_unmangle_02),
		cmocka_unit_test(test_wwid_no_unmangle_03),
		cmocka_unit_test(test_wwid_no_unmangle_04),
		cmocka_unit_test(test_wwid_no_unmangle_05),
		cmocka_unit_test(test_wwid_no_unmangle_06),
		cmocka_unit_test(test_wwid_no_unmangle_07),
		cmocka_unit_test(test_wwid_no_unmangle_08),
		cmocka_unit_test(test_wwid_overlong_01),
		cmocka_unit_test(test_wwid_overlong_02),
		cmocka_unit_test(test_wwid_overlong_03),
		cmocka_unit_test(test_wwid_overlong_04),
		cmocka_unit_test(test_wwid_unmangle_01),
		cmocka_unit_test(test_wwid_unmangle_02),
		cmocka_unit_test(test_wwid_unmangle_03),
		cmocka_unit_test(test_wwid_unmangle_04),
		cmocka_unit_test(test_wwid_unmangle_05),
		cmocka_unit_test(test_wwid_unmangle_06),
		cmocka_unit_test(test_wwid_unmangle_07),
		cmocka_unit_test(test_wwid_unmangle_08),
		cmocka_unit_test(test_wwid_unmangle_09),
		cmocka_unit_test(test_wwid_unmangle_10),
		cmocka_unit_test(test_wwid_unmangle_11),
		cmocka_unit_test(test_wwid_unmangled_exists),
		cmocka_unit_test(test_wwid_orig_exists),
	};
	return cmocka_run_group_tests(tests, NULL, NULL);
}

/*
 * Mangle/unmangle round trip tests.
 *
 * Start from the "real" WWID of a device, mangle it like an external tool
 * would, and feed the result to maybe_unmangle_wwid().
 */
enum mangler {
	NO_MANGLE,	/* sg_inq before 2fe1452, SCSI name string */
	SG_INQ_MANGLE,	/* sg_inq after 2fe1452, SCSI name string */
	SCSI_ID_MANGLE, /* systemd's scsi_id */
	N_MANGLERS,
};

static const char *const mangler_name[N_MANGLERS] = {
	[NO_MANGLE] = "none",
	[SG_INQ_MANGLE] = "sg_inq",
	[SCSI_ID_MANGLE] = "scsi_id",
};

struct mangle_result {
	const char *mangled; /* output of the external tool */
	const char *result;  /* output of maybe_unmangle_wwid() */
};

struct mangle_test {
	const char *orig;
	struct mangle_result r[N_MANGLERS];
};

/* Characters allowed by sg_inq, libdm, and udev (without UTF-8) */
static bool is_safe_char(char c)
{
	return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
	       (c >= 'a' && c <= 'z') || (c && strchr("#+-.:=@_", c));
}

/*
 * Length of the UTF-8 multibyte character at s, 0 if there's none.
 * Simplified version of systemd's utf8_encoded_valid_unichar(),
 * it doesn't check for overlong encodings and surrogates.
 */
static int utf8_len(const char *s)
{
	unsigned char c = *s;
	int i, len;

	if (c >= 0xc2 && c <= 0xdf)
		len = 2;
	else if (c >= 0xe0 && c <= 0xef)
		len = 3;
	else if (c >= 0xf0 && c <= 0xf4)
		len = 4;
	else
		return 0;
	for (i = 1; i < len; i++)
		if (((unsigned char)s[i] & 0xc0) != 0x80)
			return 0;
	return len;
}

/* like sg_inq after 2fe1452 */
static void sg_inq_mangle(const char *src, char *dst, size_t size)
{
	char *end = dst + size;

	for (; *src; src++) {
		if (is_safe_char(*src))
			*dst++ = *src;
		else
			dst += snprintf(dst, end - dst, "\\x%02x",
					(unsigned char)*src);
		assert_true(dst < end);
	}
	*dst = '\0';
}

/*
 * like scsi_id for ID_SERIAL: udev_replace_whitespace() followed by
 * udev_replace_chars(). '\x' and valid UTF-8 are passed through.
 */
static void scsi_id_mangle(const char *src, char *dst, size_t size)
{
	char *end = dst + size;
	bool space = false;
	int len;

	while (*src && strchr(" \t\n\r", *src))
		src++;
	for (; *src; src++) {
		if (isspace(*src)) {
			space = true;
			continue;
		}
		if (space) {
			*dst++ = '_';
			space = false;
		}
		if (is_safe_char(*src))
			*dst++ = *src;
		else if (src[0] == '\\' && src[1] == 'x') {
			*dst++ = *src++;
			*dst++ = *src;
		} else if ((len = utf8_len(src)) > 0) {
			memcpy(dst, src, len);
			dst += len;
			src += len - 1;
		} else
			*dst++ = '_';
		assert_true(dst < end);
	}
	*dst = '\0';
}

static void mangle(enum mangler m, const char *src, char *dst, size_t size)
{
	switch (m) {
	case SG_INQ_MANGLE:
		sg_inq_mangle(src, dst, size);
		break;
	case SCSI_ID_MANGLE:
		scsi_id_mangle(src, dst, size);
		break;
	default:
		assert_true(strlcpy(dst, src, size) < size);
		break;
	}
}

static bool has_hex_seq(const char *s)
{
	for (; *s; s++)
		if (s[0] == '\\' && s[1] == 'x' && isxdigit(s[2]) &&
		    isxdigit(s[3]))
			return true;
	return false;
}

/*
 * libdm (with the default mangling mode "auto") rejects names that look
 * mangled more than once, or contain both '\x' sequences and characters
 * that it would mangle. Non-ASCII characters count as the latter.
 */
static bool libdm_rejects(const char *s)
{
	bool mangled = false, invalid = false;

	if (strstr(s, "\\x5cx"))
		return true;
	for (; *s; s++) {
		if (s[0] == '\\' && s[1] == 'x') {
			if (strnlen(s, 4) < 4)
				return true;
			mangled = true;
			s += 3;
		} else if (!is_safe_char(*s))
			invalid = true;
	}
	return mangled && invalid;
}

/*
 * The name that libdm reports for a map created with the given name.
 * Unless the name contains '\x', libdm mangles it on map creation and
 * unmangles it on readout, which is a no-op. Otherwise, the name is
 * considered mangled already, and only unmangled on readout.
 * Like unmangle_string(), accept 1-digit hex numbers, and stop at errors.
 */
static void libdm_roundtrip(const char *src, char *dst)
{
	const char *s, *end = src + strlen(src);
	char *d = dst;
	unsigned int code;
	bool unmangled = false;

	for (s = src; *s; s++, d++) {
		if (s[0] == '\\' && s[1] == 'x') {
			if (end - s < 4 || sscanf(s + 2, "%2x", &code) != 1)
				break;
			*d = code;
			s += 3;
			unmangled = true;
		} else
			*d = *s;
	}
	*d = '\0';
	if (!unmangled)
		strcpy(dst, src);
}

/* For the skip argument of run_mangle_test() */
#define SKIP(m) (1U << (m))

/* skip: bitmask of tools for which the test is known to fail */
static void run_mangle_test(const struct mangle_test *t, unsigned int skip)
{
	char mangled[4 * WWID_SIZE], dm[WWID_SIZE];
	enum mangler m;
	size_t res;
	bool skipped = false;

	for (m = 0; m < N_MANGLERS; m++) {
		const struct mangle_result *r = &t->r[m];

		if (skip & SKIP(m)) {
			condlog(3, "%-8s \"%s\" skipped", mangler_name[m], t->orig);
			skipped = true;
			continue;
		}
		mangle(m, t->orig, mangled, sizeof(mangled));
		/*
		 * check_wwids_file() is only called if mangle sequences
		 * were found and unmangling would change the WWID.
		 * Return 1 from both calls to check_wwids_file(): Pretend
		 * that neither the unmangled nor the original WWID is known.
		 */
		if (strcmp(r->result, mangled)) {
			will_return_int(__wrap_check_wwids_file, 1);
			will_return_int(__wrap_check_wwids_file, 1);
		}
		res = maybe_unmangle_wwid(wwid_buf, mangled);
		libdm_roundtrip(wwid_buf, dm);
		condlog(3, "%-8s \"%s\" -> \"%s\" -> \"%s\"", mangler_name[m],
			t->orig, mangled, wwid_buf);

		assert_string_equal(mangled, r->mangled);
		if (libdm_rejects(wwid_buf))
			condlog(2, "%s: libdm would reject \"%s\"",
				mangler_name[m], wwid_buf);
		assert_false(libdm_rejects(wwid_buf));
		/* libdm must not change the WWID */
		if (strcmp(dm, wwid_buf))
			condlog(2, "%s: libdm would change \"%s\" to \"%s\"",
				mangler_name[m], wwid_buf, dm);
		assert_false(has_hex_seq(wwid_buf));
		assert_string_equal(dm, wwid_buf);
		assert_int_equal(res, strlen(r->result));
		assert_string_equal(wwid_buf, r->result);
	}
	if (skipped)
		skip();
}

/* illegal ASCII characters */
static void test_mangle_illegal_01(void **state)
{
	static const struct mangle_test t = {
		"X,Y;Z",
		{
			[NO_MANGLE] = { "X,Y;Z", "X,Y;Z" },
			[SG_INQ_MANGLE] = { "X\\x2cY\\x3bZ", "X,Y;Z" },
			[SCSI_ID_MANGLE] = { "X_Y_Z", "X_Y_Z" },
		}
	};
	run_mangle_test(&t, 0);
}

/* space and backslash */
static void test_mangle_illegal_02(void **state)
{
	static const struct mangle_test t = {
		"X Y\\Z",
		{
			[NO_MANGLE] = { "X Y\\Z", "X Y\\Z" },
			[SG_INQ_MANGLE] = { "X\\x20Y\\x5cZ", "X Y\\Z" },
			[SCSI_ID_MANGLE] = { "X_Y_Z", "X_Y_Z" },
		}
	};
	run_mangle_test(&t, 0);
}

/* backslash at the beginning */
static void test_mangle_illegal_03(void **state)
{
	static const struct mangle_test t = {
		"\\X,Y",
		{
			[NO_MANGLE] = { "\\X,Y", "\\X,Y" },
			[SG_INQ_MANGLE] = { "\\x5cX\\x2cY", "\\X,Y" },
			[SCSI_ID_MANGLE] = { "_X_Y", "_X_Y" },
		}
	};
	run_mangle_test(&t, 0);
}

/* '\x' followed by non-hex characters */
static void test_mangle_illegal_04(void **state)
{
	static const struct mangle_test t = {
		"X\\xZZY",
		{
			[NO_MANGLE] = { "X\\xZZY", "X\\xZZY" },
			[SG_INQ_MANGLE] = { "X\\x5cxZZY", "X\\xZZY" },
			[SCSI_ID_MANGLE] = { "X\\xZZY", "X\\xZZY" },
		}
	};
	run_mangle_test(&t, 0);
}

/* leading, trailing, and repeated whitespace */
static void test_mangle_illegal_05(void **state)
{
	static const struct mangle_test t = {
		" X  Y\tZ ",
		{
			[NO_MANGLE] = { " X  Y\tZ ", " X  Y\tZ " },
			[SG_INQ_MANGLE] = { "\\x20X\\x20\\x20Y\\x09Z\\x20", " X  Y_Z " },
			[SCSI_ID_MANGLE] = { "X_Y_Z", "X_Y_Z" },
		}
	};
	run_mangle_test(&t, 0);
}

/* non-ASCII UTF-8 characters */
static void test_mangle_utf8_01(void **state)
{
	static const struct mangle_test t = {
		"XÄY→Z",
		{
			[NO_MANGLE] = { "XÄY→Z", "XÄY→Z" },
			[SG_INQ_MANGLE] = { "X\\xc3\\x84Y\\xe2\\x86\\x92Z", "XÄY→Z" },
			[SCSI_ID_MANGLE] = { "XÄY→Z", "XÄY→Z" },
		}
	};
	run_mangle_test(&t, 0);
}

/* invalid UTF-8 (truncated sequence) */
static void test_mangle_utf8_02(void **state)
{
	static const struct mangle_test t = {
		"X\xe2\x86Y",
		{
			[NO_MANGLE] = { "X\xe2\x86Y", "X\xe2\x86Y" },
			[SG_INQ_MANGLE] = { "X\\xe2\\x86Y", "X\xe2\x86Y" },
			[SCSI_ID_MANGLE] = { "X__Y", "X__Y" },
		}
	};
	run_mangle_test(&t, 0);
}

/* \xHH sequence */
static void test_mangle_hex_01(void **state)
{
	static const struct mangle_test t = {
		"X\\x3bY",
		{
			[NO_MANGLE] = { "X\\x3bY", "X;Y" },
			[SG_INQ_MANGLE] = { "X\\x5cx3bY", "X;Y" },
			[SCSI_ID_MANGLE] = { "X\\x3bY", "X;Y" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* \xHH sequences encoding a UTF-8 character */
static void test_mangle_hex_02(void **state)
{
	static const struct mangle_test t = {
		"X\\xe2\\x86\\x92Y",
		{
			[NO_MANGLE] = { "X\\xe2\\x86\\x92Y", "X→Y" },
			[SG_INQ_MANGLE] = { "X\\x5cxe2\\x5cx86\\x5cx92Y", "X→Y" },
			[SCSI_ID_MANGLE] = { "X\\xe2\\x86\\x92Y", "X→Y" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* \xHH sequence encoding an unprintable character */
static void test_mangle_hex_03(void **state)
{
	static const struct mangle_test t = {
		"X\\x09Y",
		{
			[NO_MANGLE] = { "X\\x09Y", "X_Y" },
			[SG_INQ_MANGLE] = { "X\\x5cx09Y", "X_Y" },
			[SCSI_ID_MANGLE] = { "X\\x09Y", "X_Y" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* \xHH sequence that has been mangled several times */
static void test_mangle_hex_04(void **state)
{
	static const struct mangle_test t = {
		"X\\x5cx5cx3bY",
		{
			[NO_MANGLE] = { "X\\x5cx5cx3bY", "X;Y" },
			[SG_INQ_MANGLE] = { "X\\x5cx5cx5cx3bY", "X;Y" },
			[SCSI_ID_MANGLE] = { "X\\x5cx5cx3bY", "X;Y" },
		}
	};
	run_mangle_test(&t, SKIP(NO_MANGLE) | SKIP(SG_INQ_MANGLE) |
				    SKIP(SCSI_ID_MANGLE));
}

/* illegal ASCII and UTF-8 characters */
static void test_mangle_combo_01(void **state)
{
	static const struct mangle_test t = {
		"X→Y;Z",
		{
			[NO_MANGLE] = { "X→Y;Z", "X→Y;Z" },
			[SG_INQ_MANGLE] = { "X\\xe2\\x86\\x92Y\\x3bZ", "X→Y;Z" },
			[SCSI_ID_MANGLE] = { "X→Y_Z", "X→Y_Z" },
		}
	};
	run_mangle_test(&t, 0);
}

/* illegal ASCII character before \xHH sequence */
static void test_mangle_combo_02(void **state)
{
	static const struct mangle_test t = {
		"X,Y\\x3bZ",
		{
			[NO_MANGLE] = { "X,Y\\x3bZ", "X_Y;Z" },
			[SG_INQ_MANGLE] = { "X\\x2cY\\x5cx3bZ", "X,Y;Z" },
			[SCSI_ID_MANGLE] = { "X_Y\\x3bZ", "X_Y;Z" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* illegal ASCII character after \xHH sequence */
static void test_mangle_combo_03(void **state)
{
	static const struct mangle_test t = {
		"X\\x3bY,Z",
		{
			[NO_MANGLE] = { "X\\x3bY,Z", "X;Y_Z" },
			[SG_INQ_MANGLE] = { "X\\x5cx3bY\\x2cZ", "X;Y,Z" },
			[SCSI_ID_MANGLE] = { "X\\x3bY_Z", "X;Y_Z" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* UTF-8 character before \xHH sequence */
static void test_mangle_combo_04(void **state)
{
	static const struct mangle_test t = {
		"X→Y\\x3bZ",
		{
			[NO_MANGLE] = { "X→Y\\x3bZ", "X→Y;Z" },
			[SG_INQ_MANGLE] = { "X\\xe2\\x86\\x92Y\\x5cx3bZ", "X→Y;Z" },
			[SCSI_ID_MANGLE] = { "X→Y\\x3bZ", "X→Y;Z" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* UTF-8 character after \xHH sequence */
static void test_mangle_combo_05(void **state)
{
	static const struct mangle_test t = {
		"X\\x3bY→Z",
		{
			[NO_MANGLE] = { "X\\x3bY→Z", "X;Y→Z" },
			[SG_INQ_MANGLE] = { "X\\x5cx3bY\\xe2\\x86\\x92Z", "X;Y→Z" },
			[SCSI_ID_MANGLE] = { "X\\x3bY→Z", "X;Y→Z" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* illegal ASCII, UTF-8 character, and \xHH sequence */
static void test_mangle_combo_06(void **state)
{
	static const struct mangle_test t = {
		"X→Y,Z\\x3b",
		{
			[NO_MANGLE] = { "X→Y,Z\\x3b", "X→Y_Z;" },
			[SG_INQ_MANGLE] = { "X\\xe2\\x86\\x92Y\\x2cZ\\x5cx3b", "X→Y,Z;" },
			[SCSI_ID_MANGLE] = { "X→Y_Z\\x3b", "X→Y_Z;" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

/* \xHH sequence, UTF-8 character, and illegal ASCII */
static void test_mangle_combo_07(void **state)
{
	static const struct mangle_test t = {
		"X\\x3bY→Z,",
		{
			[NO_MANGLE] = { "X\\x3bY→Z,", "X;Y→Z_" },
			[SG_INQ_MANGLE] = { "X\\x5cx3bY\\xe2\\x86\\x92Z\\x2c", "X;Y→Z," },
			[SCSI_ID_MANGLE] = { "X\\x3bY→Z_", "X;Y→Z_" },
		}
	};
	run_mangle_test(&t, SKIP(SG_INQ_MANGLE));
}

static int test_wwid_mangle_unmangle(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_mangle_illegal_01),
		cmocka_unit_test(test_mangle_illegal_02),
		cmocka_unit_test(test_mangle_illegal_03),
		cmocka_unit_test(test_mangle_illegal_04),
		cmocka_unit_test(test_mangle_illegal_05),
		cmocka_unit_test(test_mangle_utf8_01),
		cmocka_unit_test(test_mangle_utf8_02),
		cmocka_unit_test(test_mangle_hex_01),
		cmocka_unit_test(test_mangle_hex_02),
		cmocka_unit_test(test_mangle_hex_03),
		cmocka_unit_test(test_mangle_hex_04),
		cmocka_unit_test(test_mangle_combo_01),
		cmocka_unit_test(test_mangle_combo_02),
		cmocka_unit_test(test_mangle_combo_03),
		cmocka_unit_test(test_mangle_combo_04),
		cmocka_unit_test(test_mangle_combo_05),
		cmocka_unit_test(test_mangle_combo_06),
		cmocka_unit_test(test_mangle_combo_07),
	};
	return cmocka_run_group_tests(tests, NULL, NULL);
}

int main(void)
{
	int ret = 0;

	init_test_verbosity(-1);
	ret += test_uevent_wwid_mangle();
	ret += test_wwid_mangle_unmangle();
	return ret;
}
