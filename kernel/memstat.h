struct memstat {
  uint64 freepages;
  uint64 allocations;
  uint64 releases;
  uint64 copies;
  uint64 lazy; // Successful first touches by the caller.
};
