// SPDX-License-Identifier: BSD-3-Clause

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include <fcntl.h>
#include <unistd.h>

#include "cmd.h"
#include "utils.h"

#define READ		0
#define WRITE		1
#define MAX_DIR_LENGTH		1024

/**
 * Internal change-directory command.
 */
static bool shell_cd(word_t *dir)
{
	/* TODO: Execute cd. */

	char* new_dir = get_word(dir); // Directory to be changed to
	char* cur_dir = getcwd(NULL, MAX_DIR_LENGTH); // Current directory, per man of cwd, NULL puts current directory in heap via malloc

	// If cd directory is absolute
	if (new_dir[0] == "/") {
		// Change dir to absolute dir, returns 1 if sucessful, 0 otherwise
		if (chdir(new_dir) == -1) {
			return 0;
		}

		return 1;
	}

	// Else if cd directory is a relative path, concatonates relative path to current path
	strcat(cur_dir, "/");
	strcat(cur_dir, new_dir);

	// Change dir to relative dir, returns 1 if sucessful, other otherwise
	if (chdir(cur_dir) == -1) {
		return 0;
	}

	free(cur_dir); // Free cur_dir because it is in heap
	return 1;
}

/**
 * Internal exit/quit command.
 */
static int shell_exit(void)
{
	/* TODO: Execute exit/quit. */

	return SHELL_EXIT; /* TODO: Replace with actual exit code. */
}

/**
* Internal pwd command
*/
static void shell_pwd(int out_fd) {
	char* cur_dir = getcwd(NULL, MAX_DIR_LENGTH);

	dprintf(out_fd, "%s\n", cur_dir);
	free(cur_dir);
}

/**
 * Parse a simple command (internal, environment variable assignment,
 * external command).
 */
static int parse_simple(simple_command_t *s, int level, command_t *father)
{
	/* TODO: Sanity checks. */
	char* command = get_word(s->verb); // Gets the command from simple_command_t struct

	/* TODO: If builtin command, execute the command. */

	// If command is exit
	if ((strcmp(command, "exit") == 0) || (strcmp(command, "quit") == 0)) {
		free(command); //I think this needs to be freed because get_word uses a realloc to store the word?
		return shell_exit();
	}

	// If command is cd
	if (strcmp(command, "cd") == 0) {
		//int old_stdout = dup(STDOUT_FILENO);
		//int old_stderr = dup(STDERR_FILENO);

		free(command);
		int ret_val;

		// If cd executes correctly, ret value set to 0, else -1
		if (shell_cd(s->params) == 1) {
			ret_val = 0;

		} else {
			ret_val = -1;
		}

		//dup2(old_stdout, STDOUT_FILENO);
		//dup2(old_stderr, STDERR_FILENO);
		return ret_val;
	}

	// If command is pwd
	if (strcmp(command, "pwd")) {
		//int old_stdout = dup(STDOUT_FILENO);
		//int old_stderr = dup(STDERR_FILENO);

		free(command);
		
		// Executes pwd
		shell_pwd(STDOUT_FILENO);

		//dup2(old_stdout, STDOUT_FILENO);
		//dup2(old_stderr, STDERR_FILENO);
		return 0;

	}


	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */

	 pid_t pid = fork();

	 // Child process
	 if (pid ==0) {
		int size;

		execvp(command, get_argv(s, &size));
		printf("'%s' failed", command);
		exit(1);

	// Parent process
	 } else {
		int status;

		waitpid(pid, &status, 0);

		free(command);

		if (WIFEXITED(status) && WEXITSTATUS(status)) {
			return 1;

		} else {
			return 0;
		}

	 }

	return 0; /* TODO: Replace with actual exit status. */
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */

	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Parse and execute a command.
 */
int parse_command(command_t *c, int level, command_t *father)
{
	/* TODO: sanity checks */

	if (c->op == OP_NONE) {
		/* TODO: Execute a simple command. */

		return parse_simple(c->scmd, level, c);

		//return 0; /* TODO: Replace with actual exit code of command. */
	}

	switch (c->op) {
	case OP_SEQUENTIAL:
		/* TODO: Execute the commands one after the other. */
		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */
		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */
		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */
		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */
		break;

	default:
		return SHELL_EXIT;
	}

	return 0; /* TODO: Replace with actual exit code of command. */
}
