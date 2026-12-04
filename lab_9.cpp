#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>
#include <queue>

typedef struct {
    int N;
    int** mat;
} GraphMat;

typedef struct ListNode {
    int vertex;
    struct ListNode* next;
} ListNode;

typedef struct {
    int N;
    ListNode** array;
} GraphList;

int input(const char* msg, int min, int max) {
    int val;
    while (1) {
        printf("%s", msg);
        if (scanf("%d", &val) == 1 && val >= min && val <= max) return val;
        while (getchar() != '\n');
        printf("Ошибка. Введите число от %d до %d.\n", min, max);
    }
}

void free_mat(GraphMat* g) {
    if (g->mat == NULL) return;
    for (int i = 0; i < g->N; i++) free(g->mat[i]);
    free(g->mat);
    g->mat = NULL;
    g->N = 0;
}

void free_list(GraphList* g) {
    if (g->array == NULL) return;
    for (int i = 0; i < g->N; i++) {
        ListNode* curr = g->array[i];
        while (curr != NULL) {
            ListNode* temp = curr;
            curr = curr->next;
            free(temp);
        }
    }
    free(g->array);
    g->array = NULL;
    g->N = 0;
}

void generate_graph(GraphMat* gMat, GraphList* gList, int N, int p) {
    free_mat(gMat);
    free_list(gList);

    gMat->N = N;
    gMat->mat = (int**)malloc(N * sizeof(int*));
    for (int i = 0; i < N; i++) {
        gMat->mat[i] = (int*)calloc(N, sizeof(int));
    }

    for (int i = 0; i < N; i++) {
        for (int j = i + 1; j < N; j++) {
            if ((rand() % 100) < p) {
                gMat->mat[i][j] = gMat->mat[j][i] = 1;
            }
        }
    }

    // Построение списков смежности
    gList->N = N;
    gList->array = (ListNode**)malloc(N * sizeof(ListNode*));
    for (int i = 0; i < N; i++) {
        gList->array[i] = NULL;
        for (int j = N - 1; j >= 0; j--) {
            if (gMat->mat[i][j] == 1) {
                ListNode* newNode = (ListNode*)malloc(sizeof(ListNode));
                newNode->vertex = j;
                newNode->next = gList->array[i];
                gList->array[i] = newNode;
            }
        }
    }
}

void print_matrix(GraphMat* g) {
    printf("\nМатрица смежности:\n    ");
    for (int j = 0; j < g->N; j++) printf("%3d", j + 1);
    for (int i = 0; i < g->N; i++) {
        printf("\n%3d ", i + 1);
        for (int j = 0; j < g->N; j++) printf("%3d", g->mat[i][j]);
    }
    printf("\n");
}

void print_list(GraphList* g) {
    printf("\nСписки смежности:\n");
    for (int i = 0; i < g->N; i++) {
        printf("%d: ", i + 1);
        ListNode* curr = g->array[i];
        if (curr == NULL) printf("нет соседей");
        while (curr != NULL) {
            printf("%d%s", curr->vertex + 1, (curr->next != NULL) ? " -> " : "");
            curr = curr->next;
        }
        printf("\n");
    }
}

void print_dist(int start, int* dist, int N) {
    printf("Вектор расстояний DIST от вершины %d:\n", start + 1);
    for (int i = 0; i < N; i++) {
        if (dist[i] == -1)
            printf("До %d: нет пути\n", i + 1);
        else
            printf("До %d: %d\n", i + 1, dist[i]);
    }
}

// Поиск расстояний BFSD
void bfsd_mat(GraphMat* g, int start, int* dist, int show) {
    for (int i = 0; i < g->N; i++) dist[i] = -1;

    std::queue<int> Q;
    Q.push(start);
    dist[start] = 0;

    if (show) printf("\nПорядок извлечения из очереди: ");

    while (!Q.empty()) {
        int v = Q.front();
        Q.pop();
        if (show) printf("%d ", v + 1);

        for (int i = 0; i < g->N; i++) {
            if (g->mat[v][i] == 1 && dist[i] == -1) {
                Q.push(i);
                dist[i] = dist[v] + 1;
            }
        }
    }

    if (show) {
        printf("\n");
        print_dist(start, dist, g->N);
    }
}

