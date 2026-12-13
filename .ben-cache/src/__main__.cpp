#include "ben_common.hpp"

int main(int argc, char** argv) {
  ben::g_argc = argc;
  ben::g_argv = argv;
  ben::install_crash_handler();
  BEN_TRACE_FN("<main>", "src/main.ben", 1);
  BEN_TRACE_LINE(185);
  exit(_run_cli());
  return 0;
}
