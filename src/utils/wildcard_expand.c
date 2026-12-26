/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   wildcard_expand.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/01 03:29:00 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static void	free_expansions(char ***expansions, int count)
{
	while (count > 0)
	{
		count--;
		free_args(expansions[count]);
	}
	free(expansions);
}

/*
** Expand each argument once. NULL marks an argument to keep as it is.
*/
static char	***expand_each_arg(char **args, int arg_count, int *total)
{
	char	***expansions;
	int		i;
	int		j;

	expansions = malloc(sizeof(char **) * (arg_count + 1));
	if (!expansions)
		return (NULL);
	*total = 0;
	i = 0;
	while (i < arg_count)
	{
		expansions[i] = expand_wildcard(args[i]);
		j = 0;
		while (expansions[i] && expansions[i][j])
			j++;
		if (!expansions[i])
			j = 1;
		*total += j;
		i++;
	}
	return (expansions);
}

static void	fill_wildcard_result(char **args, char ***expansions,
	int arg_count, char **result)
{
	int	i;
	int	j;

	i = 0;
	while (i < arg_count)
	{
		j = 0;
		while (expansions[i] && expansions[i][j])
			*result++ = ft_strdup(expansions[i][j++]);
		if (!expansions[i])
			*result++ = ft_strdup(args[i]);
		i++;
	}
	*result = NULL;
}

char	**expand_with_wildcards(char **args)
{
	char	***expansions;
	char	**result;
	int		arg_count;
	int		total;

	arg_count = 0;
	while (args[arg_count])
		arg_count++;
	expansions = expand_each_arg(args, arg_count, &total);
	if (!expansions)
		return (NULL);
	result = malloc(sizeof(char *) * (total + 1));
	if (result)
		fill_wildcard_result(args, expansions, arg_count, result);
	free_expansions(expansions, arg_count);
	return (result);
}
