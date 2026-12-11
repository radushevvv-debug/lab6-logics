#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct Graph {
    size_t size;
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

size_t read_vertex_count(const char *name)
{
    char token[64];
    char *end;

    printf("%s. Enter the number of vertices: ", name);
    fflush(stdout);

    if (scanf("%63s", token) != 1) {
        return 0;
    }

    errno = 0;
    long size = strtol(token, &end, 10);

    if (end == token || *end != '\0' || errno == ERANGE ||
        size <= 0 || size > INT_MAX) {
        return 0;
    }

    return (size_t)size;
}

void generate_graph(Graph *graph)
{
    for (size_t i = 0; i < graph->size; i++) {
        for (size_t j = i + 1; j < graph->size; j++) {
            int edge = rand() % 2;
            graph->matrix[i][j] = edge;
            graph->matrix[j][i] = edge;
        }
    }
}

void print_graph(const Graph *graph, const char *name)
{
    printf("\n%s adjacency matrix:\n", name);
    printf("    ");

    for (size_t j = 0; j < graph->size; j++) {
        printf(" %3zu", j + 1);
    }
    putchar('\n');

    for (size_t i = 0; i < graph->size; i++) {
        printf("%4zu", i + 1);

        for (size_t j = 0; j < graph->size; j++) {
            printf(" %3d", graph->matrix[i][j]);
        }
        putchar('\n');
    }
}

int **build_cartesian_product(const Graph *first, const Graph *second,
                             size_t size)
{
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

void format_vertex(char *label, size_t capacity,
                   size_t index, size_t second_size)
{
    size_t a = index / second_size + 1;
    size_t b = index % second_size + 1;

    snprintf(label, capacity, "(%zu,%zu)", a, b);
}

void print_product(int **matrix, size_t size,
                   size_t first_size, size_t second_size)
{
    char label[64];
    int width = snprintf(label, sizeof(label), "(%zu,%zu)",
                         first_size, second_size);

    printf("\nCartesian product G1 x G2 (%zu vertices):\n", size);
    printf("%*s", width, "");

    for (size_t j = 0; j < size; j++) {
        format_vertex(label, sizeof(label), j, second_size);
        printf(" %*s", width, label);
    }
    putchar('\n');

    for (size_t i = 0; i < size; i++) {
        format_vertex(label, sizeof(label), i, second_size);
        printf("%*s", width, label);

        for (size_t j = 0; j < size; j++) {
            printf(" %*d", width, matrix[i][j]);
        }
        putchar('\n');
    }
}

int main(void)
{
    size_t n1 = read_vertex_count("G1");
    if (n1 == 0) {
        fprintf(stderr, "Enter a positive number of vertices for G1.\n");
        return EXIT_FAILURE;
    }

    size_t n2 = read_vertex_count("G2");
    if (n2 == 0) {
        fprintf(stderr, "Enter a positive number of vertices for G2.\n");
        return EXIT_FAILURE;
    }

    if (n1 > SIZE_MAX / n2) {
        fprintf(stderr, "The Cartesian product is too large.\n");
        return EXIT_FAILURE;
    }

    size_t size = n1 * n2;
    if (size > SIZE_MAX / sizeof(int) / size) {
        fprintf(stderr, "The Cartesian product matrix is too large.\n");
        return EXIT_FAILURE;
    }

    Graph first = {n1, allocate_matrix(n1)};
    Graph second = {n2, allocate_matrix(n2)};

    srand((unsigned int)time(NULL));
    generate_graph(&first);
    generate_graph(&second);

    print_graph(&first, "G1");
    print_graph(&second, "G2");

    int **product = build_cartesian_product(&first, &second, size);
    print_product(product, size, n1, n2);

    free_matrix(product, size);
    free_matrix(second.matrix, n2);
    free_matrix(first.matrix, n1);
    return EXIT_SUCCESS;
}