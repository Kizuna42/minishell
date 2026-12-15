/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser_redirect.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/01 04:07:57 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static t_node_type	get_redirect_node_type(t_token_type token_type)
{
	if (token_type == TOKEN_REDIRECT_IN)
		return (NODE_REDIRECT_IN);
	else if (token_type == TOKEN_REDIRECT_OUT)
		return (NODE_REDIRECT_OUT);
	else if (token_type == TOKEN_REDIRECT_APPEND)
		return (NODE_REDIRECT_APPEND);
	else
		return (NODE_REDIRECT_HEREDOC);
}

t_ast_node	*create_redirect_node(t_token **tokens)
{
	t_ast_node		*redirect_node;
	t_token_type	redirect_type;

	redirect_type = (*tokens)->type;
	*tokens = (*tokens)->next;
	redirect_node = create_ast_node(get_redirect_node_type(redirect_type));
	if (!redirect_node)
		return (NULL);
	redirect_node->filename = ft_strdup((*tokens)->value);
	if (!redirect_node->filename)
	{
		free(redirect_node);
		return (NULL);
	}
	*tokens = (*tokens)->next;
	return (redirect_node);
}
