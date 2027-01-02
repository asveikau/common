/*
 Copyright (C) 2017, 2018, 2027 Andrew Sveikauskas

 Permission to use, copy, modify, and distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.
*/

#include <common/error.h>
#include <string.h>
#import <Foundation/Foundation.h>

static const char *
oserror_get_string(error *err)
{
   NSError *error =
      [NSError errorWithDomain:NSOSStatusErrorDomain
               code:err->code
               userInfo:nil];
   NSString *str = [error description];
   const char *r = [str UTF8String];
   if (r)
      r = strchr(r, '"');
   if (r && !strcmp(r, "\"(null)\""))
      r = NULL;
   return r;
}

void
error_set_osstatus(error *err, OSStatus status)
{
   error_clear(err);
   err->source = ERROR_SRC_OSSTATUS;
   err->code = status;
   err->get_string = oserror_get_string;
}

void
error_set_darwin(error *err, int ret)
{
   error_clear(err);
   err->source = ERROR_SRC_DARWIN;
   err->code = ret;
   // TODO: no stringify for this at this time
}

static const char *
get_string_from_context(error *err)
{
   return err->context;
}

static const char *
cferror_get_string(error *err)
{
   CFErrorRef cfError = err->context;
   CFStringRef desc = CFErrorCopyDescription(cfError);
   const char *r = "CFError";
   if (desc)
   {
      const char *msg = CFStringGetCStringPtr(desc, kCFStringEncodingUTF8);
      if (msg)
      {
         char *dupe = strdup(msg);
         if (dupe)
         {
            CFRelease(cfError);
            err->context = dupe;
            err->get_string = get_string_from_context;
            err->free_fn = free;
            r = dupe;
            goto exit;
         }
      }
   }
exit:
   if (desc)
      CFRelease(desc);
   return r;
}

static void
cfrelease_wrapper(void *p)
{
   if (p)
      CFRelease(p);
}

void
error_set_cferror(error *err, CFErrorRef cfError)
{
   CFErrorDomain domain = CFErrorGetDomain(cfError);
   CFIndex code = CFErrorGetCode(cfError);

   if (CFEqual(domain, kCFErrorDomainPOSIX))
      error_set_errno(err, code);
   else if (CFEqual(domain, kCFErrorDomainOSStatus))
      error_set_osstatus(err, code);
   else if (CFEqual(domain, kCFErrorDomainMach))
      error_set_darwin(err, code);
#if 0
   else if (domain == kCFErrorDomainCocoa)
      ; ???
#endif
   else
   {
      err->source = (error_source)(('C' << 24) | ('F' << 16));
      err->code = code;
      err->context = NULL;
      err->free_fn = NULL;

      err->context = cfError;
      err->get_string = cferror_get_string;
      err->free_fn = cfrelease_wrapper;
      CFRetain(cfError);
   }

   if (domain)
      CFRelease(domain);
}

void
error_set_nserror(error *err, NSError *nsError)
{
   error_set_cferror(err, (__bridge CFErrorRef)nsError);
}
