// SPDX-License-Identifier: GPL-3.0-or-later

#include "config.h"
#include "common.h"

#include "inc/ipc.h"

int main(int argc, char **argv, char **envp)
{
	const char *sockpath = "/tmp/bleh.sock";
	DECLARE_SCM_RIGHTS_BUF(scmbuf, 1);
	struct msghdr msg = { 0 };
	int fds[] = { 0 };
	int ret;

	scm_rights_pack(&msg, &scmbuf, sizeof(scmbuf), fds, ARRAY_SIZE(fds));


	printf("Creating IPC server @ %s\n", sockpath);
	ret = smolipc_server_create(sockpath, 1);

	if (ret < 0) {
		printf("Failed to create IPC server: %d\n", ret);
		return 1;
	}



	return 0;
}
