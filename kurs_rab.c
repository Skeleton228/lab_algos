#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <Windows.h>

#define MAX_VERTICES 20
#define INF 1000000000

typedef struct {
    int n;
    int directed;
    int adj[MAX_VERTICES][MAX_VERTICES]; /* 0 - нет ребра, иначе вес ребра */
} Graph;

typedef struct {
    int dist[MAX_VERTICES];
    int parent[MAX_VERTICES];
    int has_negative_cycle;
    uint64_t relaxations;
    int iterations;
} BellmanFordResult;

static int read_int(const char *msg, int min, int max) {
    int val;
    char ch;
    while (1) {
        printf("%s", msg);
        if (scanf("%d%c", &val, &ch) == 2 && ch == '\n') {
            if (val >= min && val <= max) return val;
        } else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
        }
        printf("Ошибка. Введите число от %d до %d.\n", min, max);
    }
}

static int read_filename(const char *prompt, char *out, size_t out_size) {
    size_t len;
    printf("%s", prompt);
    if (!fgets(out, (int)out_size, stdin)) {
        return 0;
    }
    len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r' || out[len - 1] == ' ')) {
        out[--len] = '\0';
    }
    return len > 0;
}

static void init_graph(Graph *g, int n, int directed) {
    int i, j;
    g->n = n;
    g->directed = directed;
    for (i = 0; i < MAX_VERTICES; ++i)
        for (j = 0; j < MAX_VERTICES; ++j)
            g->adj[i][j] = 0;
}

static void print_graph_to(FILE *out, const Graph *g) {
    int i, j;
    fprintf(out, "\nТип графа: %s\n", g->directed ? "ориентированный" : "неориентированный");
    fprintf(out, "Количество вершин: %d\n", g->n);
    fprintf(out, "Матрица весов (0 = нет ребра):\n      ");
    for (j = 0; j < g->n; ++j) fprintf(out, "%5d", j + 1);
    fputc('\n', out);
    for (i = 0; i < g->n; ++i) {
        fprintf(out, "%5d ", i + 1);
        for (j = 0; j < g->n; ++j) fprintf(out, "%5d", g->adj[i][j]);
        fputc('\n', out);
    }
}

static void print_graph(const Graph *g) {
    print_graph_to(stdout, g);
}

static int load_graph(const char *filename, Graph *g) {
    FILE *file = fopen(filename, "r");
    int n, directed, i, j, value;

    if (!file) {
        printf("Не удалось открыть файл \"%s\".\n", filename);
        return 0;
    }

    if (fscanf(file, "%d%d", &directed, &n) != 2 ||
        (directed != 0 && directed != 1) ||
        n < 2 || n > MAX_VERTICES) {
        printf("Ошибка формата файла. Ожидаются: directed(0/1), n(2..%d).\n",
               MAX_VERTICES);
        fclose(file);
        return 0;
    }

    init_graph(g, n, directed);
    for (i = 0; i < n; ++i) {
        for (j = 0; j < n; ++j) {
            if (fscanf(file, "%d", &value) != 1 || value < -1000 || value > 1000) {
                printf("Ошибка чтения матрицы весов (допустимы числа -1000..1000).\n");
                fclose(file);
                return 0;
            }
            g->adj[i][j] = value;
        }
    }
    fclose(file);

    if (!directed) {
        for (i = 0; i < n; ++i) {
            for (j = i + 1; j < n; ++j) {
                if (g->adj[i][j] != g->adj[j][i]) {
                    printf("Ошибка: матрица неориентированного графа должна быть симметричной.\n");
                    return 0;
                }
            }
        }
    }
    for (i = 0; i < n; ++i) g->adj[i][i] = 0;
    return 1;
}

static void create_demo_graph(Graph *g) {
    int demo[5][5] = {
        { 0,  6,  0,  7,  0 },
        { 0,  0,  5,  8, -4 },
        { 0, -2,  0,  0,  0 },
        { 0,  0, -3,  0,  9 },
        { 2,  0,  7,  0,  0 }
    };
    int i, j;
    init_graph(g, 5, 1);
    for (i = 0; i < 5; ++i)
        for (j = 0; j < 5; ++j)
            g->adj[i][j] = demo[i][j];
}

