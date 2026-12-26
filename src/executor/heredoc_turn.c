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
** holds the write end of a pipe until it has read all its here-documents, and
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
	release_heredoc_turn(shell, NULL);
	close(turn[0]);
	shell->heredoc_turn = turn[1];
}

/*
** Only this stage empties the output pipe of the left stage. Once that
** pipe is full the left stage is stuck, so waiting longer would hang.
*/
void	wait_heredoc_turn(int turn[2], int output)
{
	fd_set			fds;
	struct timeval	timeout;

	if (turn[0] < 0)
		return ;
	close(turn[1]);
	while (1)
	{
		FD_ZERO(&fds);
		FD_SET(turn[0], &fds);
		timeout.tv_sec = 0;
		timeout.tv_usec = 10000;
		if (select(turn[0] + 1, &fds, NULL, NULL, &timeout) > 0)
			break ;
		FD_ZERO(&fds);
		FD_SET(output, &fds);
		timeout.tv_sec = 0;
		timeout.tv_usec = 0;
		if (select(output + 1, NULL, &fds, NULL, &timeout) == 0)
			break ;
	}
	close(turn[0]);
}

/*
** Keeps the turn while the next node, or one that runs after it, still
** has here-documents to read.
*/
void	release_heredoc_turn(t_minishell *shell, t_ast_node *next)
{
	if (shell->heredoc_turn < 0 || shell->heredoc_later || has_heredoc(next))
		return ;
	close(shell->heredoc_turn);
	shell->heredoc_turn = -1;
}
