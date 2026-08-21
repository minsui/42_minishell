/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   expand_variable.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: chan <chan@student.42.fr>                  +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/29 19:46:51 by chan              #+#    #+#             */
/*   Updated: 2026/08/20 16:13:30 by chan             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static char	*append_char(char *result, char c)
{
	char	str[2];
	char	*tmp;

	str[0] = c;
	str[1] = '\0';
	tmp = ft_strjoin(result, str);
	free(result);
	return (tmp);
}

static char	*append_env(char *result,
				char *name, t_shell *shell)
{
	char	*value;
	char	*tmp;

	value = get_env_value(name, shell);
	tmp = ft_strjoin(result, value);
	free(result);
	free(value);
	return (tmp);
}

static char	*get_var_name(char *str, int *i)
{
	int	start;

	if (str[*i] == '?')
	{
		(*i)++;
		return (ft_strdup("?"));
	}
	if (!str[*i]
		|| (!ft_isalnum(str[*i]) && str[*i] != '_'))
		return (NULL);
	start = *i;
	while (str[*i]
		&& (ft_isalnum(str[*i])
			|| str[*i] == '_'))
		(*i)++;
	return (ft_strndup(str + start, *i - start));
}

static char	*handle_dollar(char *result, char *str,
				int *i, t_shell *shell)
{
	char	*name;

	(*i)++;
	name = get_var_name(str, i);
	if (!name)
		return (append_char(result, '$'));
	result = append_env(result, name, shell);
	free(name);
	return (result);
}

char	*expand_variable(char *str, char *quote_map,
			t_shell *shell)
{
	char	*result;
	int		i;

	result = ft_strdup("");
	i = 0;
	while (str[i])
	{
		if (str[i] == '$' && (!quote_map || quote_map[i] != 'S'))
			result = handle_dollar(result, str, &i, shell);
		else
		{
			result = append_char(result, str[i]);
			i++;
		}
	}
	return (result);
}
