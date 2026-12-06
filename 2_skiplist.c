#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct Node {
  struct Node *above;
  struct Node *below;
  struct Node *next;
  struct Node *prev;
  int key;
} Node;

typedef struct SkipList {
  Node *head;
  Node *tail;
  int height;
} SkipList;

static Node *node_new(int key) {
  Node *n = malloc(sizeof(Node));
  if (!n) {
    perror("malloc: ");
    exit(EXIT_FAILURE);
  }
  n->above = n->below = n->next = n->prev = NULL;
  n->key = key;
  return n;
}

// add a fresh empty level <inf ot inf> on top of the list;
static void add_level(SkipList *sl) {
  Node *h = node_new(INT_MIN);
  Node *t = node_new(INT_MAX);

  h->next = t;
  t->prev = h;

  h->below = sl->head;
  sl->head->above = h;
  t->below = sl->tail;
  sl->tail->above = t;

  sl->head = h;
  sl->tail = t;
  sl->height++;
}

SkipList *skipList_Create(void) {
  SkipList *sl = malloc(sizeof(SkipList));
  if (!sl) {
    perror("malloc ");
    exit(EXIT_FAILURE);
  }

  sl->head = node_new(INT_MIN);
  sl->tail = node_new(INT_MAX);

  sl->head->next = sl->tail;
  sl->tail->prev = sl->head;

  sl->height = 1;

  return sl;
}

static Node *find_node(SkipList *sl, int key) {
  Node *n = sl->head;

  for (;;) {
    while (n->next->key <= key && n->next->key != INT_MAX) {
      n = n->next;
    }
    if (n->below) {
      n = n->below;
    } else {
      break;
    }
  }
  return n;
}

bool skiplist_contains(SkipList *sl, int key) {
  if (key == INT_MAX || key == INT_MIN) {
    return false;
  }

  return find_node(sl, key)->key == key;
}
// links n immedidately after pos on the same level
static void link_after(Node *pos, Node *n) {
  n->prev = pos;
  n->next = pos->next;
  pos->next->prev = n;
  pos->next = n;
}

bool skiplist_insert(SkipList *sl, int key) {
  if (key == INT_MAX || key == INT_MIN) {
    return false;
  }

  Node *pos = find_node(sl, key);
  if (pos->key == key) {
    return false;
  }

  Node *cur = node_new(key);
  link_after(pos, cur);

  int level = 0;
  while (rand() & 1) {
    level++;
    if (level >= sl->height) {
      add_level(sl);
    }

    while (pos->above == NULL) {
      pos = pos->prev;
    }
    pos = pos->above;

    Node *up = node_new(key);
    link_after(pos, up);
    up->below = cur;
    cur->above = up;
    cur = up;
  }

  return true;
}

bool skiplist_remove(SkipList *sl, int key) {
  if (key == INT_MAX || key == INT_MIN)
    return false;

  Node *n = find_node(sl, key);
  if (n->key != key)
    return false;

  while (n->above) {
    n = n->above;
  }

  while (n) {
    Node *below = n->below;
    n->prev->next = n->next;
    n->next->prev = n->prev;
    free(n);
    n = below;
  }

  // drop empty top levels
  while (sl->height > 1 && sl->head->next == sl->tail) {
    Node *h = sl->head, *t = sl->tail;
    sl->head = h->below;
    sl->head->above = NULL;
    sl->tail = t->below;
    sl->tail->above = NULL;
    free(h);
    free(t);
    sl->height--;
  }
  return true;
}

void skiplist_print(SkipList *sl) {
  int level = sl->height - 1;
  for (Node *row = sl->head; row; row = row->below, level--) {
    printf("L%d: ", level);
    for (Node *n = row->next; n->key != INT_MAX; n = n->next) {
      printf("%d ", n->key);
    }
    printf("\n");
  }
}

void skiplist_free(SkipList *sl) {
  Node *row = sl->head;
  while (row) {
    Node *below = row->below;
    Node *n = row;
    while (n) {
      Node *next = n->next;
      free(n);
      n = next;
    }
    row = below;
  }
  free(sl);
}

int main() {
  srand((unsigned)time(NULL));
  SkipList *sl = skipList_Create();

  int keys[] = {10, 5, 20, 15, 1, 8, 30, 25, 12, 18};
  for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
    skiplist_insert(sl, keys[i]);
  }
  printf("After Inserts : \n");
  skiplist_print(sl);
  printf("\ncontains(15) = %d\n", skiplist_contains(sl, 15));
  printf("contains(99) = %d\n", skiplist_contains(sl, 99));

  skiplist_remove(sl, 15);
  skiplist_remove(sl, 1);
  printf("\nAfter removing 15 and 1:\n");
  skiplist_print(sl);
  printf("contains(15) = %d\n", skiplist_contains(sl, 15));

  skiplist_free(sl);

  return 0;
}
