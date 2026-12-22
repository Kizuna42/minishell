/* Fail each allocation of ft_split in turn: it must return NULL and leak nothing. */

#include <stdio.h>
#include <stdlib.h>

static int	g_fail_at;
static int	g_calls;
static int	g_live;

void	*test_malloc(size_t size)
{
	void	*ptr;

	if (g_calls++ == g_fail_at)
		return (NULL);
	ptr = malloc(size);
	if (ptr)
		g_live++;
	return (ptr);
}

void	test_free(void *ptr)
{
	if (ptr)
		g_live--;
	free(ptr);
}

/* ft_split.c and ft_substr.c are built with these replacing malloc and free. */
char	**ft_split(char const *s, char c);

int	main(void)
{
	char	**words;

	g_fail_at = 0;
	while (g_fail_at < 4)
	{
		g_calls = 0;
		g_live = 0;
		words = ft_split("aa:bb:cc", ':');
		if (words || g_live != 0)
		{
			printf("FAIL ft_split, allocation %d: result %p, %d blocks live\n",
				g_fail_at, (void *)words, g_live);
			return (1);
		}
		g_fail_at++;
	}
	printf("PASS ft_split returns NULL when any allocation fails\n");
	return (0);
}
