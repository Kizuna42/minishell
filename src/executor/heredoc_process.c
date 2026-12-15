/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heredoc_process.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/15 04:56:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/15 19:14:08 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

int	prepare_heredocs(t_ast_node **redirects, int count,
	t_minishell *shell, int *final_fd)
{
	int	i;
	int	result;
	int	last_heredoc_index;

	last_heredoc_index = find_last_heredoc_index(redirects, count);
	i = count - 1;
	while (i >= 0)
	{
		if (redirects[i]->type == NODE_REDIRECT_HEREDOC)
		{
			if (i == last_heredoc_index)
				result = process_single_heredoc(redirects[i]->filename,
						shell, final_fd);
			else
				result = read_and_discard_heredoc(redirects[i]->filename,
						shell);
			if (result != 0)
				return (result);
		}
		i--;
	}
	return (0);
}
