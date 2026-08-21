/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heredoc.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/07/21 14:43:37 by mkim2             #+#    #+#             */
/*   Updated: 2026/08/20 16:13:42 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"
#include <sys/wait.h>

static int	is_delimiter(char *line, char *delimiter)
{
	return (!ft_strncmp(line, delimiter, ft_strlen(delimiter) + 1)
		&& ft_strlen(line) == ft_strlen(delimiter));
}

static void	read_heredoc(int wfd, char *delimiter, t_shell *shell)
{
	char	*line;
	char	*expanded;

	while (1)
	{
		line = readline("> ");
		if (!line)
		{
			ft_putstr("minishell: warning: here-document "
				"delimited by end-of-file\n", 2);
			break ;
		}
		if (is_delimiter(line, delimiter))
		{
			free(line);
			break ;
		}
		expanded = expand_variable(line, NULL, shell);
		write(wfd, expanded, ft_strlen(expanded));
		write(wfd, "\n", 1);
		free(expanded);
		free(line);
	}
}

static void	heredoc_child(int *fd, char *delimiter, t_shell *shell)
{
	signal(SIGINT, SIG_DFL);
	close(fd[0]);
	read_heredoc(fd[1], delimiter, shell);
	close(fd[1]);
	exit(0);
}

int	fill_heredoc_pipe(char *delimiter, t_shell *shell)
{
	int		fd[2];
	pid_t	pid;
	int		status;

	if (pipe(fd) == -1)
		return (-1);
	pid = fork();
	if (pid == -1)
		return (-1);
	if (pid == 0)
		heredoc_child(fd, delimiter, shell);
	signal(SIGINT, SIG_IGN);
	close(fd[1]);
	waitpid(pid, &status, 0);
	setup_signals();
	if (WIFSIGNALED(status))
	{
		g_signal = SIGINT;
		write(1, "\n", 1);
		close(fd[0]);
		return (-1);
	}
	return (fd[0]);
}
