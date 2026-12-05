#include "print.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>

#include "libft.h"
#include "print_filename.h"

/*
static char *entry_normal_suffix_char(entry_t *entry, environment_t *env)
{
	if (S_ISDIR(entry->stats.st_mode))
		return "/";
	else if (S_ISLNK(entry->stats.st_mode))
	{
		if (IS_FLAG_SET(env->flags, L_LLO))
			return "";
		else
			return "@";
	}
	else if (entry->stats.st_mode & S_IXUSR)
		return "*";
	else if (S_ISSOCK(entry->stats.st_mode))
		return "=";
	else if (S_ISFIFO(entry->stats.st_mode))
		return "|";
	return "";
}
*/

void print_normal_format_line(entry_t *entry, environment_t *env)
{
	stream_cat_end_of_line(env->stream, entry->printable_filename);
	//stream_cat_end_of_line(env->stream, entry_normal_suffix_char(entry, env));
}

void set_permissions_str(char str[11], mode_t mode)
{
	if (S_ISDIR(mode))
		str[0] = 'd';
	else if (S_ISLNK(mode))
		str[0] = 'l';
	else if (S_ISCHR(mode))
		str[0] = 'c';
	else if (S_ISBLK(mode))
		str[0] = 'b';
	else if (S_ISFIFO(mode))
		str[0] = 'p';
	else if (S_ISSOCK(mode))
		str[0] = 's';
	else
		str[0] = '-';

	/* Owner permissions */
	str[1] = (mode & S_IRUSR) ? 'r' : '-';
	str[2] = (mode & S_IWUSR) ? 'w' : '-';
	str[3] = (mode & S_IXUSR) ? 'x' : '-';
	if (mode & S_ISUID)
		str[3] = (mode & S_IXUSR) ? 's' : 'S';
	/* Group permissions */
	str[4] = (mode & S_IRGRP) ? 'r' : '-';
	str[5] = (mode & S_IWGRP) ? 'w' : '-';
	str[6] = (mode & S_IXGRP) ? 'x' : '-';
	if (mode & S_ISGID)
		str[6] = (mode & S_IXGRP) ? 's' : 'S';
	/* Other permissions */
	str[7] = (mode & S_IROTH) ? 'r' : '-';
	str[8] = (mode & S_IWOTH) ? 'w' : '-';
	str[9] = (mode & S_IXOTH) ? 'x' : '-';
	if (mode & S_ISVTX)
		str[9] = (mode & S_IXOTH) ? 't' : 'T';

	str[10] = '\0';
}

typedef struct s_long_widths
{
	size_t	nlink;
	size_t	user;
	size_t	group;
	size_t	size;
	size_t	major;
	size_t	minor;
}	t_long_widths;

static size_t ulong_len(unsigned long n)
{
	size_t	len;

	len = 1;
	while (n >= 10)
	{
		n /= 10;
		len++;
	}
	return len;
}

static void stream_cat_padded_right(stream_out_t *stream, const char *str, size_t width)
{
	size_t	len;

	len = ft_strlen(str);
	while (len < width)
	{
		stream_add_char(stream, ' ');
		len++;
	}
	stream_cat(stream, (char *)str);
	stream_add_char(stream, ' ');
}

static void stream_cat_padded_left(stream_out_t *stream, const char *str, size_t width)
{
	size_t	len;

	len = ft_strlen(str);
	stream_cat(stream, (char *)str);
	while (len < width)
	{
		stream_add_char(stream, ' ');
		len++;
	}
	stream_add_char(stream, ' ');
}

static void print_nlinks(entry_t *entry, environment_t *env, size_t width)
{
	char *nlinks = ft_ulongtoa(entry->stats.st_nlink);

	if (nlinks == NULL)
	{
		stream_cat_padded_right(env->stream, "?", width);
		return;
	}

	stream_cat_padded_right(env->stream, nlinks, width);
	free(nlinks);
}

