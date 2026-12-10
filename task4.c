#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Graph {
    size_t size;
    int *labels;
    int **matrix;
} Graph;

void *allocate_array(size_t count, size_t element_size)
{
    void *array = calloc(count, element_size);

    if (array == NULL) {
        fprintf(stderr, "Memory allocation error.\n");
        exit(EXIT_FAILURE);
    }

    return array;
}

int **allocate_matrix(size_t size)
{
    int **matrix = allocate_array(size, sizeof(*matrix));

    for (size_t i = 0; i < size; i++) {
        matrix[i] = allocate_array(size, sizeof(*matrix[i]));
    }

    return matrix;
}

void free_matrix(int **matrix, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        free(matrix[i]);
    }

    free(matrix);
}

void free_graph(Graph *graph)
{
    free_matrix(graph->matrix, graph->size);
    free(graph->labels);
}

int read_int(int *value)
{
    char token[64];
    char *end;

    if (scanf("%63s", token) != 1) {
        return 0;
    }

    errno = 0;
    long number = strtol(token, &end, 10);

    if (end == token || *end != '\0' || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX) {
        return 0;
    }

    *value = (int)number;
    return 1;
}

int read_graph(const char *name, Graph *graph)
{
    int size;

    printf("%s. Enter the number of vertices: ", name);
    fflush(stdout);

    if (!read_int(&size) || size <= 0) {
        fprintf(stderr, "Enter a positive number of vertices.\n");
        return 0;
    }

    graph->size = (size_t)size;
    graph->labels = allocate_array(graph->size, sizeof(*graph->labels));
    graph->matrix = allocate_matrix(graph->size);

    printf("Enter %d distinct vertex labels: ", size);
    fflush(stdout);

    for (size_t i = 0; i < graph->size; i++) {
        if (!read_int(&graph->labels[i])) {
            fprintf(stderr, "Vertex labels must be integers.\n");
            return 0;
        }

        for (size_t j = 0; j < i; j++) {
            if (graph->labels[i] == graph->labels[j]) {
                fprintf(stderr, "Vertex labels must be distinct.\n");
                return 0;
            }
        }
    }

    puts("Enter the adjacency matrix using 0 and 1:");
    fflush(stdout);

    for (size_t i = 0; i < graph->size; i++) {
        for (size_t j = 0; j < graph->size; j++) {
            int value;

            if (!read_int(&value) || (value != 0 && value != 1) ||
                (i == j && value != 0) ||
                (i > j && value != graph->matrix[j][i])) {
                fprintf(stderr, "Expected a symmetric 0/1 matrix with a zero diagonal.\n");
                return 0;
            }

            graph->matrix[i][j] = value;
        }
    }

    return 1;
}

int **build_cartesian_product(const Graph *first, const Graph *second,
                             size_t *product_size)
{
    if (first->size > SIZE_MAX / second->size) {
        fprintf(stderr, "The Cartesian product is too large.\n");
        return NULL;
    }

    size_t size = first->size * second->size;
    if (size > SIZE_MAX / sizeof(int) / size) {
        fprintf(stderr, "The Cartesian product matrix is too large.\n");
        return NULL;
    }

    *product_size = size;

    int **matrix = allocate_matrix(size);
    size_t second_size = second->size;

    for (size_t row = 0; row < size; row++) {
        size_t a = row / second_size;
        size_t b = row % second_size;

        for (size_t column = row + 1; column < size; column++) {
            size_t c = column / second_size;
            size_t d = column % second_size;

            int edge = (a == c && second->matrix[b][d] == 1) ||
                       (b == d && first->matrix[a][c] == 1);

            matrix[row][column] = edge;
            matrix[column][row] = edge;
        }
    }

    return matrix;
}

int format_vertex(char *label, size_t capacity, const Graph *first,
                  const Graph *second, size_t index)
{
    size_t a = index / second->size;
    size_t b = index % second->size;

    return snprintf(label, capacity, "(%d,%d)",
                    first->labels[a], second->labels[b]);
}

void print_product(int **matrix, size_t size,
                   const Graph *first, const Graph *second)
{
    char label[64];
    int width = 1;

    for (size_t i = 0; i < size; i++) {
        int length = format_vertex(label, sizeof(label), first, second, i);

        if (length > width) {
            width = length;
        }
    }

    printf("\nCartesian product G1 x G2 (%zu vertices):\n", size);
    printf("%*s", width, "");

    for (size_t j = 0; j < size; j++) {
        format_vertex(label, sizeof(label), first, second, j);
        printf(" %*s", width, label);
    }
    putchar('\n');

    for (size_t i = 0; i < size; i++) {
        format_vertex(label, sizeof(label), first, second, i);
        printf("%*s", width, label);

        for (size_t j = 0; j < size; j++) {
            printf(" %*d", width, matrix[i][j]);
        }
        putchar('\n');
    }
}

int main(void)
{
    Graph first = {0};
    Graph second = {0};

    if (!read_graph("G1", &first) || !read_graph("G2", &second)) {
        free_graph(&second);
        free_graph(&first);
        return EXIT_FAILURE;
    }

    size_t size;
    int **product = build_cartesian_product(&first, &second, &size);
    int status = EXIT_FAILURE;

    if (product != NULL) {
        print_product(product, size, &first, &second);
        free_matrix(product, size);
        status = EXIT_SUCCESS;
    }

    free_graph(&second);
    free_graph(&first);
    return status;
}