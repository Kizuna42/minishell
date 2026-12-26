# **************************************************************************** #
#                                                                              #
#                                                         :::      ::::::::    #
#    Makefile                                           :+:      :+:    :+:    #
#                                                     +:+ +:+         +:+      #
#    By: kizuna <kizuna@student.42.fr>              +#+  +:+       +#+         #
#                                                 +#+#+#+#+#+   +#+            #
#    Created: 2025/01/25 20:00:00 by kizuna            #+#    #+#              #
#    Updated: 2025/06/15 18:59:55 by kizuna           ###   ########.fr        #
#                                                                              #
# **************************************************************************** #

NAME = minishell
BONUS_NAME = minishell_bonus

CC = cc
CFLAGS = -Wall -Wextra -Werror -I./includes -I./libft
BONUS_CFLAGS = -Wall -Wextra -Werror -I./includes -I./libft -DBONUS
LDFLAGS = -lreadline

# macOS: readline is keg-only under Homebrew, so add its include/lib paths.
# On Linux (42 evaluation) uname is not Darwin and this block is skipped,
# leaving the original flags untouched.
UNAME_S = $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
	READLINE_DIR = $(shell brew --prefix readline 2>/dev/null)
	ifneq ($(READLINE_DIR),)
		CFLAGS += -I$(READLINE_DIR)/include
		BONUS_CFLAGS += -I$(READLINE_DIR)/include
		LDFLAGS += -L$(READLINE_DIR)/lib
	endif
endif

# Directories
SRCDIR = src
INCDIR = includes
OBJDIR = obj
BONUS_OBJDIR = obj_bonus
LIBFTDIR = libft

# Source files
SRCS = $(SRCDIR)/main.c \
		$(SRCDIR)/main_utils.c \
		$(SRCDIR)/lexer/lexer.c \
		$(SRCDIR)/lexer/lexer_utils.c \
		$(SRCDIR)/lexer/lexer_quote.c \
		$(SRCDIR)/lexer/tokenizer.c \
		$(SRCDIR)/parser/parser.c \
		$(SRCDIR)/parser/parser_utils.c \
		$(SRCDIR)/parser/parser_syntax.c \
		$(SRCDIR)/parser/parser_syntax_utils.c \
		$(SRCDIR)/parser/parser_token_utils.c \
		$(SRCDIR)/parser/parser_logical.c \
		$(SRCDIR)/parser/parser_redirect.c \
		$(SRCDIR)/parser/parser_redirect_mixed.c \
		$(SRCDIR)/parser/parser_mixed_utils.c \
		$(SRCDIR)/executor/executor.c \
		$(SRCDIR)/executor/executor_logical.c \
		$(SRCDIR)/executor/executor_external.c \
		$(SRCDIR)/executor/builtin.c \
		$(SRCDIR)/executor/builtin_commands.c \
		$(SRCDIR)/executor/builtin_extra.c \
		$(SRCDIR)/executor/redirections.c \
		$(SRCDIR)/executor/redirect_utils.c \
		$(SRCDIR)/executor/redirect_utils2.c \
		$(SRCDIR)/executor/heredoc_utils.c \
		$(SRCDIR)/executor/heredoc_multi.c \
		$(SRCDIR)/executor/heredoc_process.c \
		$(SRCDIR)/executor/heredoc_input.c \
		$(SRCDIR)/executor/heredoc_multi_utils.c \
		$(SRCDIR)/executor/heredoc_turn.c \
		$(SRCDIR)/executor/pipes.c \
		$(SRCDIR)/executor/subshell.c \
		$(SRCDIR)/utils/utils.c \
		$(SRCDIR)/utils/env_utils.c \
		$(SRCDIR)/utils/env_array.c \
		$(SRCDIR)/utils/signal_utils.c \
		$(SRCDIR)/utils/signal_child.c \
		$(SRCDIR)/utils/input_utils.c \
		$(SRCDIR)/utils/cleanup.c \
		$(SRCDIR)/utils/expand.c \
		$(SRCDIR)/utils/expand_vars.c \
		$(SRCDIR)/utils/expand_utils.c \
		$(SRCDIR)/utils/expand_helpers.c \
		$(SRCDIR)/utils/expand_split.c \
		$(SRCDIR)/utils/expand_backslash.c \
		$(SRCDIR)/utils/expand_tilde.c \
		$(SRCDIR)/utils/expand_dollar_quote.c \
		$(SRCDIR)/utils/echo_utils.c \
		$(SRCDIR)/utils/path_utils.c \
		$(SRCDIR)/utils/args_utils.c \
		$(SRCDIR)/utils/export_utils.c \
		$(SRCDIR)/utils/export_sort.c \
		$(SRCDIR)/utils/unset_utils.c \
		$(SRCDIR)/utils/error_utils.c \
		$(SRCDIR)/utils/wildcard.c \
		$(SRCDIR)/utils/wildcard_expand.c \
		$(SRCDIR)/utils/wildcard_utils.c \
		$(SRCDIR)/utils/wildcard_sort.c \
		$(SRCDIR)/utils/env_utils2.c \
		$(SRCDIR)/parser/parser_command.c

