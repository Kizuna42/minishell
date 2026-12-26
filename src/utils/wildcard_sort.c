/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   wildcard_sort.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 03:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2026/12/27 03:00:00 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static int	compare_names(char *a, char *b)
{
	return (ft_strncmp(a, b, ft_strlen(a) + 1));
}

static void	swap_strings(char **a, char **b)
{
	char	*temp;

	temp = *a;
	*a = *b;
	*b = temp;
}

static void	sift_down(char **matches, int root, int count)
{
	int	child;

	child = root * 2 + 1;
	while (child < count)
	{
		if (child + 1 < count
			&& compare_names(matches[child], matches[child + 1]) < 0)
			child++;
		if (compare_names(matches[root], matches[child]) >= 0)
			return ;
		swap_strings(&matches[root], &matches[child]);
		root = child;
		child = root * 2 + 1;
	}
}

/*
** Heap sort in byte order: O(n log n) in every case, without allocating.
*/
void	sort_matches(char **matches, int count)
{
	int	root;

	root = count / 2;
	while (root > 0)
	{
		root--;
		sift_down(matches, root, count);
	}
	while (count > 1)
	{
		count--;
		swap_strings(&matches[0], &matches[count]);
		sift_down(matches, 0, count);
	}
}
