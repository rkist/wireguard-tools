// SPDX-License-Identifier: GPL-2.0 OR MIT
/*
 * Copyright (C) 2026 Raul Kist. All Rights Reserved.
 *
 * The up, down, save and strip subcommands hand off to wg-quick(8), so the
 * whole tool is reachable under one command name.
 */

#ifndef _WIN32

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "subcommands.h"

#ifndef WG_QUICK_PATH
#define WG_QUICK_PATH "wg-quick"
#endif

int quick_main(int argc, const char *argv[])
{
	const char *quick_argv[argc + 2];

	quick_argv[0] = WG_QUICK_PATH;
	if (argc == 2 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) {
		quick_argv[1] = "--help";
		quick_argv[2] = NULL;
	} else {
		memcpy(quick_argv + 1, argv, argc * sizeof(*argv));
		quick_argv[argc + 1] = NULL;
	}

	/* Prefer the wg-quick installed with this tool; use $PATH when it isn't there,
	 * e.g. when the binary was built for a different PREFIX than it was installed to. */
	if (strchr(WG_QUICK_PATH, '/')) {
		execv(WG_QUICK_PATH, (char *const *)quick_argv);
		if (errno != ENOENT)
			goto err;
	}
	quick_argv[0] = "wg-quick";
	execvp("wg-quick", (char *const *)quick_argv);
err:
	fprintf(stderr, "%s: unable to run wg-quick: %s\n", PROG_NAME, strerror(errno));
	return 1;
}

#endif