static void print_device_ids(entry_t *entry, environment_t *env, t_long_widths *w)
{
	char	*maj = ft_ulongtoa(major(entry->stats.st_rdev));
	char	*min = ft_ulongtoa(minor(entry->stats.st_rdev));
	size_t	maj_width = w->major;

	if (w->size > w->major + 2 + w->minor)
		maj_width = w->size - 2 - w->minor;
	if (maj != NULL)
	{
		size_t len = ft_strlen(maj);
		while (len < maj_width)
		{
			stream_add_char(env->stream, ' ');
			len++;
		}
		stream_cat(env->stream, maj);
		free(maj);
	}
	else
		stream_cat(env->stream, "?");
	stream_cat(env->stream, ", ");
	stream_cat_padded_right(env->stream, min ? min : "?", w->minor);
	free(min);
}

static void print_size(entry_t *entry, environment_t *env, t_long_widths *w)
{
	if (S_ISCHR(entry->stats.st_mode) || S_ISBLK(entry->stats.st_mode))
	{
		print_device_ids(entry, env, w);
		return;
	}

	char *size = ft_ulongtoa(entry->stats.st_size);

	if (size == NULL)
	{
		stream_cat_padded_right(env->stream, "?", w->size);
		return;
	}

	stream_cat_padded_right(env->stream, size, w->size);
	free(size);
}

//"Thu Dec  2 17:03:03 2021"

//"Dec  1  2020"
//"Dec 26 07:49"

#define SIX_MOUNTH_IN_SECONDS (6 * 30 * 24 * 60 * 60)
static void print_time(entry_t *entry, environment_t *env)
{
	time_t now = time(NULL);
	time_t file_time = IS_FLAG_SET(env->flags, L_ATIME)
		? entry->stats.st_atime : entry->stats.st_mtime;
	char *time_str = ctime(&file_time);

	stream_add_char(env->stream, time_str[4]);
	stream_add_char(env->stream, time_str[5]);
	stream_add_char(env->stream, time_str[6]);
	stream_add_char(env->stream, ' ');
	stream_add_char(env->stream, time_str[8]);
	stream_add_char(env->stream, time_str[9]);
	stream_add_char(env->stream, ' ');

	if (file_time > (now - SIX_MOUNTH_IN_SECONDS) && file_time < (now + SIX_MOUNTH_IN_SECONDS))
	{
		///printf("%s, print hour now %ld file: %ld\n", entry->filename, now, entry->stats.st_mtime);
		stream_add_char(env->stream, time_str[11]);
		stream_add_char(env->stream, time_str[12]);
		stream_add_char(env->stream, time_str[13]);
		stream_add_char(env->stream, time_str[14]);
		stream_add_char(env->stream, time_str[15]);
	}
	else
	{
		//printf("%s, print year year now %ld file: %ld\n", entry->filename, now, entry->stats.st_mtime);
		stream_add_char(env->stream, ' ');
		stream_add_char(env->stream, time_str[20]);
		stream_add_char(env->stream, time_str[21]);
		stream_add_char(env->stream, time_str[22]);
		stream_add_char(env->stream, time_str[23]);
	}
	if (strcmp(entry->filename, "testtest") == 0)
	{
		//printf("now %ld file: %ld", now, entry->stats.st_mtime);
	}
}

void links_handle(entry_t *entry, environment_t *env)
{
	char link_target[1024] = {0};
	if (!S_ISLNK(entry->stats.st_mode))
		return;

	ssize_t len = readlink(entry->full_path, link_target, sizeof(link_target) - 1);
	if (len != -1)
	{
		link_target[len] = '\0';
		stream_cat(env->stream, " -> ");
		stream_out_filename(env->stream, link_target);
	}
}

