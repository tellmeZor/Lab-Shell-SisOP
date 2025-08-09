#include "builtin.h"

// returns true if the 'exit' call
// should be performed
//
// (It must not be called from here)
int
exit_shell(char *cmd)
{
	if (strcmp(cmd, "exit") == 0)
		return true;

	return false;
}

// returns true if "chdir" was performed
//  this means that if 'cmd' contains:
// 	1. $ cd directory (change to 'directory')
// 	2. $ cd (change to $HOME)
//  it has to be executed and then return true
//
//  Remember to update the 'prompt' with the
//  	new directory.
//
// Examples:
//  1. cmd = ['c','d', ' ', '/', 'b', 'i', 'n', '\0']
//  2. cmd = ['c','d', '\0']
int cd(char *cmd) {
    char *ruta = NULL;

	if (!(cmd[0] == 'c' && cmd[1] == 'd')) {
        return false;
    }

    int i = 2;
    while (cmd[i] == ' ' || cmd[i] == '\t') {
        i++;
    }

    if (cmd[i] == '\0') {
        ruta = getenv("HOME");
        if (ruta == NULL) {
            fprintf(stderr, "cd: Variable HOME no establecida\n");
            return true;
        }
    } else {
        ruta = cmd + i;
    }

    if (chdir(ruta) < 0) {
        perror("Error en el cd.");
        return true;
    }

    return true;
}

// returns true if 'pwd' was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
pwd(char *cmd)
{
	if (strcmp(cmd, "pwd") != 0)
		return false;

	char buffer[1024];

	if (getcwd(buffer, sizeof(buffer)) == NULL) {
		perror("Error al cambiar de directorio.");
		return false;
	} else {
		printf("%s\n", buffer);
		return true;
	}
}

// returns true if `history` was invoked
// in the command line
//
// (It has to be executed here and then
// 	return true)
int
history(char *cmd)
{
	// Your code here

	return 0;
}
