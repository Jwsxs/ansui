#!/bin/bash
# build and run a single demo: ./build.sh rotating_cube.c [--solid] [-s|--save]
set -u

cd "$(dirname "$0")" || exit 1

if [ "$#" -eq 0 ]; then
	echo -e "Provide \033[1mone\033[0m demo from:"
	ls ./*.c
	exit 1
fi

DEMO="$1"
shift
if [ ! -f "$DEMO" ]; then
	echo -e "\033[1m$DEMO not found\033[0m."
	exit 1
fi

ANSUI_PATH="$(pwd)/../lib"
SRCS=()
while IFS= read -r -d '' file; do
	SRCS+=("$file")
done < <(find "$ANSUI_PATH" -type f -name "*.c" -print0)

# x86-64 is handwritten only; other architectures use the portable C fallbacks in ansui_render.c
case "$(uname -m)" in
	x86_64 | amd64)
		while IFS= read -r -d '' file; do
			SRCS+=("$file")
		done < <(find "$ANSUI_PATH" -type f \( -name "*.s" -o -name "*.S" \) -print0)
		;;
	# alguma outra arqutetura que possa ter build próprio,
	# wip: para compatibilidade
esac

OBJ="${DEMO%.c}"
CC="${CC:-cc}"

"$CC" -std=c11 -O2 -g -Wall -Wextra -Wpedantic \
	"$DEMO" "${SRCS[@]}" -I"$ANSUI_PATH" -lm -o "$OBJ" || exit 1

SAVE=0
RUN_ARGS=()
for arg in "$@"; do
	if [ "$arg" = "-s" ] || [ "$arg" = "--save" ] || [ "$arg" = "--saved" ]; then
		SAVE=1
	else
		RUN_ARGS+=("$arg")
	fi
done

echo -e "\033[1mRunning $DEMO ${RUN_ARGS[*]}\033[0m"
./"$OBJ" "${RUN_ARGS[@]}"
STATUS=$?

if [ "$SAVE" -eq 1 ]; then
	echo -e "Saving \033[1m$OBJ\033[0m"
else
	rm -f ./"$OBJ"
fi
exit "$STATUS"
