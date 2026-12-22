/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   redirections.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/15 16:32:29 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

int	handle_input_redirect(char *filename)
{
	int	fd;

	fd = open(filename, O_RDONLY);
	if (fd == -1)
	{
		ft_putstr_fd("minishell: ", STDERR_FILENO);
		if (ft_strchr(filename, '*'))
		{
			ft_putstr_fd(filename, STDERR_FILENO);
			ft_putstr_fd(": No such file or directory\n", STDERR_FILENO);
		}
		else
			perror(filename);
		return (1);
	}
	dup2(fd, STDIN_FILENO);
	close(fd);
	return (0);
}

int	handle_output_redirect(char *filename, int append)
{
	int	fd;
	int	flags;

	flags = O_WRONLY | O_CREAT;
	if (append)
		flags |= O_APPEND;
	else
		flags |= O_TRUNC;
	fd = open(filename, flags, 0644);
	if (fd == -1)
	{
		ft_putstr_fd("minishell: ", STDERR_FILENO);
		perror(filename);
		return (1);
	}
	dup2(fd, STDOUT_FILENO);
	close(fd);
	return (0);
}

int	handle_heredoc(char *delimiter, t_minishell *shell)
{
	int		pipefd[2];

	if (pipe(pipefd) == -1)
	{
		perror("pipe");
		return (1);
	}
	read_heredoc_lines(pipefd, delimiter, shell);
	close(pipefd[1]);
	dup2(pipefd[0], STDIN_FILENO);
	close(pipefd[0]);
	return (0);
}

static int	execute_redirect_and_command(t_ast_node *node, t_minishell *shell)
{
	t_ast_node	**redirects;
	int			count;
	int			result;

	redirects = collect_redirections(&node, &count);
	if (!redirects)
		return (1);
	result = execute_redirect_list(redirects, count, shell);
	free(redirects);
	if (result != 0)
		return (result);
	return (execute_ast(node, shell));
}

int	execute_redirections(t_ast_node *node, t_minishell *shell)
{
	int	saved_stdin;
	int	saved_stdout;
	int	result;

	saved_stdin = dup(STDIN_FILENO);
	if (saved_stdin < 0)
		return (1);
	saved_stdout = dup(STDOUT_FILENO);
	if (saved_stdout < 0)
	{
		close(saved_stdin);
		return (1);
	}
	ioctl(saved_stdin, FIOCLEX);
	ioctl(saved_stdout, FIOCLEX);
	result = execute_redirect_and_command(node, shell);
	restore_fds(saved_stdin, saved_stdout);
	return (result);
}
