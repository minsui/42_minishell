/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   lexer_word.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/28 19:24:15 by chan              #+#    #+#             */
/*   Updated: 2026/07/31 16:46:44 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static void	copy_char(t_lexer *lx, char *word,
			char *quote_map, int *j)
{
	word[*j] = lx->line[lx->i];
	quote_map[*j] = 'N';
	(*j)++;
	lx->i++;
}

static void	handle_quote(t_lexer *lx, char *word,
			char *quote_map, int *j)
{
	t_quote_data	data;

	data.word = word;
	data.quote_map = quote_map;
	data.j = j;
	if (lx->line[lx->i] == '\'')
	{
		lx->quote = SINGLE_QUOTE;
		handle_single_quote(lx->line,
			&lx->i, &data);
	}
	else if (lx->line[lx->i] == '"')
	{
		lx->quote = DOUBLE_QUOTE;
		handle_double_quote(lx->line,
			&lx->i, &data);
	}
	else
		copy_char(lx, word, quote_map, j);
}

t_word	*extract_word(t_lexer *lx)
{
	t_word	*word;
	int		len;
	int		j;

	lx->quote = NO_QUOTE;
	len = word_len(lx->line, lx->i);
	word = malloc(sizeof(t_word));
	if (!word)
		return (NULL);
	word->value = malloc(len + 1);
	word->quote_map = malloc(len + 1);
	if (!word->value || !word->quote_map)
	{
		free(word->value);
		free(word->quote_map);
		free(word);
		return (NULL);
	}
	j = 0;
	while (lx->line[lx->i] && lx->line[lx->i] != ' '
		&& lx->line[lx->i] != '\t' && !is_operator(lx->line[lx->i]))
		handle_quote(lx, word->value, word->quote_map, &j);
	word->value[j] = '\0';
	word->quote_map[j] = '\0';
	return (word);
}