// Поиск расстояний BFSD списки смежности
void bfsd_list(GraphList* g, int start, int* dist, int show) {
    for (int i = 0; i < g->N; i++) dist[i] = -1;

    std::queue<int> Q;
    Q.push(start);
    dist[start] = 0;

    if (show) printf("\nПорядок извлечения из очереди: ");

    while (!Q.empty()) {
        int v = Q.front();
        Q.pop();
        if (show) printf("%d ", v + 1);

        ListNode* curr = g->array[v];
        while (curr != NULL) {
            int i = curr->vertex;
            if (dist[i] == -1) {
                Q.push(i);
                dist[i] = dist[v] + 1;
            }
            curr = curr->next;
        }
    }

    if (show) {
        printf("\n");
        print_dist(start, dist, g->N);
    }
}

// Рекурсивный DFS для поиска кратчайших расстояний
void dfs_dist_mat_rec(GraphMat* g, int v, int cur_dist, int* dist) {
    for (int i = 0; i < g->N; i++) {
        if (g->mat[v][i] == 1) {
            int next_dist = cur_dist + 1;
            if (dist[i] == -1 || next_dist < dist[i]) {
                dist[i] = next_dist;
                dfs_dist_mat_rec(g, i, next_dist, dist);
            }
        }
    }
}

void dfs_dist_mat(GraphMat* g, int start, int* dist, int show) {
    for (int i = 0; i < g->N; i++) dist[i] = -1;
    dist[start] = 0;
    dfs_dist_mat_rec(g, start, 0, dist);
    if (show) {
        printf("\n");
        print_dist(start, dist, g->N);
    }
}

void dfs_dist_list_rec(GraphList* g, int v, int cur_dist, int* dist) {
    ListNode* curr = g->array[v];
    while (curr != NULL) {
        int i = curr->vertex;
        int next_dist = cur_dist + 1;
        if (dist[i] == -1 || next_dist < dist[i]) {
            dist[i] = next_dist;
            dfs_dist_list_rec(g, i, next_dist, dist);
        }
        curr = curr->next;
    }
}

void dfs_dist_list(GraphList* g, int start, int* dist, int show) {
    for (int i = 0; i < g->N; i++) dist[i] = -1;
    dist[start] = 0;
    dfs_dist_list_rec(g, start, 0, dist);
    if (show) {
        printf("\n");
        print_dist(start, dist, g->N);
    }
}


void print_dist_matrix_bfs(GraphMat* g) {
    int* row = (int*)malloc(g->N * sizeof(int));
    printf("\nМатрица расстояний (обход в ширину):\n    ");
    for (int j = 0; j < g->N; j++) printf("%3d", j + 1);
    for (int i = 0; i < g->N; i++) {
        bfsd_mat(g, i, row, 0);
        printf("\n%3d ", i + 1);
        for (int j = 0; j < g->N; j++) printf("%3d", row[j]);
    }
    printf("\n");
    free(row);
}


void print_dist_matrix_dfs(GraphMat* g) {
    int* row = (int*)malloc(g->N * sizeof(int));
    printf("\nМатрица расстояний (обход в глубину):\n    ");
    for (int j = 0; j < g->N; j++) printf("%3d", j + 1);
    for (int i = 0; i < g->N; i++) {
        dfs_dist_mat(g, i, row, 0);
        printf("\n%3d ", i + 1);
        for (int j = 0; j < g->N; j++) printf("%3d", row[j]);
    }
    printf("\n");
    free(row);
}

