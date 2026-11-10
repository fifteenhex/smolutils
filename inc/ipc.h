// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_IPC_H
#define _SMOLUTILS_IPC_H

#include "cleanup.h"
#include "scmrights.h"

/* SCM_RIGHTS domain socket stuff */

/* peer to peer */

static inline int smolipc_create_socketpair(void)
{
	int sockets[2];
	int ret;

	ret = socketpair(AF_UNIX, SOCK_STREAM, 0, sockets);
	if (ret)
		return ret;

	return 0;
}

/* */
static inline int smolipc_server_create(const char *path, int backlog)
{
	struct sockaddr_un addr = {
		.sun_family = AF_UNIX,
	};
	int __cleanup_fd fd;
	int ret;

	/* Clean up any dangling socket file */
	unlink(path);

	/* Create unix socket and bind it */
	fd  = socket(AF_UNIX, SOCK_STREAM, 0);
	if (fd < 0)
		return fd;

	strncpy(addr.sun_path, path, strlen(path));

	ret = bind(fd, (struct sockaddr *)&addr, sizeof(struct sockaddr_un));
	if (ret < 0) {
		return ret;
	}

	/* Start listening */
	ret = listen(fd, backlog);
	if (ret)
		return ret;

	return keep_fd(&fd);
}

static inline int smolipc_server_accept(int fd)
{
	int conn_fd;

	conn_fd = accept(fd, NULL, NULL);
	if (conn_fd < 0)
		return conn_fd;

	return conn_fd;
}

static inline int smolipc_server_connect(const char *path)
{
	return 0;
}

/* memfd + futex stuff */

#endif  /* _SMOLUTILS_IPC_H */
