#include <stdio.h>
#include <string.h>

#if defined(ATTO_SESSION_V1) && defined(__linux__) && defined(__x86_64__) && !defined(ATTO_TENANT_ONLY)
#define HOST_SESSION
extern "C" int atto_check_session_v1(int, const char *const *, char *, size_t) noexcept;
#endif

int main(int argc, char **argv) {
#ifdef HOST_SESSION
  if (argc > 1 && strcmp(argv[1], "--native-session-v1") == 0) {
    char plan[196];
    const char *args[7];
    if (argc != 7) return 1;
    for (int i = 0; i < 7; ++i) args[i] = argv[i];
    if (atto_check_session_v1(argc, args, plan, sizeof plan)) {
      fprintf(stderr, "ATTO-E-BACKEND-SESSION: rejected native session\n");
      return 1;
    }
    int n = printf(
      "extern int atto_native_launch_session(int,char **,const char *,const char *,const char *,const char *);\n"
      "int main(int argc, char **argv) {\n"
      "  return atto_native_launch_session(argc,argv,\"archive_store\",\"session_blocking\",\"%s\",\"%s\");\n"
      "}\n", argv[5], plan);
    return n < 0 || fflush(stdout) != 0;
  }
#endif
  if (argc == 2 && strcmp(argv[1], "--version") == 0) {
    printf("attoc-gcc %s\n", ATTO_VERSION);
    return 0;
  }
  fprintf(stderr, "ATTO-E-CAPABILITY-UNSUPPORTED: attoc-gcc does not support this request\n");
  return 2;
}
