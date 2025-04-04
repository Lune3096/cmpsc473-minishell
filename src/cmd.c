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

	// If dir is null, does nothing. If home directory variable exists, go there
	if (dir == NULL) {
		return 1;
	}

	char* new_dir = get_word(dir); // Directory to cd to in string form
	char* cur_path;

	// If new_dir is an absolute path
	if (new_dir[0] == '/') {
		chdir(new_dir);
		return 1;
	}

	cur_path = getcwd(NULL, MAX_DIR_LENGTH); // NULL param dynamically allocates space in heap for current path string

	// Concatonates new_dir to current directory
	strcat(cur_path, "/");
	strcat(cur_path, new_dir);

	// Changes the current directory
	if (chdir(cur_path) == -1) {
		return 0;
	}
	
	// Frees the dynamically allocated 
	free(cur_path);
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
* Takes a simple comand and handles any redirection necessary
*/
static void redirect_file(simple_command_t *s) {

	// If there is an input redirection
	if (s->in != NULL) {
		int input_fd = open(get_word(s->in), O_RDONLY);

		dup2(input_fd, STDIN_FILENO);
		close(input_fd);
	}

	int fd_output = -1; // Default fd_output value if there is no output redirection
	int fd_error = -1; // Default fd_error value if there is no error redirection

	char* file_output = NULL; // File for output to be outputted to
	char* file_error = NULL; // File for error to be outputted to

	int flags = O_WRONLY | O_CREAT;

	// If there is an output redirection
	if (s->out != NULL) {
		file_output = get_word(s->out);
	}

	// If there is an error redirection
	if (s->err != NULL) {
		file_error = get_word(s->err);
	}

	// If out append or err append flags are marked as 1, set to append
	if (s->io_flags & (IO_OUT_APPEND | IO_ERR_APPEND)) {
		flags |= O_APPEND;

	// Else set to truncate
	} else {
		flags |= O_TRUNC;
	}

	// If there is an output redirection
	if (s->out != NULL) {
		fd_output = open(file_output, flags, 0644);
		dup2(fd_output, STDOUT_FILENO);
	}

	// If there is an error redirection
	if (s->err != NULL) {
		// If output and error are redirecting to the same file
		if ((file_output != NULL) && (strcmp(file_output, file_error) == 0)) {
			fd_error = fd_output;

		// Else error is redirecting to a different file
		} else {
			fd_error = open(file_error, flags, 0644);
		}
		
		dup2(fd_error, STDERR_FILENO);
	}

	// Closes the old file descriptors after duplicating
	// If output fd exists and its not the same as error, it needs to be closed individually
	if ((fd_output != -1) && (fd_output != fd_error)) {
		close(fd_output);
	}

	// Closes the error fd
	if (fd_error != -1) {
		close(fd_error);
	}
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

	// If command is to exit shell
	if ((strcmp(command, "exit") == 0) || (strcmp(command, "quit") == 0)) {
		free(command);
		
		return shell_exit();
	}

	// If command is cd
	if (strcmp(command, "cd") == 0) {
		// Saves old file descriptors
		int old_stdout = dup(STDOUT_FILENO);
		int old_stderr = dup(STDERR_FILENO);

		int ret; // Return value from shell_cd
		free(command);
		redirect_file(s); // Handles any redirection in command

		if (shell_cd(s->params) == 1) {
			ret = 0;

		} else {
			ret = -1;
		}

		// Sets file descriptors back to original
		dup2(old_stdout, STDOUT_FILENO);
		dup2(old_stderr, STDERR_FILENO);

		return ret;
	}

	/* TODO: If variable assignment, execute the assignment and return
	 * the exit status.
	 */

	// If there exists an equality in command, is a environment variable assignment
	if (strchr(command, '=')) {
		return (setenv((s->verb->string), (s->verb->next_part->next_part->string), 1));
	}

	/* TODO: If external command:
	 *   1. Fork new process
	 *     2c. Perform redirections in child
	 *     3c. Load executable in child
	 *   2. Wait for child
	 *   3. Return exit status
	 */

	 pid_t pid = fork();

	 // Child process
	 if (pid == 0) {
		int size;
		redirect_file(s); // Handles any redirection in command

		// Replaces the child process
		execvp(command, get_argv(s, &size));

		// Should only reach if execvp fails
		printf("Execution failed for '%s'\n", command);
		exit(1);

	// Parent process
	 } else {
		int status;

		// Wait for child process to finish
		waitpid(pid, &status, 0);

		free(command);

		// If child process was sucessful, return 1
		if (WIFEXITED(status) && WEXITSTATUS(status)) {
			return 1;

		// Else return 0
		} else {
			return 0;
		}
	 }
}

