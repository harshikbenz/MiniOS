#define TRACE_MAX 128
enum eventkind { DISPATCH = 1, LAZY_MAP, FILE_MAP, COW_COPY };
struct event {
  uint64 time;
  int pid;
  ushort cpu;
  ushort kind;
};
