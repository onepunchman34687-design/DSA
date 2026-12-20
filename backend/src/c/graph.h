#ifndef FRIENDSPACE_GRAPH_H
#define FRIENDSPACE_GRAPH_H

typedef struct { int id; char *name; } User;
typedef struct { int to; } FriendEdge;
typedef struct { User *users; int user_count, user_capacity; FriendEdge **adj; int *degree, *edge_capacity; } Graph;
typedef struct { int user_id, distance; } Reach;
typedef struct { int **members; int *sizes; int count; } Groups;

void graph_init(Graph *g);
void graph_free(Graph *g);
int graph_add_user(Graph *g, const char *name);
int graph_find_user(const Graph *g, const char *name);
int graph_add_friendship(Graph *g, int a, int b);
int graph_remove_friendship(Graph *g, int a, int b);
int graph_remove_user(Graph *g, int id);
int graph_edge_count(const Graph *g);
int graph_bfs(const Graph *g, int start, int max_hops, Reach **out);
Groups graph_dfs_groups(const Graph *g);
void groups_free(Groups *groups);
int graph_connected(const Graph *g, int from, int to);

#endif
