// attoc-gcc: fail-closed scaffold. Prints its version; refuses every compilation request.
#include <cstdio>
#include <cstring>

int main(int argc, char **argv) {
  if (argc == 2 && std::strcmp(argv[1], "--version") == 0) {
    std::printf("attoc-gcc %s\n", ATTO_VERSION);
    return 0;
  }
  std::fprintf(stderr, "ATTO-E-CAPABILITY-UNSUPPORTED: attoc-gcc is a scaffold; no Atto frontend or backend is implemented yet\n");
  return 2;
}
