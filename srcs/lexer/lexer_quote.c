/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   lexer_quote.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/28 19:24:08 by chan              #+#    #+#             */
/*   Updated: 2026/07/31 16:44:23 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

int	is_quote(char c)
{
	return (c == '\'' || c == '"');
}

void	handle_single_quote(char *line, int *i,
			t_quote_data *data)
{
	(*i)++;
	while (line[*i] && line[*i] != '\'')
	{
		data->word[*data->j] = line[*i];
		data->quote_map[*data->j] = 'S';
		(*data->j)++;
		(*i)++;
	}
	if (line[*i] == '\'')
		(*i)++;
}

void	handle_double_quote(char *line, int *i,
			t_quote_data *data)
{
	(*i)++;
	while (line[*i] && line[*i] != '"')
	{
		data->word[*data->j] = line[*i];
		data->quote_map[*data->j] = 'D';
		(*data->j)++;
		(*i)++;
	}
	if (line[*i] == '"')
		(*i)++;
}
