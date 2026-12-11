#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct Graph {
    size_t size;
    int *labels;
    int **matrix;
} Graph;

typedef struct Vertex {
    int label;
    int first_index;
    int second_index;
} Vertex;

typedef enum Operation {
    GRAPH_UNION,
    GRAPH_INTERSECTION,
    GRAPH_RING_SUM
} Operation;

void *allocate_array(size_t count, size_t element_size)
{
    void *array = calloc(count, element_size);
    if (array == NULL) {
        fprintf(stderr, "Memory allocation error.\n");
        exit(EXIT_FAILURE);
    }

    return array;
}

Graph create_graph(size_t size)
{
    Graph graph = {size, NULL, NULL};

    if (size != 0) {
        graph.labels = allocate_array(size, sizeof(*graph.labels));
        graph.matrix = allocate_array(size, sizeof(*graph.matrix));

        for (size_t i = 0; i < size; i++) {
            graph.matrix[i] = allocate_array(size, sizeof(*graph.matrix[i]));
        }
    }

    return graph;
}

void free_graph(Graph *graph)
{
    for (size_t i = 0; i < graph->size; i++) {
        free(graph->matrix[i]);
    }

    free(graph->matrix);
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

int find_vertex(const Graph *graph, size_t limit, int label)
{
    for (size_t i = 0; i < limit; i++) {
        if (graph->labels[i] == label) {
            return (int)i;
        }
    }

    return -1;
}

int read_graph_vertices(const char *name, Graph *graph)
{
    int size;

    printf("%s. Enter the number of vertices: ", name);
    fflush(stdout);

    if (!read_int(&size) || size <= 0) {
        fprintf(stderr, "Enter a positive number of vertices.\n");
        return 0;
    }

    *graph = create_graph((size_t)size);

    for (size_t i = 0; i < graph->size; i++) {
        graph->labels[i] = (int)i + 1;
    }

    return 1;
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

Vertex *map_vertices(const Graph *first, const Graph *second, size_t *count)
{
    Vertex *vertices = allocate_array(first->size + second->size,
                                      sizeof(*vertices));
    *count = 0;

    for (size_t i = 0; i < first->size; i++) {
        int label = first->labels[i];
        int second_index = find_vertex(second, second->size, label);

        vertices[(*count)++] = (Vertex){label, (int)i, second_index};
    }

    for (size_t i = 0; i < second->size; i++) {
        int label = second->labels[i];

        if (find_vertex(first, first->size, label) < 0) {
            vertices[(*count)++] = (Vertex){label, -1, (int)i};
        }
    }

    return vertices;
}

int has_edge(const Graph *graph, int a, int b)
{
    return a >= 0 && b >= 0 && graph->matrix[a][b] == 1;
}

int result_has_edge(const Graph *first, const Graph *second,
                    Vertex a, Vertex b, Operation operation)
{
    int in_first = has_edge(first, a.first_index, b.first_index);
    int in_second = has_edge(second, a.second_index, b.second_index);

    if (operation == GRAPH_UNION) {
        return in_first || in_second;
    }
    if (operation == GRAPH_INTERSECTION) {
        return in_first && in_second;
    }

    return in_first != in_second;
}

int keep_vertex(const Graph *first, const Graph *second,
                const Vertex *vertices, size_t count, size_t i,
                Operation operation)
{
    if (operation == GRAPH_UNION) {
        return 1;
    }
    if (operation == GRAPH_INTERSECTION) {
        return vertices[i].first_index >= 0 && vertices[i].second_index >= 0;
    }

    for (size_t j = 0; j < count; j++) {
        if (result_has_edge(first, second, vertices[i], vertices[j], operation)) {
            return 1;
        }
    }

    return 0;
}

Graph combine_graphs(const Graph *first, const Graph *second,
                     const Vertex *vertices, size_t count, Operation operation)
{
    size_t *selected = allocate_array(count, sizeof(*selected));
    size_t size = 0;

    for (size_t i = 0; i < count; i++) {
        if (keep_vertex(first, second, vertices, count, i, operation)) {
            selected[size++] = i;
        }
    }

    Graph result = create_graph(size);

    for (size_t i = 0; i < size; i++) {
        Vertex a = vertices[selected[i]];
        result.labels[i] = a.label;

        for (size_t j = i + 1; j < size; j++) {
            Vertex b = vertices[selected[j]];
            int edge = result_has_edge(first, second, a, b, operation);

            result.matrix[i][j] = edge;
            result.matrix[j][i] = edge;
        }
    }

    free(selected);
    return result;
}

void print_matrix(const Graph *graph, const char *title)
{
    printf("\n%s\n", title);

    if (graph->size == 0) {
        puts("No vertices.");
        return;
    }

    printf("     ");
    for (size_t j = 0; j < graph->size; j++) {
        printf(" %5d", graph->labels[j]);
    }
    putchar('\n');

    for (size_t i = 0; i < graph->size; i++) {
        printf("%5d", graph->labels[i]);

        for (size_t j = 0; j < graph->size; j++) {
            printf(" %5d", graph->matrix[i][j]);
        }
        putchar('\n');
    }
}

int main(void)
{
    Graph first = {0};
    Graph second = {0};

    if (!read_graph_vertices("G1", &first) ||
        !read_graph_vertices("G2", &second)) {
        free_graph(&second);
        free_graph(&first);
        return EXIT_FAILURE;
    }

    srand((unsigned int)time(NULL));
    generate_graph(&first);
    generate_graph(&second);

    print_matrix(&first, "G1 adjacency matrix:");
    print_matrix(&second, "G2 adjacency matrix:");

    size_t count;
    Vertex *vertices = map_vertices(&first, &second, &count);

    Graph result = combine_graphs(&first, &second, vertices, count, GRAPH_UNION);
    print_matrix(&result, "Union:");
    free_graph(&result);

    result = combine_graphs(&first, &second, vertices, count, GRAPH_INTERSECTION);
    print_matrix(&result, "Intersection:");
    free_graph(&result);

    result = combine_graphs(&first, &second, vertices, count, GRAPH_RING_SUM);
    print_matrix(&result, "Ring sum:");
    free_graph(&result);

    free(vertices);
    free_graph(&second);
    free_graph(&first);
    return EXIT_SUCCESS;
}