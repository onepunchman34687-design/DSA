#include "graph.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static char *copy_string(const char *s){size_t n=strlen(s)+1;char *p=malloc(n);if(p)memcpy(p,s,n);return p;}

void graph_init(Graph *g) { memset(g, 0, sizeof(*g)); }
void graph_free(Graph *g) {
    for (int i=0;i<g->user_count;i++) { free(g->users[i].name); free(g->adj[i]); }
    free(g->users); free(g->adj); free(g->degree); free(g->edge_capacity); memset(g,0,sizeof(*g));
}
int graph_add_user(Graph *g, const char *name) {
    if (!name || !*name || strlen(name)>80 || graph_find_user(g,name)>=0) return -1;
    if (g->user_count==g->user_capacity) {
        int cap=g->user_capacity?g->user_capacity*2:16;
        User *users=malloc((size_t)cap*sizeof(*users));
        FriendEdge **adj=malloc((size_t)cap*sizeof(*adj));
        int *degree=malloc((size_t)cap*sizeof(*degree));
        int *ecap=malloc((size_t)cap*sizeof(*ecap));
        if(!users||!adj||!degree||!ecap) { free(users);free(adj);free(degree);free(ecap); return -1; }
        if(g->user_count){memcpy(users,g->users,(size_t)g->user_count*sizeof(*users));memcpy(adj,g->adj,(size_t)g->user_count*sizeof(*adj));memcpy(degree,g->degree,(size_t)g->user_count*sizeof(*degree));memcpy(ecap,g->edge_capacity,(size_t)g->user_count*sizeof(*ecap));}
        free(g->users);free(g->adj);free(g->degree);free(g->edge_capacity);
        g->users=users;g->adj=adj;g->degree=degree;g->edge_capacity=ecap;
        for(int i=g->user_capacity;i<cap;i++){g->adj[i]=NULL;g->degree[i]=0;g->edge_capacity[i]=0;}
        g->user_capacity=cap;
    }
    int id=g->user_count;
    g->users[id].name=copy_string(name);
    if(!g->users[id].name)return -1;
    g->users[id].id=id;g->user_count++;
    return id;
}
int graph_find_user(const Graph *g,const char *name) {
    for(int i=0;i<g->user_count;i++){const unsigned char *a=(const unsigned char*)g->users[i].name,*b=(const unsigned char*)name;while(*a&&*b&&tolower(*a)==tolower(*b)){a++;b++;}if(!*a&&!*b)return i;} return -1;
}
static int add_directed(Graph *g,int a,int b){
    if(g->degree[a]==g->edge_capacity[a]){int c=g->edge_capacity[a]?g->edge_capacity[a]*2:4;FriendEdge *p=realloc(g->adj[a],(size_t)c*sizeof(*p));if(!p)return 0;g->adj[a]=p;g->edge_capacity[a]=c;}
    g->adj[a][g->degree[a]++].to=b;return 1;
}
int graph_add_friendship(Graph *g,int a,int b){
    if(a<0||b<0||a>=g->user_count||b>=g->user_count||a==b)return 0;
    for(int i=0;i<g->degree[a];i++)if(g->adj[a][i].to==b)return 0;
    if(!add_directed(g,a,b))return 0;
    if(!add_directed(g,b,a)){g->degree[a]--;return 0;}
    return 1;
}
int graph_remove_friendship(Graph *g,int a,int b){
    if(a<0||b<0||a>=g->user_count||b>=g->user_count||a==b)return 0;
    int removed=0;
    for(int x=0;x<2;x++){
        int from=x?b:a,to=x?a:b;
        for(int j=0;j<g->degree[from];j++)if(g->adj[from][j].to==to){g->adj[from][j]=g->adj[from][g->degree[from]-1];g->degree[from]--;removed=1;break;}
    }
    return removed;
}
int graph_remove_user(Graph *g,int id){
    if(id<0||id>=g->user_count)return 0;
    free(g->users[id].name);free(g->adj[id]);
    for(int i=id;i<g->user_count-1;i++){g->users[i]=g->users[i+1];g->adj[i]=g->adj[i+1];g->degree[i]=g->degree[i+1];g->edge_capacity[i]=g->edge_capacity[i+1];}
    g->user_count--;
    for(int u=0;u<g->user_count;u++){
        g->users[u].id=u;
        int j=0;
        while(j<g->degree[u]){
            int v=g->adj[u][j].to;
            if(v==id){g->adj[u][j]=g->adj[u][g->degree[u]-1];g->degree[u]--;continue;}
            if(v>id)g->adj[u][j].to=v-1;
            j++;
        }
    }
    return 1;
}
int graph_edge_count(const Graph*g){int n=0;for(int i=0;i<g->user_count;i++)n+=g->degree[i];return n/2;}
int graph_bfs(const Graph*g,int start,int hops,Reach **out){
    *out=NULL;if(start<0||start>=g->user_count||hops<0)return 0;
    int n=g->user_count,*dist=malloc((size_t)n*sizeof(int)),*q=malloc((size_t)n*sizeof(int));Reach*r=malloc((size_t)n*sizeof(Reach));if(!dist||!q||!r){free(dist);free(q);free(r);return 0;}
    for(int i=0;i<n;i++)dist[i]=-1;
    int head=0,tail=0,count=0;dist[start]=0;q[tail++]=start;
    while(head<tail){int u=q[head++];if(dist[u]>=hops)continue;for(int i=0;i<g->degree[u];i++){int v=g->adj[u][i].to;if(dist[v]>=0)continue;dist[v]=dist[u]+1;q[tail++]=v;r[count++]=(Reach){v,dist[v]};}}
    for(int i=0;i<count;i++)for(int j=i+1;j<count;j++)if(r[j].distance<r[i].distance||(r[j].distance==r[i].distance&&r[j].user_id<r[i].user_id)){Reach x=r[i];r[i]=r[j];r[j]=x;}
    free(dist);free(q);*out=r;return count;
}
Groups graph_dfs_groups(const Graph*g){
    Groups out={0};int n=g->user_count,*stack=malloc((size_t)n*sizeof(int)),*visited=calloc((size_t)n,sizeof(int));out.members=calloc((size_t)n,sizeof(int*));out.sizes=calloc((size_t)n,sizeof(int));if(!stack||!visited||!out.members||!out.sizes){free(stack);free(visited);groups_free(&out);return out;}
    for(int s=0;s<n;s++)if(!visited[s]){int top=0;stack[top++]=s;visited[s]=1;int *members=malloc((size_t)n*sizeof(int));if(!members)continue;while(top){int u=stack[--top];members[out.sizes[out.count]++]=u;for(int j=0;j<g->degree[u];j++){int v=g->adj[u][j].to;if(!visited[v]){visited[v]=1;stack[top++]=v;}}}out.members[out.count++]=members;}
    free(stack);free(visited);return out;
}
void groups_free(Groups*g){if(g->members)for(int i=0;i<g->count;i++)free(g->members[i]);free(g->members);free(g->sizes);memset(g,0,sizeof(*g));}
int graph_connected(const Graph*g,int from,int to){if(from<0||to<0||from>=g->user_count||to>=g->user_count)return 0;int *stack=malloc((size_t)g->user_count*sizeof(int)),*seen=calloc((size_t)g->user_count,sizeof(int));if(!stack||!seen){free(stack);free(seen);return 0;}int top=0,found=0;stack[top++]=from;seen[from]=1;while(top){int u=stack[--top];if(u==to){found=1;break;}for(int i=0;i<g->degree[u];i++){int v=g->adj[u][i].to;if(!seen[v]){seen[v]=1;stack[top++]=v;}}}free(stack);free(seen);return found;}
