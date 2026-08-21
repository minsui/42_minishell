/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser_command.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/29 19:56:13 by chan              #+#    #+#             */
/*   Updated: 2026/08/20 12:47:19 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static void	update_redirection(char **target, char *value)
{
	free(*target);
	*target = ft_strdup(value);
}

static void	set_redirection(t_cmd *cmd, t_token *token)
{
	if (token->type == REDIR_IN)
	{
		update_redirection(&cmd->infile, token->next->value);
		cmd->heredoc = 0;
	}
	else if (token->type == REDIR_OUT)
	{
		update_redirection(&cmd->outfile, token->next->value);
		cmd->append = 0;
	}
	else if (token->type == APPEND)
	{
		update_redirection(&cmd->outfile, token->next->value);
		cmd->append = 1;
	}
	else if (token->type == HEREDOC)
	{
		update_redirection(&cmd->infile, token->next->value);
		cmd->heredoc = 1;
	}
}

char	**fill_argv(t_token *tokens)
{
	char	**argv;
	int		i;

	argv = malloc(sizeof(char *) * (count_args(tokens) + 1));
	if (!argv)
		return (NULL);
	i = 0;
	while (tokens && tokens->type != PIPE)
	{
		if (tokens->type == WORD)
			argv[i++] = ft_strdup(tokens->value);
		else if (is_redirection(tokens->type))
			tokens = tokens->next;
		tokens = tokens->next;
	}
	argv[i] = NULL;
	return (argv);
}

void	parse_redirection(t_cmd *cmd, t_token *tokens)
{
	while (tokens && tokens->type != PIPE)
	{
		if (is_redirection(tokens->type))
			set_redirection(cmd, tokens);
		tokens = tokens->next;
	}
}

t_cmd	*create_cmd(t_token *tokens)
{
	t_cmd	*cmd;

	cmd = malloc(sizeof(t_cmd));
	if (!cmd)
		return (NULL);
	cmd->argv = fill_argv(tokens);
	cmd->infile = NULL;
	cmd->outfile = NULL;
	cmd->append = 0;
	cmd->heredoc = 0;
	cmd->heredoc_fd = -1;
	cmd->next = NULL;
	parse_redirection(cmd, tokens);
	return (cmd);
}
