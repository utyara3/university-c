#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN_MATRIX_DIM 1
#define MAX_MATRIX_DIM 100
#define MIN_DISTANCE 0
#define MAX_DISTANCE 10000
#define MIN_ORDERS 0
#define MAX_ORDERS 10000
#define MIN_ORDER_ID 1
#define MAX_ORDER_ID 10000
#define MIN_DISTRICT 1
#define MIN_WEIGHT 1
#define MAX_WEIGHT 1000

typedef struct Order {
  int id;
  int district;
  int weight;
} Order;

typedef struct Node {
  Order data;
  struct Node *next;
} Node;

// Work with list
Node *create_node(Order order);
bool append_node(Node **head, Order order);
void free_list(Node **head);

// Work with matrix
bool read_dimensions(FILE *input, int *rows, int *cols);
int **alloc_matrix(int rows, int cols);
bool fill_matrix(FILE *input, int **matrix, int rows, int cols);
void free_matrix(int **matrix, int rows);

// Input and validation
bool read_list(Node **head, FILE *input, int n, int max_district,
               bool *seen);

// Processing
int *find_nearest_distances(int **matrix, int rows, int cols);
long long compute_order_cost(const int *nearest, Order order);
bool write_result(FILE *output, Node *head, const int *nearest);

// Resources
bool close_file(FILE **file, const char *filename);

int main(void) {
  int status = EXIT_FAILURE;
  FILE *matrix_file = NULL;
  FILE *journal_file = NULL;
  FILE *output = NULL;
  int **matrix = NULL;
  int matrix_rows = 0;
  int matrix_cols = 0;
  Node *head = NULL;
  int *nearest = NULL;
  bool *seen = NULL;

  // Open matrix file
  matrix_file = fopen("matrix.txt", "r");
  if (matrix_file == NULL) {
    fprintf(stderr, "Cannot open matrix.txt\n");
    goto cleanup;
  }

  // Read matrix dimensions and validate
  if (!read_dimensions(matrix_file, &matrix_rows, &matrix_cols)) {
    goto cleanup;
  }

  // Allocate matrix
  matrix = alloc_matrix(matrix_rows, matrix_cols);
  if (matrix == NULL) {
    fprintf(stderr, "Memory allocation error\n");
    goto cleanup;
  }

  // Fill matrix
  if (!fill_matrix(matrix_file, matrix, matrix_rows, matrix_cols)) {
    goto cleanup;
  }

  // Close matrix file
  if (!close_file(&matrix_file, "matrix.txt")) {
    goto cleanup;
  }

  // Open journal file
  journal_file = fopen("journal.txt", "r");
  if (journal_file == NULL) {
    fprintf(stderr, "Cannot open journal.txt\n");
    goto cleanup;
  }

  // Read num of records
  int n;
  if (fscanf(journal_file, "%d", &n) != 1 || n < MIN_ORDERS ||
      n > MAX_ORDERS) {
    fprintf(stderr, "Invalid record count\n");
    goto cleanup;
  }

  // Allocate seen array for O(1) duplicate detection
  seen = calloc(MAX_ORDER_ID + 1, sizeof(bool));
  if (seen == NULL) {
    fprintf(stderr, "Memory allocation error\n");
    goto cleanup;
  }

  // Read list
  if (!read_list(&head, journal_file, n, matrix_cols, seen)) {
    goto cleanup;
  }

  // Close journal file
  if (!close_file(&journal_file, "journal.txt")) {
    goto cleanup;
  }

  // Calculate nearest distances per district
  nearest = find_nearest_distances(matrix, matrix_rows, matrix_cols);
  if (nearest == NULL) {
    fprintf(stderr, "Memory allocation error\n");
    goto cleanup;
  }

  // Open output file
  output = fopen("output.txt", "w");
  if (output == NULL) {
    fprintf(stderr, "Cannot open output.txt\n");
    goto cleanup;
  }

  // Write result
  if (!write_result(output, head, nearest)) {
    fprintf(stderr, "Error writing output.txt\n");
    goto cleanup;
  }

  if (!close_file(&output, "output.txt")) {
    goto cleanup;
  }

  status = EXIT_SUCCESS;

cleanup:
  free_list(&head);
  free_matrix(matrix, matrix_rows);
  free(nearest);
  free(seen);
  if (matrix_file != NULL) {
    fclose(matrix_file);
  }
  if (journal_file != NULL) {
    fclose(journal_file);
  }
  if (output != NULL) {
    fclose(output);
  }
  return status;
}

Node *create_node(Order order) {
  Node *new_node = malloc(sizeof *new_node);
  if (new_node == NULL) {
    return NULL;
  }

  new_node->data = order;
  new_node->next = NULL;

  return new_node;
}

