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

typedef struct Change {
    int size;
    int kept;
    int removed;
    int clone_source;
    int keep_loops;
} Change;

int read_int(const char *prompt, int *value)
{
    char input[64];
    char *end;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(input, sizeof(input), stdin) == NULL) {
        return -1;
    }

    if (strchr(input, '\n') == NULL && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        return 0;
    }

    errno = 0;
    long number = strtol(input, &end, 10);

    if (end == input || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX) {
        return 0;
    }

    while (isspace((unsigned char)*end)) {
        end++;
    }

    if (*end != '\0') {
        return 0;
    }

    *value = (int)number;
    return 1;
}

int read_vertex(const char *prompt, int n, int *index)
{
    int vertex;
    int status;

    while ((status = read_int(prompt, &vertex)) != -1) {
        if (status == 1 && vertex >= 1 && vertex <= n) {
            *index = vertex - 1;
            return 1;
        }
        printf("Enter a vertex from 1 to %d.\n", n);
    }

    return 0;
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

int vertex_label(int index, int removed)
{
    return index + 1 + (removed >= 0 && index >= removed);
}

void print_matrix(int **matrix, int n, int removed)
{
    puts("Adjacency matrix:");
    printf("    ");

    for (int i = 0; i < n; i++) {
        printf(" %3d", vertex_label(i, removed));
    }
    putchar('\n');

    for (int i = 0; i < n; i++) {
        printf("%4d", vertex_label(i, removed));
        for (int j = 0; j < n; j++) {
            printf(" %3d", matrix[i][j]);
        }
        putchar('\n');
    }
}

Neighbor **allocate_lists(int n)
{
    Neighbor **lists = calloc((size_t)n, sizeof(*lists));

    if (lists != NULL) {
        for (int i = 0; i < n; i++) {
            lists[i] = NULL;
        }
    }

    return lists;
}

void free_lists(Neighbor **lists, int n)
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

int insert_neighbor(Neighbor **link, int vertex)
{
    while (*link != NULL && (*link)->vertex < vertex) {
        link = &(*link)->next;
    }

    if (*link != NULL && (*link)->vertex == vertex) {
        return 1;
    }

    Neighbor *node = malloc(sizeof(*node));
    if (node == NULL) {
        return 0;
    }

    node->vertex = vertex;
    node->next = *link;
    *link = node;
    return 1;
}

int add_list_edge(Neighbor **lists, int a, int b)
{
    return insert_neighbor(&lists[a], b) &&
           (a == b || insert_neighbor(&lists[b], a));
}

Neighbor **build_lists(int **matrix, int n)
{
    Neighbor **lists = allocate_lists(n);
    if (lists == NULL) {
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        for (int j = i; j < n; j++) {
            if (matrix[i][j] == 1 && !add_list_edge(lists, i, j)) {
                free_lists(lists, n);
                return NULL;
            }
        }
    }

    return lists;
}

void print_lists(Neighbor **lists, int n, int removed)
{
    puts("Adjacency lists:");

    for (int i = 0; i < n; i++) {
        printf("%d:", vertex_label(i, removed));

        if (lists[i] == NULL) {
            printf(" none");
        }

        for (Neighbor *node = lists[i]; node != NULL; node = node->next) {
            printf(" %d", vertex_label(node->vertex, removed));
        }

        putchar('\n');
    }
}

int map_vertex(int vertex, const Change *change)
{
    if (change->removed < 0) {
        return vertex;
    }

    if (vertex == change->removed) {
        vertex = change->kept;
    }

    return vertex - (vertex > change->removed);
}

int **transform_matrix(int **matrix, int n, const Change *change)
{
    int **result = allocate_matrix(change->size);
    if (result == NULL) {
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        for (int j = i; j < n; j++) {
            if (matrix[i][j] == 1) {
                int a = map_vertex(i, change);
                int b = map_vertex(j, change);

                if (a != b || change->keep_loops) {
                    result[a][b] = 1;
                    result[b][a] = 1;
                }
            }
        }
    }

    if (change->clone_source >= 0) {
        int clone = change->size - 1;

        for (int neighbor = 0; neighbor < n; neighbor++) {
            int edge = matrix[change->clone_source][neighbor];
            result[clone][neighbor] = edge;
            result[neighbor][clone] = edge;
        }

        result[clone][change->clone_source] = 1;
        result[change->clone_source][clone] = 1;
    }

    return result;
}

Neighbor **transform_lists(Neighbor **lists, int n, const Change *change)
{
    Neighbor **result = allocate_lists(change->size);
    if (result == NULL) {
        return NULL;
    }

    for (int i = 0; i < n; i++) {
        for (const Neighbor *node = lists[i]; node != NULL; node = node->next) {
            if (i <= node->vertex) {
                int a = map_vertex(i, change);
                int b = map_vertex(node->vertex, change);

                if ((a != b || change->keep_loops) &&
                    !add_list_edge(result, a, b)) {
                    free_lists(result, change->size);
                    return NULL;
                }
            }
        }
    }

    if (change->clone_source >= 0) {
        int clone = change->size - 1;

        for (const Neighbor *node = lists[change->clone_source];
             node != NULL; node = node->next) {
            if (!add_list_edge(result, clone, node->vertex)) {
                free_lists(result, change->size);
                return NULL;
            }
        }

        if (!add_list_edge(result, clone, change->clone_source)) {
            free_lists(result, change->size);
            return NULL;
        }
    }

    return result;
}

int show_result(int **matrix, Neighbor **lists, int n, const Change *change)
{
    int **new_matrix = transform_matrix(matrix, n, change);
    if (new_matrix == NULL) {
        return 0;
    }

    Neighbor **new_lists = transform_lists(lists, n, change);
    if (new_lists == NULL) {
        free_matrix(new_matrix, change->size);
        return 0;
    }

    puts("\nResult from the original adjacency matrix:");
    print_matrix(new_matrix, change->size, change->removed);

    puts("Result from the original adjacency lists:");
    print_lists(new_lists, change->size, change->removed);

    free_lists(new_lists, change->size);
    free_matrix(new_matrix, change->size);
    return 1;
}

void print_menu(void)
{
    puts("\n1. Identify two vertices");
    puts("2. Contract an edge");
    puts("3. Clone a vertex");
    puts("0. Exit");
}

int main(void)
{
    int n;

    if (read_int("Enter the number of vertices: ", &n) != 1 || n < 1) {
        fprintf(stderr, "Enter a positive integer.\n");
        return EXIT_FAILURE;
    }

    int **matrix = allocate_matrix(n);
    if (matrix == NULL) {
        fprintf(stderr, "Could not allocate the matrix.\n");
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    generate_graph(matrix, n);

    Neighbor **lists = build_lists(matrix, n);
    if (lists == NULL) {
        fprintf(stderr, "Could not allocate the adjacency lists.\n");
        free_matrix(matrix, n);
        return EXIT_FAILURE;
    }

    puts("\nOriginal graph:");
    print_matrix(matrix, n, -1);
    print_lists(lists, n, -1);

    int exit_code = EXIT_SUCCESS;

    while (1) {
        print_menu();

        int option;
        int status = read_int("Choose an operation: ", &option);

        if (status == -1 || (status == 1 && option == 0)) {
            break;
        }

        if (status == 0 || option < 1 || option > 3) {
            puts("Choose 0, 1, 2 or 3.");
            continue;
        }

        Change change = {
            .size = n,
            .kept = -1,
            .removed = -1,
            .clone_source = -1,
            .keep_loops = option != 2
        };

        if (option == 3) {
            if (n == INT_MAX) {
                puts("The graph is too large to add a vertex.");
                continue;
            }

            if (!read_vertex("Vertex to clone: ", n, &change.clone_source)) {
                break;
            }

            change.size = n + 1;
        } else {
            if (n < 2) {
                puts("This operation needs two distinct vertices.");
                continue;
            }

            if (!read_vertex("First vertex: ", n, &change.kept) ||
                !read_vertex("Second vertex: ", n, &change.removed)) {
                break;
            }

            if (change.kept == change.removed) {
                puts("Choose two distinct vertices.");
                continue;
            }

            if (option == 2 && matrix[change.kept][change.removed] == 0) {
                puts("There is no edge between these vertices.");
                continue;
            }

            change.size = n - 1;
        }

        if (!show_result(matrix, lists, n, &change)) {
            fprintf(stderr, "Could not allocate the resulting graph.\n");
            exit_code = EXIT_FAILURE;
            break;
        }
    }

    free_lists(lists, n);
    free_matrix(matrix, n);

    return exit_code;
}