static void print_long_format_line_padded(entry_t *entry, environment_t *env, t_long_widths *w)
{
	char permissions_str[11] = {0};

	struct passwd *passwd = getpwuid(entry->stats.st_uid);
	struct group *group = getgrgid(entry->stats.st_gid);

	set_permissions_str(permissions_str, entry->stats.st_mode);

	stream_cat(env->stream, permissions_str);
	stream_cat(env->stream, " ");

	print_nlinks(entry, env, w->nlink);

	if (!IS_FLAG_SET(env->flags, L_NOUSER))
		stream_cat_padded_left(env->stream, passwd ? passwd->pw_name : "?", w->user);
	if (!IS_FLAG_SET(env->flags, L_NOGROUP))
		stream_cat_padded_left(env->stream, group ? group->gr_name : "?", w->group);

	print_size(entry, env, w);

	print_time(entry, env);
	stream_cat(env->stream, " ");

	stream_cat(env->stream, entry->printable_filename);
	//stream_cat(env->stream, entry_normal_suffix_char(entry, env));
	links_handle(entry, env);
	stream_cat_end_of_line(env->stream, "");
}

void print_long_format_line(entry_t *entry, environment_t *env)
{
	t_long_widths	w = {0};

	print_long_format_line_padded(entry, env, &w);
}

static t_long_widths compute_long_widths(entry_list_t *entries, bool only_non_dirs)
{
	t_long_widths	w = {0};
	entry_t			*cur = entries->first;
	bool			has_dev = false;

	while (cur != NULL)
	{
		if (only_non_dirs && S_ISDIR(cur->stats.st_mode))
		{
			cur = cur->next;
			continue;
		}
		size_t nlink_len = ulong_len(cur->stats.st_nlink);
		struct passwd *pw = getpwuid(cur->stats.st_uid);
		struct group *gr = getgrgid(cur->stats.st_gid);
		size_t user_len = pw ? ft_strlen(pw->pw_name) : 1;
		size_t group_len = gr ? ft_strlen(gr->gr_name) : 1;

		if (S_ISCHR(cur->stats.st_mode) || S_ISBLK(cur->stats.st_mode))
		{
			has_dev = true;
			size_t maj_len = ulong_len(major(cur->stats.st_rdev));
			size_t min_len = ulong_len(minor(cur->stats.st_rdev));
			if (maj_len > w.major)
				w.major = maj_len;
			if (min_len > w.minor)
				w.minor = min_len;
		}
		else
		{
			size_t size_len = ulong_len(cur->stats.st_size);
			if (size_len > w.size)
				w.size = size_len;
		}

		if (nlink_len > w.nlink)
			w.nlink = nlink_len;
		if (user_len > w.user)
			w.user = user_len;
		if (group_len > w.group)
			w.group = group_len;
		cur = cur->next;
	}
	if (has_dev && w.major + 2 + w.minor > w.size)
		w.size = w.major + 2 + w.minor;
	return w;
}

void print_root_files(entry_list_t *entries, environment_t *env)
{
	entry_t			*entry = entries->first;
	t_long_widths	w = {0};
	bool			show_dirs = IS_FLAG_SET(env->flags, L_DIR);

	if (IS_FLAG_SET(env->flags, L_LLO))
		w = compute_long_widths(entries, !show_dirs);

	while (entry != NULL)
	{
		if (show_dirs || !S_ISDIR(entry->stats.st_mode))
		{
			env->first_line = false;
			if (IS_FLAG_SET(env->flags, L_LLO))
				print_long_format_line_padded(entry, env, &w);
			else
				print_normal_format_line(entry, env);
		}
		entry = entry->next;
	}
}

void print_entries_list(entry_list_t *entries, environment_t *env)
{
	entry_t *one_entry = entries->first;
	t_long_widths w = {0};

	if (IS_FLAG_SET(env->flags, L_LLO))
	{
		w = compute_long_widths(entries, false);
		char *size = ft_ulongtoa(entries->directory_size / 2);
		if (size != NULL)
		{
			stream_cat(env->stream, "total ");
			stream_cat_end_of_line(env->stream, size);
			free(size);
		}
	}

	while (one_entry != NULL)
	{
		if (IS_FLAG_SET(env->flags, L_LLO))
			print_long_format_line_padded(one_entry, env, &w);
		else
			print_normal_format_line(one_entry, env);

		one_entry = one_entry->next;
	}
	// stream_cat_end_of_line(env->stream, "");
}
