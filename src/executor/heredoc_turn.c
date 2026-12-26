/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heredoc_turn.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/27 03:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2026/12/27 03:00:00 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

/*
** Stages of a pipeline run at once but share one terminal. The left stage
** holds the write end of a pipe until it has read its here-documents, and
** a right stage that reads some waits for the end of that pipe.
*/
void	open_heredoc_turn(t_ast_node *right, int turn[2])
{
	if (has_heredoc(right) && pipe(turn) == 0)
		return ;
	turn[0] = -1;
	turn[1] = -1;
}

void	close_heredoc_turn(int turn[2])
{
	if (turn[0] >= 0)
		close(turn[0]);
	if (turn[1] >= 0)
		close(turn[1]);
}

/*
** An enclosing turn can be dropped here. The right stage still holds it,
** and gives it up only after this stage has finished reading.
*/
void	hold_heredoc_turn(int turn[2], t_minishell *shell)
{
	if (turn[1] < 0)
		return ;
	release_heredoc_turn(shell);
	close(turn[0]);
	shell->heredoc_turn = turn[1];
}

void	wait_heredoc_turn(int turn[2])
{
	char	byte;

	if (turn[0] < 0)
		return ;
	close(turn[1]);
	read(turn[0], &byte, 1);
	close(turn[0]);
}

void	release_heredoc_turn(t_minishell *shell)
{
	if (shell->heredoc_turn < 0)
		return ;
	close(shell->heredoc_turn);
	shell->heredoc_turn = -1;
}
