#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define MAX_LEVEL 16
#define PROBABILITY 0.5

typedef struct Node {
  int key;
  int value;
  struct Node **forward;
} Node;

typedef struct SkipList {
  int level;
  size_t size;
  Node *header; // never holds any data
} SkipList;

static int random_level(void) {
  int lvl = 0;
  while (lvl < MAX_LEVEL - 1 && (double)rand() / RAND_MAX < PROBABILITY) {
    lvl++;
  }
  return lvl;
}

static void node_free(Node *n) {
  free(n->forward);
  free(n);
}

static Node *node_create(int level, int key, int value) {
  Node *n = malloc(sizeof *n);

  if (!n)
    return NULL;

  n->forward = calloc((size_t)level + 1, sizeof *n->forward);

  if (!n->forward) {
    free(n);
    return NULL;
  }

  n->key = key;
  n->value = value;
  return n;
}

SkipList *sl_create(void) {
  SkipList *sl = malloc(sizeof *sl);
  if (!sl) {
    return NULL;
  }

  sl->header = node_create(MAX_LEVEL - 1, INT_MIN, 0);

  sl->level = 0;
  sl->size = 0;
  return sl;
}

void sl_destroy(SkipList *sl) {
  Node *cur = sl->header;
  while (cur) {
    Node *next = cur->forward[0];
    node_free(cur);
    cur = next;
  }
  free(sl);
}

bool sl_search(SkipList *sl, int key, int *out) {
  Node *x = sl->header;
  for (int i = sl->level; i >= 0; i--) {
    while (x->forward[i] && x->forward[i]->key < key) {
      x = x->forward[i];
    }
  }
  x = x->forward[0];
  if (x && x->key == key) {
    if (out) {
      *out = x->value;
    }
    return true;
  }
  return false;
}

bool sl_insert(SkipList *sl, int key, int value) {
  Node *update[MAX_LEVEL];
  Node *x = sl->header;

  // find the rihgtmost node < key at every level
  for (int i = sl->level; i >= 0; i--) {
    while (x->forward[i] && x->forward[i]->key < key) {
      x = x->forward[i];
    }
    update[i] = x;
  }

  x = x->forward[0];
  if (x && x->key == key) {
    x->value = value;
    return true;
  }

  int lvl = random_level();
  if (lvl > sl->level) {
    for (int i = sl->level + 1; i <= lvl; i++) {
      update[i] = sl->header;
    }
    sl->level = lvl;
  }

  Node *n = node_create(lvl, key, value);

  if (!n)
    return false;

  for (int i = 0; i <= lvl; i++) {
    n->forward[i] = update[i]->forward[i];
    update[i]->forward[i] = n;
  }

  sl->size++;
  return true;
}

bool sl_delete(SkipList *sl, int key) {
  Node *update[MAX_LEVEL];
  Node *x = sl->header;

  for (int i = sl->level; i >= 0; i--) {
    while (x->forward[i] && x->forward[i]->key < key) {
      x = x->forward[i];
    }
    update[i] = x;
  }

  x = x->forward[0];
  if (!x || x->key != key)
    return false;

  for (int i = 0; i <= sl->level; i++) {
    if (update[i]->forward[i] != x)
      break;
    update[i]->forward[i] = x->forward[i];
  }

  node_free(x);

  while (sl->level > 0 && sl->header->forward[sl->level] == NULL) {
    sl->level--;
  }
  sl->size--;
  return true;
}

void sl_print(const SkipList *sl) {
  for (int i = sl->level; i >= 0; i--) {
    printf("L%-2d: ", i);
    for (Node *n = sl->header->forward[i]; n; n = n->forward[i]) {
      printf("%d ", n->key);
    }
    printf("\n");
  }
}
int main(void) {
  srand((unsigned)time(NULL));
  SkipList *sl = sl_create();

  int keys[] = {3, 6, 7, 9, 12, 19, 17, 26, 21, 25};
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++)
    sl_insert(sl, keys[i], keys[i] * 10);

  printf("Skip list (size=%zu):\n", sl->size);
  sl_print(sl);

  int v;
  printf("\nsearch 19: %s", sl_search(sl, 19, &v) ? "found" : "missing");
  if (sl_search(sl, 19, &v))
    printf(" (value=%d)", v);
  printf("\nsearch 4:  %s\n", sl_search(sl, 4, NULL) ? "found" : "missing");

  sl_insert(sl, 19, 999); /* update */
  sl_search(sl, 19, &v);
  printf("after update, 19 -> %d\n", v);

  printf("delete 19: %s\n", sl_delete(sl, 19) ? "ok" : "not found");
  printf("delete 19: %s\n", sl_delete(sl, 19) ? "ok" : "not found");

  printf("\nAfter delete (size=%zu):\n", sl->size);
  sl_print(sl);

  /* Stress test against a plain sorted check */
  SkipList *big = sl_create();
  const int N = 100000;
  for (int i = 0; i < N; i++)
    sl_insert(big, (i * 7919) % N, i);
  int ok = 1;
  for (int i = 0; i < N; i++)
    if (!sl_search(big, i, NULL))
      ok = 0;
  for (int i = 0; i < N; i += 2)
    sl_delete(big, i);
  for (int i = 0; i < N; i++)
    if (sl_search(big, i, NULL) != (i % 2 == 1))
      ok = 0;
  printf("\nStress test (%d keys): %s, size=%zu\n", N, ok ? "PASS" : "FAIL",
         big->size);

  sl_destroy(big);
  sl_destroy(sl);
  return 0;
}
