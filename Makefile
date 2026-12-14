FLAGS := \
	-Wall \
	-Wconversion \
	-Wdouble-promotion \
	-Werror \
	-Wextra \
	-Wformat=2 \
	-Wimplicit-fallthrough \
	-Wmissing-prototypes \
	-Wparentheses \
	-Wpointer-arith \
	-Wshadow \
	-Wswitch-enum \
	-Wundef \
	-Wvla \
	-pedantic \

check:
	echo '#define PF_IMPLEMENTATION' > checker.c
	echo '#include "pf.h"' >> checker.c
	echo '#define PF_ARGPARSE_IMPLEMENTATION' >> checker.c
	echo '#include "pf_argparse.h"' >> checker.c
	echo '#define PF_TASK_IMPLEMENTATION' >> checker.c
	echo '#include "pf_task.h"' >> checker.c
	echo 'int main(void) { return 0; }' >> checker.c
	clang -std=c11 $(FLAGS) checker.c -o checker_bin
	clang -std=c11 --analyze checker.c
	rm -f checker.c checker_bin checker.plist
