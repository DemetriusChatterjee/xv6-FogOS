// TODO: add this to ulib.c. make sure stuff compiles

// Reads contents of given file ('fd') to 'buf' of size 'max'.
// 
// Returns character's read, excluding null terminator.
int
fgets(char *buf, unsigned int max, int fd)
{
  int i, cc;
  char c;

  for(i=0; i+1 < max; ){
    cc = read(fd, &c, 1);
    if(cc < 1) {
      return -1;
    }
    buf[i++] = c;
    if(c == '\n' || c == '\r'){
      break;
    }
  }

  buf[i] = '\0';
  return i;
}

// Like fgets, but dynamically allocates correct memory
// to store the string.
//
// Caller provides pointer to a malloced 'buf' and capacity ('size').
// If 'buf' points to NULL, a new buffer is allocated. 
// Returns characters read, excluding null terminator.
int
getline(char **buf, int size, int fd)
{
  int chars_read = 0;
  int curr_read;

  // initialize buffer if not already initialized (size = 2, malloc space for a char + \0)
  if (*buf == 0 || size < 2) {		
    free(*buf);	// in case buf was allocated (if null, does nothing)
    *buf = malloc(2);
    size = 2;
  }

  while ((curr_read = fgets(*buf + chars_read, size - chars_read, fd)) > 0) {
    chars_read += curr_read;

    // break if end of line/eof - CHECK THE CHARACTER VALUE, NOT strcmp
    char last_char = *(*buf + chars_read - 1);
    if (last_char == '\n' || last_char == '\r') {
      break;
    }

    // resize if we filled the buffer and need more space
    char *temp = malloc(size * 2);
    memcpy(temp, *buf, chars_read + 1); // include null term
    free(*buf);
    *buf = temp;
    size = size * 2;
  }

  if (curr_read < 0) {
    return -1;
  }

  return chars_read;
}