void compare_time(int p) {
    int sizes[] = { 100, 300, 500, 800, 1000 };
    int num_tests = sizeof(sizes) / sizeof(sizes[0]);

    printf("\nСравнение времени поиска расстояний (вероятность %d%%):\n", p);
    printf("+--------+-----------------+-----------------+-----------------+-----------------+\n");
    printf("| Вершин | BFS матр. (мс)  | BFS спис. (мс)  | DFS матр. (мс)  | DFS спис. (мс)  |\n");
    printf("+--------+-----------------+-----------------+-----------------+-----------------+\n");

    for (int t = 0; t < num_tests; t++) {
        int N = sizes[t];
        GraphMat tMat = { 0, NULL };
        GraphList tList = { 0, NULL };
        generate_graph(&tMat, &tList, N, p);
        int* dist = (int*)malloc(N * sizeof(int));

        clock_t a1 = clock();
        bfsd_mat(&tMat, 0, dist, 0);
        clock_t a2 = clock();
        double t_bfs_mat = (double)(a2 - a1) * 1000.0 / CLOCKS_PER_SEC;

        clock_t b1 = clock();
        bfsd_list(&tList, 0, dist, 0);
        clock_t b2 = clock();
        double t_bfs_list = (double)(b2 - b1) * 1000.0 / CLOCKS_PER_SEC;

        clock_t c1 = clock();
        dfs_dist_mat(&tMat, 0, dist, 0);
        clock_t c2 = clock();
        double t_dfs_mat = (double)(c2 - c1) * 1000.0 / CLOCKS_PER_SEC;

        clock_t d1 = clock();
        dfs_dist_list(&tList, 0, dist, 0);
        clock_t d2 = clock();
        double t_dfs_list = (double)(d2 - d1) * 1000.0 / CLOCKS_PER_SEC;

        printf("| %6d | %15.3f | %15.3f | %15.3f | %15.3f |\n",
               N, t_bfs_mat, t_bfs_list, t_dfs_mat, t_dfs_list);

        free(dist);
        free_list(&tList);
        free_mat(&tMat);
    }
    printf("+--------+-----------------+-----------------+-----------------+-----------------+\n");
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    srand((unsigned)time(NULL));

    GraphMat gMat = { 0, NULL };
    GraphList gList = { 0, NULL };
    int p = 35;

    while (1) {
        printf("\n========== ЛАБОРАТОРНАЯ РАБОТА №9 ==========\n");
        printf("1. Сгенерировать граф\n");
        printf("2. Вывести матрицу смежности\n");
        printf("3. Вывести списки смежности\n");
        printf("4. Расстояния BFSD по матрице (queue)\n");
        printf("5. Расстояния BFSD по спискам смежности\n");
        printf("6. Расстояния через DFS по матрице\n");
        printf("7. Расстояния через DFS по спискам смежности\n");
        printf("8. Матрица расстояний по матрице (ширина)\n");
        printf("9. Матрица расстояний по матрице (глубина)\n");
        printf("10. Сравнить время работы BFS и DFS\n");
        printf("11. Изменить вероятность ребра\n");
        printf("0. Выход\n");

        int choice = input("Выберите пункт: ", 0, 11);

        if (choice == 0) {
            free_mat(&gMat);
            free_list(&gList);
            break;
        }

        if (choice == 1) {
            int N = input("Количество вершин (1-100): ", 1, 100);
            generate_graph(&gMat, &gList, N, p);
            print_matrix(&gMat);
            continue;
        }

        if (gMat.N == 0 && choice >= 2 && choice <= 9) {
            printf("Сначала сгенерируйте граф (пункт 1)!\n");
            continue;
        }

        switch (choice) {
            case 2:
                print_matrix(&gMat);
                break;

            case 3:
                print_list(&gList);
                break;

            case 4: {
                int start = input("Исходная вершина (1-N): ", 1, gMat.N) - 1;
                int* dist = (int*)malloc(gMat.N * sizeof(int));
                bfsd_mat(&gMat, start, dist, 1);
                free(dist);
                break;
            }

            case 5: {
                int start = input("Исходная вершина (1-N): ", 1, gList.N) - 1;
                int* dist = (int*)malloc(gList.N * sizeof(int));
                bfsd_list(&gList, start, dist, 1);
                free(dist);
                break;
            }

            case 6: {
                int start = input("Исходная вершина (1-N): ", 1, gMat.N) - 1;
                int* dist = (int*)malloc(gMat.N * sizeof(int));
                dfs_dist_mat(&gMat, start, dist, 1);
                free(dist);
                break;
            }

            case 7: {
                int start = input("Исходная вершина (1-N): ", 1, gList.N) - 1;
                int* dist = (int*)malloc(gList.N * sizeof(int));
                dfs_dist_list(&gList, start, dist, 1);
                free(dist);
                break;
            }

            case 8:
                print_dist_matrix_bfs(&gMat);
                break;

            case 9:
                print_dist_matrix_dfs(&gMat);
                break;

            case 10:
                compare_time(p);
                break;

            case 11:
                p = input("Вероятность ребра (0-100): ", 0, 100);
                break;
        }
    }
    return 0;
}