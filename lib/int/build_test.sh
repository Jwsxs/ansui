#!/bin/bash

gcc _imalloc.s 'test.c' -o m.o || exit -1

./m.o
