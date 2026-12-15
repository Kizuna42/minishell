/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   lexer_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/15 04:00:38 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static char	*handle_dollar_quote_lexer(char *input, int *i)
{
	char	quote_char;
	int		start;
	int		end;

	quote_char = input[*i + 1];
	start = *i + 2;
	end = start;
	while (input[end] && input[end] != quote_char)
		end++;
	if (input[end] == quote_char)
	{
		*i = end + 1;
		return (ft_substr(input, start, end - start));
	}
	else
	{
		(*i)++;
		return (ft_substr(input, *i - 1, 1));
	}
}

static char	*extract_continuous_word(char *input, int *i)
{
	char	*result;
	char	*temp;
	char	*part;

	result = ft_strdup("");
	while (result && input[*i] && !is_whitespace(input[*i])
		&& !is_operator(input[*i]))
	{
		if (input[*i] == '$' && is_quote(input[*i + 1]))
			part = handle_dollar_quote_lexer(input, i);
		else if (is_quote(input[*i]))
			part = extract_quoted_string(input, i);
		else
			part = extract_word(input, i);
		if (!part)
		{
			free(result);
			return (NULL);
		}
		temp = ft_strjoin(result, part);
		free(result);
		free(part);
		result = temp;
	}
	return (result);
}

static int	store_token(t_token **tokens, t_token_type type, char *value)
{
	t_token	*token;

	token = create_token(type, value);
	if (!token)
	{
		free(value);
		return (1);
	}
	add_token(tokens, token);
	return (0);
}

int	process_token(char *input, int *i, t_token **tokens)
{
	char			*value;
	t_token_type	type;
	int				advance;

	type = TOKEN_WORD;
	if (is_operator(input[*i]))
	{
		type = get_operator_type(input + *i, &advance);
		value = ft_substr(input, *i, advance);
		*i += advance;
	}
	else
		value = extract_continuous_word(input, i);
	if (*i == UNCLOSED_QUOTE)
		return (2);
	if (!value)
		return (1);
	return (store_token(tokens, type, value));
}

char	*extract_word(char *str, int *i)
{
	int	start;

	start = *i;
	while (str[*i] && !is_whitespace(str[*i]) && !is_operator(str[*i])
		&& !is_quote(str[*i]))
		(*i)++;
	return (ft_substr(str, start, *i - start));
}