static void bellman_ford(const Graph *g, int start_vertex, BellmanFordResult *res) {
    int i, u, v, updated;

    memset(res, 0, sizeof(*res));
    for (i = 0; i < g->n; ++i) {
        res->dist[i] = INF;
        res->parent[i] = -1;
    }
    res->dist[start_vertex] = 0;

    for (i = 0; i < g->n - 1; ++i) {
        updated = 0;
        res->iterations++;
        for (u = 0; u < g->n; ++u) {
            if (res->dist[u] == INF)
                continue;
            for (v = 0; v < g->n; ++v) {
                if (g->adj[u][v] != 0) {
                    res->relaxations++;
                    if (res->dist[u] + g->adj[u][v] < res->dist[v]) {
                        res->dist[v] = res->dist[u] + g->adj[u][v];
                        res->parent[v] = u;
                        updated = 1;
                    }
                }
            }
        }
        if (!updated)
            break;
    }

    for (u = 0; u < g->n; ++u) {
        if (res->dist[u] == INF)
            continue;
        for (v = 0; v < g->n; ++v) {
            if (g->adj[u][v] != 0) {
                res->relaxations++;
                if (res->dist[u] + g->adj[u][v] < res->dist[v]) {
                    res->has_negative_cycle = 1;
                    return;
                }
            }
        }
    }
}

static void print_path_to(FILE *out, const BellmanFordResult *res, int target, int max_steps) {
    int path[MAX_VERTICES];
    int len = 0;
    int cur = target;
    int i;

    while (cur != -1 && len < max_steps) {
        path[len++] = cur;
        cur = res->parent[cur];
    }

    for (i = len - 1; i >= 0; --i) {
        fprintf(out, "%d", path[i] + 1);
        if (i > 0)
            fprintf(out, " -> ");
    }
}

static void run_bellman_ford_to(FILE *out, const Graph *g, int print_paths,
                                int only_check_cycle, int start_vertex) {
    BellmanFordResult res;
    clock_t begin, end;
    double elapsed;
    int i;

    fprintf(out, "\nЗапуск алгоритма Беллмана — Форда (стартовая вершина: %d)...\n",
            start_vertex + 1);

    begin = clock();
    bellman_ford(g, start_vertex, &res);
    end = clock();
    elapsed = (double)(end - begin) / CLOCKS_PER_SEC;

    if (res.has_negative_cycle) {
        fprintf(out, "Обнаружен достижимый цикл отрицательного веса!\n");
        if (!only_check_cycle)
            fprintf(out, "Кратчайшие пути не определены.\n");
    } else if (only_check_cycle) {
        fprintf(out, "Циклы отрицательного веса, достижимые из вершины %d, отсутствуют.\n",
                start_vertex + 1);
    } else {
        fprintf(out, "Кратчайшие расстояния от вершины %d:\n", start_vertex + 1);
        for (i = 0; i < g->n; ++i) {
            if (res.dist[i] == INF) {
                fprintf(out, "  До вершины %2d: недостижима\n", i + 1);
            } else {
                fprintf(out, "  До вершины %2d: расстояние = %4d", i + 1, res.dist[i]);
                if (print_paths) {
                    fprintf(out, " | путь: ");
                    print_path_to(out, &res, i, g->n);
                }
                fputc('\n', out);
            }
        }
    }

    fprintf(out, "Выполнено итераций: %d\n", res.iterations);
    fprintf(out, "Проверок релаксации рёбер: %llu\n",
            (unsigned long long)res.relaxations);
    fprintf(out, "Время выполнения: %.6f сек.\n", elapsed);
}