# Bonus source files
BONUS_SRCS = $(SRCS) \
			$(SRCDIR)/bonus/wildcards.c

# Object files
OBJS = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)
BONUS_OBJS = $(BONUS_SRCS:$(SRCDIR)/%.c=$(BONUS_OBJDIR)/%.o)

# Libraries
LIBFT = $(LIBFTDIR)/libft.a

# Colors
GREEN = \033[0;32m
RED = \033[0;31m
RESET = \033[0m

all: $(NAME)

$(NAME): $(LIBFT) $(OBJS)
	@echo "$(GREEN)Linking $(NAME)...$(RESET)"
	@$(CC) $(CFLAGS) $(OBJS) $(LIBFT) $(LDFLAGS) -o $(NAME)
	@echo "$(GREEN)$(NAME) created successfully!$(RESET)"

$(LIBFT):
	@echo "$(GREEN)Building libft...$(RESET)"
	@$(MAKE) -C $(LIBFTDIR)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

$(BONUS_OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	@echo "Compiling $< (bonus)..."
	@$(CC) $(BONUS_CFLAGS) -c $< -o $@

bonus: $(LIBFT) $(BONUS_OBJS)
	@echo "$(GREEN)Linking $(BONUS_NAME)...$(RESET)"
	@$(CC) $(BONUS_CFLAGS) $(BONUS_OBJS) $(LIBFT) $(LDFLAGS) -o $(BONUS_NAME)
	@echo "$(GREEN)$(BONUS_NAME) created successfully!$(RESET)"

clean:
	@echo "$(RED)Cleaning object files...$(RESET)"
	@rm -rf $(OBJDIR)
	@rm -rf $(BONUS_OBJDIR)
	@$(MAKE) -C $(LIBFTDIR) clean

fclean: clean
	@echo "$(RED)Cleaning $(NAME) and $(BONUS_NAME)...$(RESET)"
	@rm -f $(NAME)
	@rm -f $(BONUS_NAME)
	@$(MAKE) -C $(LIBFTDIR) fclean

re: fclean all

test: all test-split
	@echo "$(GREEN)Running test suite...$(RESET)"
	@MINISHELL=./$(NAME) bash test.sh

# Rebuild ft_split with a malloc that can be told to fail.
test-split: $(LIBFT)
	@mkdir -p $(OBJDIR)
	@$(CC) $(CFLAGS) -Dmalloc=test_malloc -Dfree=test_free \
		-c $(LIBFTDIR)/src/ft_str/ft_split.c -o $(OBJDIR)/test_split.o
	@$(CC) $(CFLAGS) -Dmalloc=test_malloc -Dfree=test_free \
		-c $(LIBFTDIR)/src/ft_str/ft_substr.c -o $(OBJDIR)/test_substr.o
	@$(CC) $(CFLAGS) tests/ft_split_alloc.c $(OBJDIR)/test_split.o \
		$(OBJDIR)/test_substr.o $(LIBFT) -o $(OBJDIR)/test_split
	@$(OBJDIR)/test_split

test-pty: all
	@MINISHELL=./$(NAME) python3 tests/interactive.py

.PHONY: all clean fclean re bonus test test-split test-pty
