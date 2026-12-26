/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/17 18:37:42 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../includes/minishell.h"

void	init_minishell(t_minishell *shell, char **envp)
{
	char	*cwd;

	shell->env_list = init_env(envp);
	cwd = getcwd(NULL, 0);
	if (cwd && !get_env_value("PWD", shell))
		set_env_value("PWD", cwd, shell);
	free(cwd);
	shell->envp = env_to_array(shell);
	shell->last_exit_status = 0;
	shell->pid = getpid();
	shell->heredoc_turn = -1;
	shell->heredoc_later = 0;
	shell->stdin_backup = dup(STDIN_FILENO);
	if (shell->stdin_backup == -1)
		shell->stdin_backup = -1;
	shell->stdout_backup = dup(STDOUT_FILENO);
	if (shell->stdout_backup == -1)
		shell->stdout_backup = -1;
}

int	handle_input_loop(t_minishell *shell)
{
	char	*input;
	int		should_exit;

	while (1)
	{
		input = read_input_line();
		if (!input)
		{
			if (isatty(STDIN_FILENO))
				ft_putstr_fd("exit\n", STDERR_FILENO);
			break ;
		}
		if (*input == '\0')
		{
			free(input);
			continue ;
		}
		should_exit = handle_readline_input(shell, input);
		if (should_exit)
			break ;
	}
	return (shell->last_exit_status);
}

static void	execute_parsed_ast(t_ast_node *ast, t_minishell *shell)
{
	shell->last_exit_status = execute_ast(ast, shell);
	free_ast(ast);
}

static int	validate_and_parse(t_token *tokens, t_ast_node **ast)
{
	if (!validate_syntax(tokens))
		return (2);
	*ast = parse(tokens);
	if (!*ast)
		return (2);
	return (0);
}

void	process_input(char *input, t_minishell *shell)
{
	t_token		*tokens;
	t_ast_node	*ast;
	int			syntax_error;

	if (g_signal_status == 130)
	{
		shell->last_exit_status = 130;
		g_signal_status = 0;
	}
	if (!input || !*input)
		return ;
	if (isatty(STDIN_FILENO))
		add_history(input);
	syntax_error = tokenize(input, &tokens);
	if (!syntax_error && tokens)
		syntax_error = validate_and_parse(tokens, &ast);
	if (syntax_error)
		shell->last_exit_status = syntax_error;
	else if (tokens)
		execute_parsed_ast(ast, shell);
	free_tokens(tokens);
}
