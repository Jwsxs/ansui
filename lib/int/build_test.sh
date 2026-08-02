#!/bin/bash

gcc _imalloc.s 'test.c' -o m.o

./m.o
