/* FriendSpace graph demo - single C file, no libraries needed.
   Compile: gcc -std=c11 graph_demo.c -o graph_demo
   Run:     ./graph_demo   (or paste into an online C compiler) */

#include <stdio.h>
#include <string.h>

#define MAX_USERS 32
#define MAX_HOPS 1000

static char users[MAX_USERS][80];
static int user_count = 0;

static int adj[MAX_USERS][MAX_USERS];
static int degree[MAX_USERS];

static int add_user(const char *name) {
    if (user_count >= MAX_USERS) return -1;
    strncpy(users[user_count], name, sizeof(users[0]) - 1);
    users[user_count][sizeof(users[0]) - 1] = '\0';
    return user_count++;
}

static void add_friendship(int a, int b) {
    adj[a][degree[a]++] = b;
    adj[b][degree[b]++] = a;
}

/* BFS: shortest distance from start to every reachable user. */
static void bfs(int start, int hops) {
    int dist[MAX_USERS];
    int queue[MAX_USERS];
    int head = 0, tail = 0;

    for (int i = 0; i < user_count; i++) dist[i] = -1;

    dist[start] = 0;
    queue[tail++] = start;

    while (head < tail) {
        int u = queue[head++];
        if (dist[u] >= hops) continue;
        for (int i = 0; i < degree[u]; i++) {
            int v = adj[u][i];
            if (dist[v] != -1) continue;
            dist[v] = dist[u] + 1;
            queue[tail++] = v;
        }
    }

    printf("BFS from %s within %d hops:\n", users[start], hops);
    for (int i = 0; i < user_count; i++) {
        if (i == start || dist[i] == -1) continue;
        printf("  %s (distance %d)\n", users[i], dist[i]);
    }
}

/* Find one shortest path from start to target using BFS parents. */
static void find_path(int start, int target) {
    int parent[MAX_USERS];
    int queue[MAX_USERS];
    int head = 0, tail = 0;

    if (start == target) {
        printf("Path: %s\n", users[start]);
        return;
    }

    for (int i = 0; i < user_count; i++) parent[i] = -1;
    parent[start] = start;
    queue[tail++] = start;

    while (head < tail) {
        int u = queue[head++];
        for (int i = 0; i < degree[u]; i++) {
            int v = adj[u][i];
            if (parent[v] != -1) continue;
            parent[v] = u;
            queue[tail++] = v;
            if (v == target) {
                head = tail; /* stop */
                break;
            }
        }
    }

    if (parent[target] == -1) {
        printf("No path from %s to %s\n", users[start], users[target]);
        return;
    }

    int path[MAX_USERS];
    int len = 0;
    for (int cur = target; ; cur = parent[cur]) {
        path[len++] = cur;
        if (cur == start) break;
    }

    printf("Path from %s to %s:", users[start], users[target]);
    for (int i = len - 1; i >= 0; i--) {
        printf(" %s%s", users[path[i]], i > 0 ? " ->" : "");
    }
    printf("\n");
}

/* DFS: list connected groups with a stack. */
static void print_groups(void) {
    int visited[MAX_USERS] = {0};
    int group = 1;
    printf("Connected groups:\n");
    for (int i = 0; i < user_count; i++) {
        if (!visited[i]) {
            printf("  Group %d:", group++);
            int stack[MAX_USERS], top = 0;
            stack[top++] = i;
            visited[i] = 1;
            while (top > 0) {
                int u = stack[--top];
                printf(" %s", users[u]);
                for (int j = 0; j < degree[u]; j++) {
                    int v = adj[u][j];
                    if (!visited[v]) {
                        visited[v] = 1;
                        stack[top++] = v;
                    }
                }
            }
            printf("\n");
        }
    }
}

int main(void) {
    add_user("Avery Chen");
    add_user("Jordan Lee");
    add_user("Maya Patel");
    add_user("Noah Williams");

    add_friendship(0, 1);
    add_friendship(0, 2);
    add_friendship(1, 3);

    printf("People:\n");
    for (int i = 0; i < user_count; i++) {
        printf("  %d: %s\n", i, users[i]);
    }
    printf("\nFriendships:\n");
    for (int u = 0; u < user_count; u++) {
        for (int i = 0; i < degree[u]; i++) {
            int v = adj[u][i];
            if (u < v) printf("  %s - %s\n", users[u], users[v]);
        }
    }
    printf("\n");

    bfs(0, 1);
    printf("\n");
    bfs(0, 2);
    printf("\n");
    find_path(0, 3);
    printf("\n");
    print_groups();

    return 0;
}
