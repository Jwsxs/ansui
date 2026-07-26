#!/bin/bash

if [ "$#" -eq 0 ]; then
	echo -e "Provide one demo from:"
	ls .
	exit 1
fi

if [ ! -f "$1" ]; then
	echo -e "$1 not found."
	exit 1
fi

ANSUI_PATH="$(pwd)/../lib/"
SRCS=()

while IFS= read -r -d '' file; do
	SRCS+=("$file")
done < <(find "$ANSUI_PATH" -type f \( -name "*.c" -o -name "*.s" -o -name "*.S" \) -print0)
OBJ=${1%.c}

if [ -f "$OBJ" ]; then
	echo -e "Cleaning $OBJ"
	rm "$OBJ"
fi

gcc -g -O0 "$1" "${SRCS[@]}" -I"$ANSUI_PATH" -lm -o "$OBJ" || exit 1

# in any order: ./build.sh rotating_cube.c --solid -s

SAVE=0
RUN_ARGS=()
for arg in "${@:2}"; do
	if [ "$arg" = "-s" ] || [ "$arg" = "--save" ]; then
		SAVE=1
	else
		RUN_ARGS+=("$arg")
	fi
done

if [ -f "$OBJ" ]; then
	echo -e "Running \033[1m$1\033[0m ${RUN_ARGS[*]}"
	./"$OBJ" "${RUN_ARGS[@]}"
fi

if [ "$SAVE" -eq 1 ]; then
	echo -e "Saving \e[1m$OBJ\e[0m"
else
	rm ./"$OBJ"
fi
