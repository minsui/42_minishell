/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   expand.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/28 19:24:01 by chan              #+#    #+#             */
/*   Updated: 2026/08/20 13:15:52 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

void	expand_tokens(t_token *tokens, t_shell *shell)
{
	char		*new_value;
	t_token		*prev;

	prev = NULL;
	while (tokens)
	{
		if (tokens->type == WORD && (!prev || prev->type != HEREDOC))
		{
			new_value = expand_variable(tokens->value,
					tokens->quote_map, shell);
			free(tokens->value);
			tokens->value = new_value;
		}
		prev = tokens;
		tokens = tokens->next;
	}
}
