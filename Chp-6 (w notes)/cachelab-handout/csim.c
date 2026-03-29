#include "cachelab.h"
#include <getopt.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct doubly_linked_mem {
  int data;
  struct doubly_linked_mem *prev;
  struct doubly_linked_mem *next;
} dlm;

typedef enum Type {
  LOAD,
  MODIFY,
  STORE,
  ILOAD,
} Type;

typedef struct line {
  bool valid;
  long tag;
  unsigned long starting_byte_addr;
  struct line *prev;
  struct line *next;
} line;

typedef struct set {
  line *beginning;
  line *LRU;
  line *MRU;
} set;

typedef struct cache {
  set *sets;
  int no_of_sets;
  int lines_per_set;
  int bytes_per_line;
} cache;

typedef struct syst {
  long address_bit;
  long set_bit;
  long byte_bit;
  long tag_bit;
} syst;

typedef struct data_type {
  Type type;
  unsigned long addr;
  int bytes_used;
} data_type;

typedef struct state {
  int hit;
  int miss;
  int eviction;
  bool verbose;
} state;

state global_state;
syst *system_instance;
cache *g_cache;

void init_system(int set_bit, int bytes_bit);
void init_cache(int set_bit, int lines, int bytes_bit);
line *eviction(set *current_set);
void op(long set_addr, long tag, long byte_addr);
void parseLine(const char *buffer);
void update_set(line *current_line, set *current_set);

void init_system(int set_bit, int bytes_bit) {
  system_instance = malloc(sizeof(syst));
  system_instance->address_bit = 48;
  system_instance->set_bit = set_bit;
  system_instance->byte_bit = bytes_bit;
  system_instance->tag_bit =
      (system_instance->address_bit - (set_bit + bytes_bit));
}

void init_cache(int set_bit, int lines, int bytes_bit) {
  init_system(set_bit, bytes_bit);
  g_cache = malloc(sizeof(cache));
  g_cache->bytes_per_line = pow(2, bytes_bit);
  g_cache->lines_per_set = lines;
  g_cache->no_of_sets = pow(2, set_bit);
  g_cache->sets = malloc(g_cache->no_of_sets * (sizeof(set)));
  set *begin = g_cache->sets;
  set *end = g_cache->sets + g_cache->no_of_sets;
  for (; begin < end; begin++) {
    begin->LRU = malloc(lines * sizeof(line));
    line *start = begin->LRU;
    start->prev = start + lines - 1;
    start->valid = false;
    start->tag = -1;
    start->next = start + 1;
    begin->beginning = start;
    start++;
    for (; start < (begin->LRU + lines); start++) {
      start->prev = start - 1;
      start->valid = false;
      start->tag = -1;
      start->next = start + 1;
    }
    start--;
    start->next = begin->LRU;
    begin->MRU = start;
  }
}

void free_cache() {
  free(system_instance);
  set *start = g_cache->sets;
  for (; start < g_cache->sets + g_cache->no_of_sets; start++) {
    free(start->beginning);
    start->beginning = NULL;
  }
  free(g_cache->sets);
  g_cache->sets = NULL;
  free(g_cache);
  g_cache = NULL;
  return;
}

void parseFile(const char *fileName) {
  FILE *fptr;
  fptr = fopen(fileName, "r");
  if (fptr == NULL) {
    printf("No such file found\n");
    exit(1);
  }
  char buffer[100];
  while ((fgets(buffer, sizeof(buffer), fptr)) != NULL) {
    parseLine(buffer);
  }
  fclose(fptr);
}

void prompt_help() {
  printf("Usage: ./csim-ref [-hv] -s <num> -E <num> -b <num> -t <file>\n"
         "Options:\n"
         "-h         Print this help message.\n"
         "-v         Optional verbose flag.\n"
         "-s <num>   Number of set index bits.\n"
         "-E <num>   Number of lines per set.\n"
         "-b <num>   Number of block offset bits.\n"
         "-t <file>  Trace file.\n\n"

         "Examples:\n"
         "linux>  ./csim-ref -s 4 -E 1 -b 4 -t traces/yi.trace\n"
         "linux>  ./csim-ref -v -s 8 -E 2 -b 4 -t traces/yi.trace\n");
}

