// SPDX-License-Identifier: GPL-3.0-or-later

#include "config.h"
#include "common.h"

#include "inc/ipc.h"

int main(int argc, char **argv, char **envp)
{
	int __cleanup_fd fd = -1;
	int ret;

	ret = smolipc_client_connect("/tmp/bleh.sock");
	if (ret < 0) {
		printf("Failed to connect to IPC server: %d\n", ret);
		return 1;
	}

	fd = ret;
	printf("connected to IPC server\n");

	while (1) {
		int fds[] = { 0 };
		int nfds = ARRAY_SIZE(fds);

		ret = scm_recv_fds(fd, NULL, 0, fds, &nfds, 0);

		printf("ret %d\n", ret);
		if (!ret) {
			printf("IPC kicked us or exited\n");
			return 1;
		}

		if (ret <= 0) {
			printf("mmmm %d: %d\n", ret);
			return 1;
		}

		/* passing len = 0 above should give 1 on success .. confusing :/ */
		if (ret == 1) {
			printf("Got %d FDs\n", nfds);
			break;
		}

	}

	return 0;
}
