/*
 * nsbind_exec: unshare into a new mount namespace with private propagation,
 * bind-mount a source over a destination, then exec a program inside that
 * namespace. Exists because Android's toybox has neither
 * `mount --make-rprivate` nor `unshare --propagation=private`, so the UMH
 * action's `unshare -m sh -c 'mount --bind ...'` inherits init's shared
 * propagation and the bind leaks back into every process on the phone.
 *
 * Usage:
 *   nsbind_exec <bind_src> <bind_dst> <exec_prog> <exec_args...>
 *
 * Exit codes:
 *   1: usage
 *   2: unshare(CLONE_NEWNS) failed
 *   3: make-private on / failed
 *   4: bind mount failed
 *   127: exec failed
 */
#define _GNU_SOURCE
#include <sched.h>
#include <stdio.h>
#include <sys/mount.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	if (argc < 4) {
		fprintf(stderr,
			"usage: %s <bind_src> <bind_dst> <exec_prog> [args...]\n",
			argv[0] ? argv[0] : "nsbind_exec");
		return 1;
	}
	if (unshare(CLONE_NEWNS) != 0) {
		perror("unshare(CLONE_NEWNS)");
		return 2;
	}
	if (mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) != 0) {
		perror("mount(/,MS_REC|MS_PRIVATE)");
		return 3;
	}
	if (mount(argv[1], argv[2], NULL, MS_BIND, NULL) != 0) {
		perror("mount(bind)");
		return 4;
	}
	execvp(argv[3], &argv[3]);
	perror("execvp");
	return 127;
}
