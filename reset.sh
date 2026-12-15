#!/bin/bash
# Recover a terminal left in raw mode / alternate screen.
printf "\033[?25h\033[?1049l\033[0m"
stty sane
clear