int main(int argc, char *const *argv) {
  char a;
  global_state.eviction = 0;
  global_state.hit = 0;
  global_state.miss = 0;
  unsigned long set = 0;
  unsigned long lines = 0;
  unsigned long bytes = 0;
  char *traceFile = "i";
  bool verbose = false;
  bool help = false;
  while ((a = getopt(argc, argv, "vhs:E:b:t")) != -1) {
    switch (a) {
    case 'h':
      help = true;
      break;
    case 'v':
      verbose = true;
      break;
    case 's':
      set = atoi(optarg);
      break;
    case 'E':
      lines = atoi(optarg);
      break;
    case 'b':
      bytes = atoi(optarg);
      break;
    case 't':
      traceFile = optarg;
      break;
    default:
      printf("Unknown argument/s, please try again\n");
      return 0;
    }
  }
  if (argc < 9 || argc > 10) {
    printf("Usage: ./csim-ref [-hv] -s <num> -E <num> -b <num> -t <file>\n");
    exit(1);
  }
  if (set < 0 || lines <= 0 || bytes <= 0) {
    printf("Usage: ./csim-ref [-hv] -s <num> -E <num> -b <num> -t <file>\n");
    exit(1);
  }
  if (help) {
    prompt_help();
    return 0;
  }
  global_state.verbose = verbose;
  init_cache(set, lines, bytes);
  traceFile = argv[optind];
  parseFile(traceFile);
  printSummary(global_state.hit, global_state.miss, global_state.eviction);
  free_cache();
  return 0;
}

void parseLine(const char *buffer) {
  char instruction_type;
  unsigned long real_addr;
  long set, tag, byte;
  int payload_size;
  int matched = sscanf(buffer, " %c %lx,%d", &instruction_type, &real_addr,
                       &payload_size);

  if (global_state.verbose == true)
    printf("%c %lx,%d", instruction_type, real_addr, payload_size);
  if (matched != 3) {
    printf("Provided file is corrupted\n");
    exit(1);
  }
  byte = real_addr & (g_cache->bytes_per_line - 1);
  set = (real_addr >> system_instance->byte_bit) & ((g_cache->no_of_sets - 1));
  tag = real_addr >> (system_instance->set_bit + system_instance->byte_bit);
  switch (instruction_type) {
  case 'I':
    break;
  case 'L':
    op(set, tag, byte);
    break;
  case 'S':
    op(set, tag, byte);
    break;
  case 'M':
    op(set, tag, byte);
    op(set, tag, byte);
    break;
  }
  if (global_state.verbose == true)
    printf("\n");
}

void op(long set_addr, long tag, long byte_addr) {
  set *current_set = &g_cache->sets[set_addr];
  line *current_line = NULL;
  line *possible_line_on_miss = NULL;
  line *traversal_line = current_set->beginning;
  for (; traversal_line < current_set->beginning + g_cache->lines_per_set;
       traversal_line++) {
    if (traversal_line->tag == tag && traversal_line->valid == true) {
      current_line = traversal_line;

      if (global_state.verbose == true)
        printf(" hit");
      global_state.hit++;
      if (current_line != current_set->MRU) {
        update_set(current_line, current_set);
      }
      return;
    }
    if (traversal_line->valid == false) {
      possible_line_on_miss = traversal_line;
      break;
    }
  }
  if (global_state.verbose == true)
    printf(" miss");
  global_state.miss++;
  if (possible_line_on_miss == NULL) {
    if (global_state.verbose == true)
      printf(" eviction");
    global_state.eviction++;
    possible_line_on_miss = eviction(current_set);
  } else {
    update_set(possible_line_on_miss, current_set);
  }
  current_line = possible_line_on_miss;
  current_line->valid = true;
  current_line->tag = tag;
}

line *eviction(set *current_set) {
  if (g_cache->lines_per_set <= 1) {
    return current_set->MRU;
  }
  line *released_line = current_set->LRU;
  current_set->LRU = current_set->LRU->next;
  current_set->MRU = released_line;
  return current_set->MRU;
}

void update_set(line *current_line, set *current_set) {
  if (current_line == current_set->LRU) {
    current_set->LRU = current_set->LRU->next;
  }
  line *prev_line = current_line->prev;
  line *next_line = current_line->next;

  prev_line->next = next_line;
  next_line->prev = prev_line;

  current_line->next = current_set->LRU;
  current_line->prev = current_set->MRU;

  current_set->MRU->next = current_line;
  current_set->LRU->prev = current_line;

  current_set->MRU = current_line;
  return;
}
