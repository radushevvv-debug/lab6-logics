#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct Neighbor {
    int vertex;
    struct Neighbor *next;
} Neighbor;

int read_vertex_count(const char *prompt)
{
    char input[64];
    char *end;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(input, sizeof(input), stdin) == NULL ||
        (strchr(input, '\n') == NULL && !feof(stdin))) {
        return 0;
    }

    errno = 0;
    long count = strtol(input, &end, 10);

    if (end == input || errno == ERANGE || count < 1 || count > INT_MAX) {
        return 0;
    }

    while (isspace((unsigned char)*end)) {
        end++;
    }

    return *end == '\0' ? (int)count : 0;
}

void free_matrix(int **matrix, int n)
{
    for (int i = 0; i < n; i++) {
        free(matrix[i]);
    }

    free(matrix);
}

int **allocate_matrix(int n)
{
    int **matrix = calloc((size_t)n, sizeof(*matrix));

    if (matrix == NULL) {
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        matrix[i] = calloc((size_t)n, sizeof(*matrix[i]));

        if (matrix[i] == NULL) {
            free_matrix(matrix, i);
            return NULL;
        }
    }

    return matrix;
}

void generate_graph(int **matrix, int n)
{
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int edge = rand() % 2;
            matrix[i][j] = edge;
            matrix[j][i] = edge;
        }
    }
}

void print_matrix(int **matrix, int n)
{
    puts("Adjacency matrix:");

    printf("    ");
    for (int j = 0; j < n; j++) {
        printf(" %3d", j + 1);
    }
    putchar('\n');

    for (int i = 0; i < n; i++) {
        printf("%4d", i + 1);

        for (int j = 0; j < n; j++) {
            printf(" %3d", matrix[i][j]);
        }
        putchar('\n');
    }
}

void free_adjacency_lists(Neighbor **lists, int n)
{
    for (int i = 0; i < n; i++) {
        while (lists[i] != NULL) {
            Neighbor *next = lists[i]->next;
            free(lists[i]);
            lists[i] = next;
        }
    }

    free(lists);
}

Neighbor **build_adjacency_lists(int **matrix, int n)
{
    Neighbor **lists = calloc((size_t)n, sizeof(*lists));

    if (lists == NULL) {
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        lists[i] = NULL;

        for (int j = n - 1; j >= 0; j--) {
            if (matrix[i][j] == 1) {
                Neighbor *node = malloc(sizeof(*node));

                if (node == NULL) {
                    free_adjacency_lists(lists, i + 1);
                    return NULL;
                }

                node->vertex = j + 1;
                node->next = lists[i];
                lists[i] = node;
            }
        }
    }

    return lists;
}

void print_adjacency_lists(Neighbor **lists, int n)
{
    puts("Adjacency lists:");

    for (int i = 0; i < n; i++) {
        printf("%d:", i + 1);

        if (lists[i] == NULL) {
            printf(" none");
        }

        for (Neighbor *node = lists[i]; node != NULL; node = node->next) {
            printf(" %d", node->vertex);
        }
        putchar('\n');
    }
}

int show_graph(const char *name, int n)
{
    int **matrix = allocate_matrix(n);

    if (matrix == NULL) {
        return 0;
    }

    generate_graph(matrix, n);
    Neighbor **lists = build_adjacency_lists(matrix, n);

    if (lists == NULL) {
        free_matrix(matrix, n);
        return 0;
    }

    printf("\nGraph %s\n", name);
    print_matrix(matrix, n);
    print_adjacency_lists(lists, n);

    free_adjacency_lists(lists, n);
    free_matrix(matrix, n);

    return 1;
}

int main(void)
{
    int n1 = read_vertex_count("Enter the number of vertices in G1: ");

    if (n1 == 0) {
        fprintf(stderr, "Enter a positive integer for G1.\n");
        return EXIT_FAILURE;
    }

    int n2 = read_vertex_count("Enter the number of vertices in G2: ");

    if (n2 == 0) {
        fprintf(stderr, "Enter a positive integer for G2.\n");
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));

    if (!show_graph("G1", n1) || !show_graph("G2", n2)) {
        fprintf(stderr, "Could not allocate memory for the graph.\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}