static void generate_random_graph(Graph *g) {
    int n = read_int("Количество вершин (2..20): ", 2, MAX_VERTICES);
    int directed = read_int("Тип графа (0 - неориентированный, 1 - ориентированный): ", 0, 1);
    int percent = read_int("Вероятность ребра в процентах (0..100): ", 0, 100);
    int allow_neg = read_int("Разрешить отрицательные веса? (0 - нет, 1 - да): ", 0, 1);
    int i, j, w;

    init_graph(g, n, directed);
    for (i = 0; i < n; ++i) {
        for (j = (directed ? 0 : i + 1); j < n; ++j) {
            if (i == j) continue;
            if (rand() % 100 < percent) {
                if (allow_neg) {
                    w = (rand() % 21) - 10; 
                    if (w == 0) w = 1;
                } else {
                    w = (rand() % 20) + 1; 
                }
                g->adj[i][j] = w;
                if (!directed) g->adj[j][i] = w;
            }
        }
    }
    printf("Случайный взвешенный граф сгенерирован.\n");
}

static int run_tests(void) {
    Graph g;
    BellmanFordResult r;
    int passed = 0;
    int ok;

    printf("\n================ АВТОМАТИЧЕСКИЕ ТЕСТЫ ================\n");

    printf("\n--- Тест 1: ориентированный граф с положительными весами ---");
    init_graph(&g, 4, 1);
    g.adj[0][1] = 4; g.adj[0][2] = 1;
    g.adj[2][1] = 2; g.adj[1][3] = 1; g.adj[2][3] = 5;
    print_graph(&g);
    bellman_ford(&g, 0, &r);
    run_bellman_ford_to(stdout, &g, 1, 0, 0);
    ok = (!r.has_negative_cycle && r.dist[0] == 0 && r.dist[1] == 3 &&
          r.dist[2] == 1 && r.dist[3] == 4);
    printf("Статус теста 1 (ожидается 0, 3, 1, 4): %s\n", ok ? "ПРОЙДЕН" : "НЕ ПРОЙДЕН");
    if (ok) passed++;

    printf("\n--- Тест 2: граф с отрицательными рёбрами без цикла ---");
    create_demo_graph(&g);
    print_graph(&g);
    bellman_ford(&g, 0, &r);
    run_bellman_ford_to(stdout, &g, 1, 0, 0);
    ok = (!r.has_negative_cycle && r.dist[0] == 0 && r.dist[1] == 2 &&
          r.dist[2] == 4 && r.dist[3] == 7 && r.dist[4] == -2);
    printf("Статус теста 2 (ожидается 0, 2, 4, 7, -2): %s\n", ok ? "ПРОЙДЕН" : "НЕ ПРОЙДЕН");
    if (ok) passed++;

    printf("\n--- Тест 3: граф с циклом отрицательного веса ---");
    init_graph(&g, 3, 1);
    g.adj[0][1] = 1; g.adj[1][2] = -3; g.adj[2][0] = 1;
    print_graph(&g);
    bellman_ford(&g, 0, &r);
    run_bellman_ford_to(stdout, &g, 1, 0, 0);
    ok = (r.has_negative_cycle == 1);
    printf("Статус теста 3 (ожидается обнаружение цикла): %s\n", ok ? "ПРОЙДЕН" : "НЕ ПРОЙДЕН");
    if (ok) passed++;

    printf("\n--- Тест 4: граф с недостижимой вершиной ---");
    init_graph(&g, 4, 1);
    g.adj[0][1] = 3; g.adj[1][2] = 2;
    print_graph(&g);
    bellman_ford(&g, 0, &r);
    run_bellman_ford_to(stdout, &g, 1, 0, 0);
    ok = (!r.has_negative_cycle && r.dist[0] == 0 && r.dist[1] == 3 &&
          r.dist[2] == 5 && r.dist[3] == INF);
    printf("Статус теста 4 (ожидается 0, 3, 5, INF): %s\n", ok ? "ПРОЙДЕН" : "НЕ ПРОЙДЕН");
    if (ok) passed++;

    printf("\n======================================================\n");
    printf("Итог тестирования: %d из 4 тестов пройдено.\n", passed);
    return passed == 4;
}

