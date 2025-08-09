#include "defs.h"
#include "types.h"
#include "readline.h"
#include "runcmd.h"

char prompt[PRMTLEN] = { 0 };
stack_t ss;

static void
escribir_entero(int n)
{
	char buf[20];
	int i = 19;

	if (n == 0) {
		buf[i--] = '0';
	} else {
		while (n > 0 && i >= 0) {
			buf[i--] = '0' + (n % 10);
			n /= 10;
		}
	}

	if (write(1, &buf[i + 1], 19 - i) == -1) {
		perror("Problema con write");
	}
}

static void
sigchild_handler(int signum)
{
	(void) signum;
	pid_t pid = 0;
	int status;
	pid = waitpid(0, &status, WNOHANG);
	if (pid > 0) {
		char msg[] = "Proceso ";
		char msg2[] = " terminado\n";
		if (write(1, msg, sizeof(msg) - 1) == -1) {
			perror("Problema con write");
		}

		escribir_entero(pid);
		if (write(1, msg2, sizeof(msg2) - 1) == -1) {
			perror("Problema con write");
		}
	}
}

// runs a shell command
static void
run_shell()
{
	char *cmd;

	while (1) {
		errno = 0;
		cmd = read_line(prompt);

		if (cmd == NULL) {
			if (errno == EINTR) {
				continue;
			} else {
				break;
			}
		}

		if (run_cmd(cmd) == EXIT_SHELL) {
			if (ss.ss_sp != NULL) {
				free(ss.ss_sp);
			}
			return;
		}
	}
}

// initializes the shell
// with the "HOME" directory
static void
init_shell()
{
	char buf[BUFLEN] = { 0 };
	char *home = getenv("HOME");
	ss.ss_sp = malloc(SIGSTKSZ);
	if (ss.ss_sp == NULL) {
		perror("malloc");
		exit(EXIT_FAILURE);
	}

	ss.ss_size = SIGSTKSZ;
	ss.ss_flags = 0;
	if (sigaltstack(&ss, NULL) == -1) {
		perror("sigaltstack");
		exit(EXIT_FAILURE);
	}


	if (chdir(home) < 0) {
		snprintf(buf, sizeof buf, "cannot cd to %s ", home);
		perror(buf);
	} else {
		snprintf(prompt, sizeof prompt, "(%s)", home);
	}

	struct sigaction sa = { 0 };
	sa.sa_flags = SA_ONSTACK;
	sa.sa_handler = &sigchild_handler;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGCHLD, &sa, NULL);
}

int
main(void)
{
	init_shell();

	run_shell();

	return 0;
}
