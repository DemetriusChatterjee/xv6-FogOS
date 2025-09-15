
#!/bin/bash
# Usage: ./trace-ls-unique.sh <ls>

if [ $# -lt 1 ]; then
  echo "Usage: $0 <ls>"
  exit 1
fi

# Run strace on ls and extracts unique syscall names
strace "$@" 2>&1 | cut -d'(' -f1 | sort -u | sed 's/^/* /'
