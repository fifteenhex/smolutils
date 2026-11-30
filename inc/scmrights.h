// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef _SMOLUTILS_SCMRIGHTS_H
#define _SMOLUTILS_SCMRIGHTS_H

#define SCM_FDS_MAX 8
#define SCM_RIGHTS_SPACE(_nfds) CMSG_SPACE((_nfds) * sizeof(int))
#define DECLARE_SCM_RIGHTS_BUF(_name, _nfds)				\
	union {								\
		struct cmsghdr align;					\
		unsigned char buf[SCM_RIGHTS_SPACE(_nfds)];		\
	} _name

/*
 * Pack fds into ctrl, and point msg at ctrl, the buffer for ctrl should be
 * alloc'd using DECLARE_SCM_RIGHTS_BUF.
 */
static inline int scm_rights_pack(struct msghdr *msg, void *ctrl, size_t ctrllen,
				  const int *fds, unsigned int nfds)
{
	size_t fdslen = nfds * sizeof(*fds);
	struct cmsghdr *cmsg;

	if (nfds == 0 || SCM_RIGHTS_SPACE(nfds) > ctrllen) {
		errno = EINVAL;
		return -1;
	}

	memset(ctrl, 0, SCM_RIGHTS_SPACE(nfds));
	msg->msg_control = ctrl;
	msg->msg_controllen = SCM_RIGHTS_SPACE(nfds);

	cmsg = CMSG_FIRSTHDR(msg);
	cmsg->cmsg_level = SOL_SOCKET;
	cmsg->cmsg_type = SCM_RIGHTS;
	cmsg->cmsg_len = CMSG_LEN(fdslen);
	memcpy(CMSG_DATA(cmsg), fds, fdslen);

	return 0;
}

/* This is for cleaning up the fds when we have rejected them. */
static inline void scm_rights_close(const struct cmsghdr *cmsg)
{
	size_t nfds = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
	int fd;

	for (size_t i = 0; i < nfds; i++) {
		/* CMSG_DATA() is only int aligned by luck, so copy */
		memcpy(&fd, CMSG_DATA(cmsg) + (i * sizeof(fd)), sizeof(fd));
		close(fd);
	}
}

/*
 * Unpack the fds from msg in to fds. Closes all of the fds we got passed
 * if there were too many.
 */
static inline int scm_rights_unpack(const struct msghdr *msg, int *fds,
				    unsigned int maxfds)
{
	bool toomany = (msg->msg_flags & MSG_CTRUNC) != 0;
	unsigned int nfds = 0;
	struct cmsghdr *cmsg;

	for (cmsg = CMSG_FIRSTHDR(msg); cmsg; cmsg = CMSG_NXTHDR(msg, cmsg)) {
		size_t n;

		if (cmsg->cmsg_level != SOL_SOCKET ||
		    cmsg->cmsg_type != SCM_RIGHTS)
			continue;

		n = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
		if (n > maxfds - nfds)
			toomany = true;

		if (toomany) {
			scm_rights_close(cmsg);
			continue;
		}

		memcpy(fds + nfds, CMSG_DATA(cmsg), n * sizeof(int));
		nfds += n;
	}

	if (toomany) {
		for (unsigned int i = 0; i < nfds; i++)
			close(fds[i]);
		errno = EMSGSIZE;
		return -1;
	}

	return nfds;
}

/*
 * Send len bytes of buf with nfds fds riding along. A stream socket
 * needs at least one byte of data for the fds to go anywhere, so with
 * len 0 a single 0 byte is sent instead.
 */
static inline ssize_t scm_send_fds(int sock, const void *buf, size_t len,
				   const int *fds, unsigned int nfds, int flags)
{
	DECLARE_SCM_RIGHTS_BUF(ctrl, SCM_FDS_MAX);
	char dummy = 0;
	struct iovec iov = {
		.iov_base = len ? (void *) buf : &dummy,
		.iov_len = len ? len : 1,
	};
	struct msghdr msg = {
		.msg_iov = &iov,
		.msg_iovlen = 1,
	};

	if (nfds && scm_rights_pack(&msg, ctrl.buf, sizeof(ctrl.buf), fds, nfds))
		return -1;

	return sendmsg(sock, &msg, flags);
}

static inline ssize_t scm_send_fds_nobuf(int sock, const int *fds,
					 unsigned int nfds, int flags)
{
	return scm_send_fds(sock, NULL, 0, fds, nfds, flags);
}

/*
 * Receive up to len bytes into buf and up to SCM_FDS_MAX fds into fds,
 * *nfds is set to how many fds came. Pass MSG_CMSG_CLOEXEC in flags to
 * have the new fds marked close-on-exec. With len 0 the single byte
 * scm_send_fds() sends in that case is read and thrown away.
 *
 * Returns what recvmsg() did, 0 at the end of a stream (so 1 for a len 0
 * receive that got a message). The data and the fds both have to fit:
 * if they don't, any fds that came are closed and this fails with EMSGSIZE.
 */
static inline ssize_t scm_recv_fds(int sock, void *buf, size_t len,
				   int *fds, unsigned int *nfds,
				   int flags)
{
	DECLARE_SCM_RIGHTS_BUF(ctrl, SCM_FDS_MAX);
	char dummy;
	struct iovec iov = {
		.iov_base = len ? buf : &dummy,
		.iov_len = len ? len : 1,
	};
	struct msghdr msg = {
		.msg_iov = &iov,
		.msg_iovlen = 1,
		.msg_control = ctrl.buf,
		.msg_controllen = sizeof(ctrl.buf),
	};
	unsigned fds_sz = *nfds;
	ssize_t ret;
	int n;

	*nfds = 0;

	ret = recvmsg(sock, &msg, flags);
	if (ret < 0)
		return ret;

	n = scm_rights_unpack(&msg, fds, fds_sz);
	if (n < 0)
		return -1;

	if (msg.msg_flags & MSG_TRUNC) {
		for (int i = 0; i < n; i++)
			close(fds[i]);
		errno = EMSGSIZE;
		return -1;
	}

	*nfds = n;

	return ret;
}

static inline ssize_t scm_recv_fds_nobuf(int sock, int *fds, unsigned int *nfds,
					 int flags)
{
	return scm_recv_fds(sock, NULL, 0, fds, nfds, flags);
}


#endif /* _SMOLUTILS_SCMRIGHTS_H */
