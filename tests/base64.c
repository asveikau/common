#include <common/base64.h>
#include <common/buffer.h>
#include <common/error.h>

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
   error err = {0};
   buffer buf = {0};
   int c;
   char *outbuf = NULL;
   size_t outlen = 0;
   size_t n;

   size_t (*fn)(const void *, size_t, void *, size_t) = base64_encode;

   if (argc > 1 && !strcmp(argv[1], "-d"))
      fn = base64_decode;

   while ((c = fgetc(stdin)) != EOF)
   {
      unsigned char ch = c;
      if (!buffer_append(&buf, &ch, 1))
         ERROR_SET(&err, nomem);
   }

   outlen = BUFFER_NBYTES(&buf) * 4 + 1;
   outbuf = malloc(outlen);
   if (!outbuf)
      ERROR_SET(&err, nomem);

   n = fn(BUFFER_PTR(&buf), BUFFER_NBYTES(&buf), outbuf, outlen);
   if (!n || n > outlen)
      ERROR_SET(&err, unknown, "base64 failed");

   fputs(outbuf, stdout);
   fflush(stdout);

exit:
   buffer_destroy(&buf);
   return ERROR_FAILED(&err) ? 1 : 0;
}
