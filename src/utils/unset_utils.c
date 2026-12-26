/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   unset_utils.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/06/11 18:38:00 by kizuna            #+#    #+#             */
/*   Updated: 2025/06/11 19:18:41 by kizuna           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../includes/minishell.h"

static int	handle_unset_option_error(char *arg)
{
	put_error("minishell: unset: ", arg, ": invalid option\n"
		"unset: usage: unset [-fv] [name ...]\n");
	return (2);
}

static int	handle_unset_identifier_error(char *arg)
{
	put_error("minishell: unset: `", arg, "': not a valid identifier\n");
	return (1);
}

int	process_unset_arg(char *arg, t_minishell *shell)
{
	if (arg[0] == '-' && arg[1])
		return (handle_unset_option_error(arg));
	else if (!is_valid_identifier(arg))
		return (handle_unset_identifier_error(arg));
	else
	{
		unset_env_value(arg, shell);
		return (0);
	}
}
