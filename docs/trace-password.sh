#!/bin/bash
# trace-password.sh
# Runs strace on 'cat /etc/passwd' and prints unique syscall names.

strace cat /etc/passwd 2>&1 | cut -d'(' -f1 | sort -u | sed 's/^/* /'