static void show_menu(void) {
    printf("\n==================================================\n");
    printf("   АЛГОРИТМ БЕЛЛМАНА — ФОРДА (КРАТЧАЙШИЕ ПУТИ)\n");
    printf("==================================================\n");
    printf("1. Пример реализации (демонстрационный граф)\n");
    printf("2. Найти кратчайшие пути от начальной вершины\n");
    printf("3. Проверить наличие цикла отрицательного веса\n");
    printf("4. Сгенерировать случайный граф\n");
    printf("5. Загрузить граф из файла\n");
    printf("6. Запустить автоматические тесты\n");
    printf("7. Сохранить результаты программы в файл\n");
    printf("8. Показать текущий граф\n");
    printf("9. Поменять начальную вершину\n");
    printf("0. Выход\n");
    printf("--------------------------------------------------\n");
}

static void save_program_results(const Graph *g, const char *filename, int start_vertex) {
    FILE *f = fopen(filename, "w");
    if (!f) {
        printf("Не удалось создать файл '%s'.\n", filename);
        return;
    }

    fprintf(f, "РЕЗУЛЬТАТЫ РАБОТЫ ПРОГРАММЫ\n");
    fprintf(f, "============================================\n");
    fprintf(f, "Исходный граф:");
    print_graph_to(f, g);
    fprintf(f, "\nРезультат пункта 2. Кратчайшие пути от вершины %d:", start_vertex + 1);
    run_bellman_ford_to(f, g, 1, 0, start_vertex);
    fprintf(f, "\nРезультат пункта 3. Проверка цикла отрицательного веса:");
    run_bellman_ford_to(f, g, 0, 1, start_vertex);

    fclose(f);
    printf("\nРезультаты успешно сохранены в файл '%s'.\n", filename);
}

int main(void) {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    Graph graph;
    int has_graph = 0;
    int choice;
    char filename[256];
    int start_vertex = 0;

    srand((unsigned int)time(NULL));

    while (1) {
        show_menu();
        choice = read_int("Выберите пункт меню: ", 0, 9);

        switch (choice) {
            case 1:
                create_demo_graph(&graph);
                has_graph = 1;
                start_vertex = 0;
                printf("Загружен демонстрационный граф.\n");
                print_graph(&graph);
                run_bellman_ford_to(stdout, &graph, 1, 0, start_vertex);
                break;
            case 2:
                if (!has_graph) printf("Сначала создайте или загрузите граф.\n");
                else run_bellman_ford_to(stdout, &graph, 1, 0, start_vertex);
                break;
            case 3:
                if (!has_graph) printf("Сначала создайте или загрузите граф.\n");
                else run_bellman_ford_to(stdout, &graph, 0, 1, start_vertex);
                break;
            case 4:
                generate_random_graph(&graph);
                has_graph = 1;
                start_vertex = 0;
                print_graph(&graph);
                break;
            case 5:
                if (read_filename("Имя файла (например, input.txt): ", filename, sizeof(filename))) {
                    if (load_graph(filename, &graph)) {
                        has_graph = 1;
                        start_vertex = 0;
                        printf("Граф успешно загружен.\n");
                        print_graph(&graph);
                    }
                }
                break;
            case 6:
                run_tests();
                break;
            case 7:
                if (!has_graph) {
                    printf("Сначала создайте или загрузите граф.\n");
                    break;
                }
                if (read_filename("Введите имя выходного файла: ", filename, sizeof(filename))) {
                    save_program_results(&graph, filename, start_vertex);
                }
                break;
            case 8:
                if (has_graph) print_graph(&graph);
                else printf("Граф ещё не создан.\n");
                break;
            case 9:
                if (!has_graph) {
                    printf("Сначала создайте или загрузите граф.\n");
                    break;
                }
                start_vertex = read_int("Введите номер начальной вершины: ", 1, graph.n) - 1;
                printf("Начальная вершина изменена на %d.\n", start_vertex + 1);
                break;
            case 0:
                printf("Завершение программы.\n");
                return 0;
        }
    }
}