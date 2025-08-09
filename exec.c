#include "exec.h"

void exec_redir(struct execcmd *r);
void exec_pipe(struct pipecmd *p);

// sets "key" with the key part of "arg"
// and null-terminates it
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  key = "KEY"
//
static void
get_environ_key(char *arg, char *key)
{
	int i;
	for (i = 0; arg[i] != '='; i++)
		key[i] = arg[i];

	key[i] = END_STRING;
}

// sets "value" with the value part of "arg"
// and null-terminates it
// "idx" should be the index in "arg" where "=" char
// resides
//
// Example:
//  - KEY=value
//  arg = ['K', 'E', 'Y', '=', 'v', 'a', 'l', 'u', 'e', '\0']
//  value = "value"
//
static void
get_environ_value(char *arg, char *value, int idx)
{
	size_t i, j;
	for (i = (idx + 1), j = 0; i < strlen(arg); i++, j++)
		value[j] = arg[i];

	value[j] = END_STRING;
}

// sets the environment variables received
// in the command line
//
// Hints:
// - use 'block_contains()' to
// 	get the index where the '=' is
// - 'get_environ_*()' can be useful here
static void
set_environ_vars(char **eargv, int eargc)
{
	int separator_index;
	char key[ARGSIZE] = { '\0' };
	char value[ARGSIZE] = { '\0' };
	for (int i = 0; i < eargc; i++) {
		separator_index = block_contains(eargv[i], '=');
		get_environ_key(eargv[i], key);
		get_environ_value(eargv[i], value, separator_index);
		setenv(key, value, 1);
	}
}

// opens the file in which the stdin/stdout/stderr
// flow will be redirected, and returns
// the file descriptor
//
// Find out what permissions it needs.
// Does it have to be closed after the execve(2) call?
//
// Hints:
// - if O_CREAT is used, add S_IWUSR and S_IRUSR
// 	to make it a readable normal file
static int
open_redir_fd(char *file, int flags)
{
	int flag_use = 0;

	if ((flags & O_CREAT) == O_CREAT)  // verificamos si creamos el archivo
	{
		flag_use = S_IWUSR | S_IRUSR;  // permisos de escritura y lectura
	}

	int fd = open(file,
	              flags | O_CLOEXEC,
	              flag_use);  // abrimos y cerramos el archivo

	if (fd < 0) {
		perror("Error al abrir el archivo");
		return -1;
	}

	return fd;
}


static void
redirect_input_output(struct execcmd *r)
{
	// set_environ_vars(r->eargv, r->eargc);


	// Redirigir a stdin si existe el archivo
	if (strlen(r->in_file) != 0) {
		int fd_in = open_redir_fd(r->in_file, O_RDONLY);

		if (fd_in < 0) {
			fprintf(stderr, "Error al abrir el archivo %s", r->in_file);
			_exit(-1);
		}

		dup2(fd_in, STDIN_FILENO);
		close(fd_in);
	}

	// Redirigir a stdout si existe el archivo
	if (strlen(r->out_file) != 0) {
		int fd_out =
		        open_redir_fd(r->out_file, O_WRONLY | O_CREAT | O_TRUNC);

		if (fd_out < 0) {
			fprintf(stderr, "Error al abrir el archivo %s", r->out_file);
			_exit(-1);
		}

		dup2(fd_out, STDOUT_FILENO);

		if (strlen(r->err_file) != 0 && strcmp(r->err_file, "&1") == 0) {
			dup2(fd_out, STDERR_FILENO);
		}

		close(fd_out);
	}

	// Redirigir stderr al archivo si existe err_file
	if (strlen(r->err_file) != 0 && strcmp(r->err_file, "&1") != 0) {
		int fd_err =
		        open_redir_fd(r->err_file, O_WRONLY | O_CREAT | O_TRUNC);

		if (fd_err < 0) {
			fprintf(stderr, "Error al abrir el archivo %s", r->err_file);
			_exit(-1);
		}

		dup2(fd_err, STDERR_FILENO);
		close(fd_err);
	}

	/*r->type = EXEC;
	exec_cmd((struct cmd *) r);
	free_command((struct cmd *) r);
	return 0;*/
}

// executes a command - does not return
//
// Hint:
// - check how the 'cmd' structs are defined
// 	in types.h
// - casting could be a good option
void
exec_cmd(struct cmd *cmd)
{
	// To be used in the different cases
	/*struct execcmd *e;
	struct backcmd *b;
	struct execcmd *r;
	struct pipecmd *p;*/

	switch (cmd->type) {
	case EXEC: {
		// execvp(cmd->scmd[0], cmd->scmd);
		struct execcmd *e = (struct execcmd *) cmd;
		set_environ_vars(e->eargv, e->eargc);

		int status = execvp(e->argv[0], e->argv);

		if (status < 0) {
			free_command((struct execcmd *) e);
			perror("Error al ejecutar execvp.");
			_exit(-1);
		}

		break;
	}
	case BACK: {
		// runs a command in background
		//
		// Your code here
		struct backcmd *b = (struct backcmd *) cmd;
		exec_cmd(b->c);
		_exit(-1);
		break;
	}

	case REDIR: {
		// changes the input/output/stderr flow
		//
		// To check if a redirection has to be performed
		// verify if file name's length (in the execcmd struct)
		// is greater than zero

		struct execcmd *r = (struct execcmd *) cmd;
		exec_redir(r);
		break;
	}

	case PIPE: {
		struct pipecmd *p = (struct pipecmd *) cmd;
		exec_pipe(p);
		// return exec_pipe(p);

		// printf("Pipes are not yet implemented\n");

		// free the memory allocated
		// for the pipe tree structure
		// free_command(parsed_pipe);

		break;
	}
	}
}

void
exec_redir(struct execcmd *r)
{
	int pid = fork();


	if (pid < 0) {
		perror("fork error en redireccion");
		_exit(-1);
	} else if (pid == 0) {
		set_environ_vars(r->eargv, r->eargc);
		redirect_input_output(r);
		r->type = EXEC;
		exec_cmd((struct cmd *) r);
	} else {
		wait(NULL);
		return;
	}
}

void
exec_pipe(struct pipecmd *p)
{
	int fd[2];

	if (pipe(fd) == -1) {
		perror("Error al crear el pipe");
		_exit(-1);
	}

	int f1 = fork();
	if (f1 == 0) {
		setpgid(0, 0);
		close(fd[READ]);
		dup2(fd[WRITE], STDOUT_FILENO);
		close(fd[WRITE]);
		exec_cmd(p->leftcmd);
		_exit(-1);
	}

	int f2 = fork();
	if (f2 == 0) {
		setpgid(0, 0);
		close(fd[WRITE]);
		dup2(fd[READ], STDIN_FILENO);
		close(fd[READ]);
		exec_cmd(p->rightcmd);
		_exit(-1);
	}

	close(fd[READ]);
	close(fd[WRITE]);

	waitpid(f1, NULL, 0);
	waitpid(f2, NULL, 0);

	// free_command((struct cmd *) p);
	_exit(0);
}
