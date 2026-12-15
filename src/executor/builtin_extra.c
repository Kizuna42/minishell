/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   builtin_extra.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/11 18:40:47 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"
#include <limits.h>

int	builtin_unset(char **args, t_minishell *shell)
{
	int	i;
	int	exit_status;
	int	current_status;

	if (!args[1])
		return (0);
	i = 1;
	exit_status = 0;
	while (args[i])
	{
		current_status = process_unset_arg(args[i], shell);
		if (current_status > exit_status)
			exit_status = current_status;
		i++;
	}
	return (exit_status);
}

static int	parse_exit_status(char *str, int *code)
{
	unsigned long	value;
	unsigned long	limit;
	int				negative;

	while (is_whitespace(*str))
		str++;
	negative = (*str == '-');
	if (negative || *str == '+')
		str++;
	if (!ft_isdigit(*str))
		return (0);
	value = 0;
	limit = (unsigned long)LONG_MAX + negative;
	while (ft_isdigit(*str))
	{
		if (value > (limit - (*str - '0')) / 10)
			return (0);
		value = value * 10 + (*str++ - '0');
	}
	while (is_whitespace(*str))
		str++;
	*code = (unsigned char)value;
	if (negative)
		*code = (unsigned char)(-*code);
	return (*str == '\0');
}

static void	print_exit_error(char *arg)
{
	ft_putstr_fd("minishell: exit: ", STDERR_FILENO);
	ft_putstr_fd(arg, STDERR_FILENO);
	ft_putstr_fd(": numeric argument required\n", STDERR_FILENO);
}

int	builtin_exit(char **args, t_minishell *shell)
{
	int	exit_code;

	if (isatty(STDIN_FILENO))
		ft_putstr_fd("exit\n", STDERR_FILENO);
	if (!args[1])
	{
		cleanup_minishell(shell);
		exit(shell->last_exit_status);
	}
	if (!parse_exit_status(args[1], &exit_code))
	{
		print_exit_error(args[1]);
		cleanup_minishell(shell);
		exit(2);
	}
	if (args[2])
	{
		ft_putstr_fd("minishell: exit: too many arguments\n", STDERR_FILENO);
		return (1);
	}
	cleanup_minishell(shell);
	exit(exit_code);
}

int	builtin_export(char **args, t_minishell *shell)
{
	int	i;
	int	exit_status;
	int	current_status;

	if (!args[1])
		return (print_export_env(shell));
	i = 1;
	exit_status = 0;
	while (args[i])
	{
		current_status = process_export_arg(args[i], shell);
		if (current_status > exit_status)
			exit_status = current_status;
		i++;
	}
	return (exit_status);
}