bool append_node(Node **head, Order order) {
  Node *new_node = create_node(order);
  if (new_node == NULL) {
    return false;
  }

  if (*head == NULL) {
    *head = new_node;
  } else {
    Node *current = *head;

    while (current->next != NULL) {
      current = current->next;
    }

    current->next = new_node;
  }

  return true;
}

void free_list(Node **head) {
  Node *current = *head;

  while (current != NULL) {
    Node *next = current->next;
    free(current);
    current = next;
  }

  *head = NULL;
}

bool read_dimensions(FILE *input, int *rows, int *cols) {
  if (fscanf(input, "%d %d", rows, cols) != 2) {
    fprintf(stderr, "Invalid matrix dimensions\n");
    return false;
  }

  if (*rows < MIN_MATRIX_DIM || *rows > MAX_MATRIX_DIM ||
      *cols < MIN_MATRIX_DIM || *cols > MAX_MATRIX_DIM) {
    fprintf(stderr, "Matrix dimensions out of range\n");
    return false;
  }

  return true;
}

int **alloc_matrix(int rows, int cols) {
  int **matrix = calloc(rows, sizeof(int *));
  if (matrix == NULL) {
    return NULL;
  }

  for (int i = 0; i < rows; i++) {
    matrix[i] = malloc(cols * sizeof(int));
    if (matrix[i] == NULL) {
      free_matrix(matrix, rows);
      return NULL;
    }
  }

  return matrix;
}

bool fill_matrix(FILE *input, int **matrix, int rows, int cols) {
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      if (fscanf(input, "%d", &matrix[i][j]) != 1) {
        fprintf(stderr, "Invalid matrix data at row %d, column %d\n", i + 1,
                j + 1);
        return false;
      }

      if (matrix[i][j] < MIN_DISTANCE || matrix[i][j] > MAX_DISTANCE) {
        fprintf(stderr, "Distance out of range at row %d, column %d\n", i + 1,
                j + 1);
        return false;
      }
    }
  }

  return true;
}

void free_matrix(int **matrix, int rows) {
  if (matrix == NULL) {
    return;
  }

  for (int i = 0; i < rows; i++) {
    free(matrix[i]);
  }

  free(matrix);
}

bool read_list(Node **head, FILE *input, int n, int max_district,
               bool *seen) {
  for (int i = 0; i < n; i++) {
    Order order;

    if (fscanf(input, "%d %d %d", &order.id, &order.district,
               &order.weight) != 3) {
      fprintf(stderr, "Invalid input at record %d\n", i + 1);
      return false;
    }

    if (order.id < MIN_ORDER_ID || order.id > MAX_ORDER_ID) {
      fprintf(stderr, "Invalid order ID at record %d\n", i + 1);
      return false;
    }

    if (seen[order.id]) {
      fprintf(stderr, "Duplicate order ID at record %d\n", i + 1);
      return false;
    }

    if (order.district < MIN_DISTRICT || order.district > max_district ||
        order.weight < MIN_WEIGHT || order.weight > MAX_WEIGHT) {
      fprintf(stderr, "Invalid order data at record %d\n", i + 1);
      return false;
    }

    seen[order.id] = true;

    if (!append_node(head, order)) {
      fprintf(stderr, "Memory allocation error\n");
      return false;
    }
  }

  return true;
}

int *find_nearest_distances(int **matrix, int rows, int cols) {
  int *nearest = malloc(cols * sizeof(int));
  if (nearest == NULL) {
    return NULL;
  }

  for (int d = 0; d < cols; d++) {
    int min_dist = matrix[0][d];

    for (int w = 1; w < rows; w++) {
      if (matrix[w][d] < min_dist) {
        min_dist = matrix[w][d];
      }
    }

    nearest[d] = min_dist;
  }

  return nearest;
}

long long compute_order_cost(const int *nearest, Order order) {
  return (long long)nearest[order.district - 1] * order.weight;
}

bool write_result(FILE *output, Node *head, const int *nearest) {
  long long total = 0;
  Node *current = head;

  while (current != NULL) {
    long long cost = compute_order_cost(nearest, current->data);

    if (fprintf(output, "%d %lld\n", current->data.id, cost) < 0) {
      return false;
    }

    total += cost;
    current = current->next;
  }

  if (fprintf(output, "%lld\n", total) < 0) {
    return false;
  }

  return true;
}

bool close_file(FILE **file, const char *filename) {
  if (file == NULL || *file == NULL) {
    return true;
  }

  FILE *stream = *file;
  *file = NULL;

  if (fclose(stream) == EOF) {
    fprintf(stderr, "Error closing %s\n", filename);
    return false;
  }

  return true;
}