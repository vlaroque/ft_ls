#ifndef __PARSE_ARGS_H
#define __PARSE_ARGS_H

#include <stdbool.h>
#include "entries_list.h"
#include "stream.h"
#include "entries_list_sort.h"

typedef int flags;

typedef struct environment_s
{
	entry_list_t root_entries_list;
	flags flags;
	stream_out_t *stream;
	bool multiple_files;
	bool first_line;
	cmp_func_t comparison_function;
	int exit_code;
} environment_t;


extern const flags L_LLO;
extern const flags L_REC;
extern const flags L_ALL;
extern const flags L_REV;
extern const flags L_TMS;
extern const flags L_ALMOST;
extern const flags L_DIR;
extern const flags L_NOUSER;
extern const flags L_NOGROUP;
extern const flags L_SIZE;
extern const flags L_ATIME;
extern const flags L_NOSORT;



#define SET_FLAG(flags, flag) flags = flags | flag
#define IS_FLAG_SET(flags, flag) ( ( flags & flag ) )

bool parse_short_option(environment_t *env, char *option_str);
bool parse_args(environment_t *env, int ac, char **av);

#endif /* __PARSE_ARGS_H */
