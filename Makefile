FLAGS := \
	-Wall \
	-Wextra \
	-pedantic \
	-Wformat=2 \
	-Wimplicit-fallthrough \
	-Wshadow \
	-Wpointer-arith \
	-Wswitch-enum \
	-Wconversion \
	-Wparentheses \
	-Werror

check:
	echo '#define PF_IMPLEMENTATION' > checker.c
	echo '#include "pf.h"' >> checker.c
	echo '#define PF_ARGPARSE_IMPLEMENTATION' >> checker.c
	echo '#include "pf_argparse.h"' >> checker.c
	echo 'int main(void) { return 0; }' >> checker.c
	clang -std=c11 $(FLAGS) checker.c -o checker_bin
	clang -std=c11 --analyze checker.c
	rm -f checker.c checker_bin checker.plist
