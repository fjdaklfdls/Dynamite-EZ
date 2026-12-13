// Shared parser exercised from test_repo.py. No system archive API in the parser.
#include <string.h>
#define DT_DIRECTORY_TEST
#include "zipread.h"
#include "repozip.h"
#ifdef _WIN32
#define API __declspec(dllexport)
#else
#define API __attribute__((visibility("default")))
#endif
API int directory(RepoDirectory *d,ROffset length,RepoRead reader,Byte *tail){return repoDirectory(d,length,reader,0,tail);}
API int entry(RepoDirectory *d,const Byte *dir,RepoFile *out){return repoNext(d,dir,out);}
API int payload(RepoFile *file,ROffset end,RepoRead reader,Byte *buf){return repoReadFile(*file,end,reader,0,buf);}
