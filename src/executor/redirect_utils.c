/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   redirect_utils.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/15 17:24:01 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static int	execute_single_redirect(t_ast_node *node, t_minishell *shell)
{
	char	*args[2];
	char	**files;
	int		result;

	args[0] = node->filename;
	args[1] = NULL;
	files = expand_args(args, shell);
	if (!files)
		return (1);
	if (!files[0] || files[1])
	{
		print_error(node->filename, "ambiguous redirect");
		result = 1;
	}
	else if (node->type == NODE_REDIRECT_IN)
		result = handle_input_redirect(files[0]);
	else
		result = handle_output_redirect(files[0],
				node->type == NODE_REDIRECT_APPEND);
	free_args(files);
	return (result);
}

/*
** The parser wraps earlier redirects in later ones. Walk from the
** innermost node out so the first failed open stops all later opens.
*/
int	execute_redirect_list(t_ast_node **redirects, int count, t_minishell *shell)
{
	int	result;
	int	heredoc_fd;
	int	last;

	heredoc_fd = -1;
	last = find_last_heredoc_index(redirects, count);
	result = prepare_heredocs(redirects, count, shell, &heredoc_fd);
	release_heredoc_turn(shell, redirects[count - 1]->left);
	while (result == 0 && count > 0)
	{
		count--;
		if (count == last)
			result = (dup2(heredoc_fd, STDIN_FILENO) < 0);
		else if (redirects[count]->type != NODE_REDIRECT_HEREDOC)
			result = execute_single_redirect(redirects[count], shell);
	}
	if (heredoc_fd >= 0)
		close(heredoc_fd);
	return (result);
}

t_ast_node	**collect_redirections(t_ast_node **node, int *count)
{
	t_ast_node	**redirects;
	t_ast_node	*current;
	int			i;

	current = *node;
	*count = 0;
	while (is_redirect_node(current))
	{
		(*count)++;
		current = current->left;
	}
	redirects = malloc(sizeof(*redirects) * *count);
	if (!redirects)
		return (NULL);
	i = 0;
	while (i < *count)
	{
		redirects[i++] = *node;
		*node = (*node)->left;
	}
	return (redirects);
}
