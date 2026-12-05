#include "parse_args.h"
#include "libft.h"
#include <stdlib.h>
#include <assert.h>
#include <unistd.h>

const flags L_LLO = 1 << 0; /* long listing option -l */
const flags L_REC = 1 << 2; /* recursive option -R */
const flags L_ALL = 1 << 3; /* all option -a */
const flags L_REV = 1 << 4; /* reverse option -r */
const flags L_TMS = 1 << 5; /* time sort option -a */
const flags L_ALMOST = 1 << 6; /* almost-all option -A */
const flags L_DIR = 1 << 7; /* directory option -d */
const flags L_NOUSER = 1 << 8; /* no owner option -g */
const flags L_NOGROUP = 1 << 9; /* no group option -o */
const flags L_SIZE = 1 << 10; /* size sort option -S */
const flags L_ATIME = 1 << 11; /* access time option -u */
const flags L_NOSORT = 1 << 12; /* unsorted option -f */



bool parse_short_option(environment_t *env, char *option_str)
{
	assert(option_str != NULL);

	for (int i = 0; option_str[i] != '\0'; i++)
	{
		switch (option_str[i])
		{
		case 'l':
			SET_FLAG(env->flags, L_LLO);
			break;
		case 'R':
			SET_FLAG(env->flags, L_REC);
			break;
		case 'a':
			SET_FLAG(env->flags, L_ALL);
			break;
		case 'r':
			SET_FLAG(env->flags, L_REV);
			break;
		case 't':
			SET_FLAG(env->flags, L_TMS);
			break;
		case 'A':
			SET_FLAG(env->flags, L_ALMOST);
			break;
		case 'd':
			SET_FLAG(env->flags, L_DIR);
			break;
		case 'g':
			SET_FLAG(env->flags, L_LLO);
			SET_FLAG(env->flags, L_NOUSER);
			break;
		case 'o':
			SET_FLAG(env->flags, L_LLO);
			SET_FLAG(env->flags, L_NOGROUP);
			break;
		case 'S':
			SET_FLAG(env->flags, L_SIZE);
			break;
		case 'u':
			SET_FLAG(env->flags, L_ATIME);
			break;
		case 'f':
			SET_FLAG(env->flags, L_ALL);
			SET_FLAG(env->flags, L_NOSORT);
			break;
		case '1':
			break;
		default:
			ft_putstr_fd("ft_ls: invalid option -- '", STDERR_FILENO);
			ft_putchar_fd(option_str[i], STDERR_FILENO);
			ft_putendl_fd("'", STDERR_FILENO);
			return false;
		}
	}
	return true;
}

bool parse_args(environment_t *env, int ac, char **av)
{
	int target_count = 0;
	bool stop_options = false;

	env->root_entries_list.full_path_option = true;

	for (int i = 1; i < ac; i++)
	{
		if (!stop_options && av[i][0] == '-' && av[i][1] == '-')
		{
			if (av[i][2] == '\0')
				stop_options = true;
			else if (ft_strcmp(&av[i][2], "recursive") == 0)
				SET_FLAG(env->flags, L_REC);
			else
			{
				ft_putstr_fd("ft_ls: unrecognized option '", STDERR_FILENO);
				ft_putstr_fd(av[i], STDERR_FILENO);
				ft_putendl_fd("'", STDERR_FILENO);
				return false;
			}
		}
		else if (!stop_options && av[i][0] == '-' && av[i][1] != '\0')
		{
			if (!parse_short_option(env, &av[i][1]))
				return false;
		}
		else
		{
			if (!entry_list_push_from_weak_path(&env->root_entries_list, av[i]))
				env->exit_code = 2;
			target_count++;
		}
	}

	if (target_count == 0)
		entry_list_push_from_weak_path(&env->root_entries_list, ".");

	env->multiple_files = (target_count > 1);

	if (IS_FLAG_SET(env->flags, L_NOSORT))
		env->comparison_function = NULL;
	else if (IS_FLAG_SET(env->flags, L_SIZE))
		env->comparison_function = IS_FLAG_SET(env->flags, L_REV)
			? compare_by_size_reverse : compare_by_size;
	else if (IS_FLAG_SET(env->flags, L_ATIME)
		&& (IS_FLAG_SET(env->flags, L_TMS) || !IS_FLAG_SET(env->flags, L_LLO)))
		env->comparison_function = IS_FLAG_SET(env->flags, L_REV)
			? compare_by_atime_reverse : compare_by_atime;
	else if ( IS_FLAG_SET(env->flags, L_TMS) && IS_FLAG_SET(env->flags, L_REV))
		env->comparison_function = compare_by_time_reverse;
	else if ( IS_FLAG_SET(env->flags, L_TMS) )
		env->comparison_function = compare_by_time_more_precise;
	else if ( IS_FLAG_SET(env->flags, L_REV) )
		env->comparison_function = compare_by_name_reverse;
	else
		env->comparison_function = compare_by_name;

	env->first_line = true;

	return true;
}