/**
 * Process two commands in parallel, by creating two children.
 */
static bool run_in_parallel(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Execute cmd1 and cmd2 simultaneously. */

	int ret1; // Return value of command 1
	int ret2; // Return value of command 2
	int status; // Status of child
	pid_t child1 = fork();

	// First Command
	if (child1 == 0) {
		ret1 = parse_command(cmd1, level, father);

		// Exit 0 if command executed correctly
		if (ret1 != 0) {
			exit(0);

		// Exit 1 if error occured
		} else {
			exit(1);
		}

	} else {
		pid_t child2 = fork();

		// Second Command
		if (child2 == 0) {
			ret2 = parse_command(cmd2, level, father);

			// Exit 0 if command executed properly
			if (ret2 != 0) {
				exit(0);

			// Exit 1 if error occured
			} else {
				exit(1);
			}

		// Parent
		} else {
			// Wait for both child processes to finish execution
			waitpid(child1, &status, 0);
			waitpid(child2, &status, 0);

			// If child did not terminate normally or exitstatus is not 0 which indicates error occured, return false
			if ((WIFEXITED(status) == 0) || (WEXITSTATUS(status) != 0)) {
				return false;
			}
		}
	}
	// Return true if no errors occured
	return true; /* TODO: Replace with actual exit status. */
}

/**
 * Run commands by creating an anonymous pipe (cmd1 | cmd2).
 */
static bool run_on_pipe(command_t *cmd1, command_t *cmd2, int level,
		command_t *father)
{
	/* TODO: Redirect the output of cmd1 to the input of cmd2. */

	int pipefd[2]; // Pipe file descriptors
	int ret1; // Return value used in child1
	int ret2; // Return value used in child2
	int status; // Status of children

	pipe(pipefd); // Creates the pipe using the fd

	pid_t child1 = fork();

	// Child process 1, write end of pipe
	if (child1 == 0) {
		// Close read end of pipe per standard
		close(pipefd[0]);

		// Copies the write end of pipe and then closes pipe
		dup2(pipefd[1], STDOUT_FILENO);
		close(pipefd[1]);

		ret1 = parse_command(cmd1, level, father);

		// Exit 0 if command executed properly
		if (ret1 != 0) {
			exit(0);

		// Exit 1 if error occured
		} else {
			exit(1);
		}

	} else {
		pid_t child2 = fork();

		// Child process 2, read end of pipe
		if (child2 == 0) {
			// Close write end of pipe per standard
			close(pipefd[1]);

			// Copies the read end of pipe and then closes pipe
			dup2(pipefd[0], STDIN_FILENO);
			close(pipefd[0]);

			ret2 = parse_command(cmd2, level, father);

			// Exit 0 if command executed properly
			if (ret2 != 0) {
				exit(0);

			// Exit 1 if error occureds
			} else {
				exit(1);
			}
			
		} else {
			// Closes both file descriptors in parent
			close(pipefd[0]);
			close(pipefd[1]);

			waitpid(child1, &status, 0);
			waitpid(child2, &status, 0);

			// If child did not terminate normally or exitstatus is not 0 which indicates error occured, return false
			if ((WIFEXITED(status) == 0) || (WEXITSTATUS(status) != 0)) {
				return false;
			}
		}
	}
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

		parse_command(c->cmd1, level, c);
		parse_command(c->cmd2, level, c);

		break;

	case OP_PARALLEL:
		/* TODO: Execute the commands simultaneously. */

		if (run_in_parallel(c->cmd1, c->cmd2, level, c) == true) {
			return 1;

		} else {
			return 0;
		}

		break;

	case OP_CONDITIONAL_NZERO:
		/* TODO: Execute the second command only if the first one
		 * returns non zero.
		 */

		 if (parse_command(c->cmd1, level, c) != 0) {
			return parse_command(c->cmd2, level + 1, c);
		 }

		break;

	case OP_CONDITIONAL_ZERO:
		/* TODO: Execute the second command only if the first one
		 * returns zero.
		 */

		 if (parse_command(c->cmd1, level, c) == 0) {
			return parse_command(c->cmd2, level + 1, c);
		 }

		break;

	case OP_PIPE:
		/* TODO: Redirect the output of the first command to the
		 * input of the second.
		 */

		if (run_on_pipe(c->cmd1, c->cmd2, level, c) == true) {
			return 1;

		} else {
			return 0;
		}

		break;

	default:
		return SHELL_EXIT;
	}

	return 0; /* TODO: Replace with actual exit code of command. */
}
