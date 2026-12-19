#include "graph.h"
#include "server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int add_seed_user(Graph *g,const char *name){return graph_add_user(g,name);}
int main(int argc,char **argv){
    int port=8080;if(argc>1){char *end;long n=strtol(argv[1],&end,10);if(*end||n<1||n>65535){fprintf(stderr,"usage: %s [port]\n",argv[0]);return 1;}port=(int)n;}else{const char *env=getenv("PORT");if(env&&*env){char *end;long n=strtol(env,&end,10);if(!*end&&n>=1&&n<=65535)port=(int)n;}}
    Graph g;graph_init(&g);
    const char *names[]={"Avery Chen","Jordan Lee","Maya Patel","Noah Williams"};
    for(size_t i=0;i<sizeof(names)/sizeof(names[0]);i++)if(add_seed_user(&g,names[i])<0){graph_free(&g);return 1;}
    const int edges[][2]={{0,1},{0,2},{1,3}};
    for(size_t i=0;i<sizeof(edges)/sizeof(edges[0]);i++)if(!graph_add_friendship(&g,edges[i][0],edges[i][1])){graph_free(&g);return 1;}
    const char *root="../frontend-react/dist";FILE*f=fopen("../frontend-react/dist/index.html","rb");if(!f){root="frontend-react/dist";f=fopen("frontend-react/dist/index.html","rb");}if(f)fclose(f);else root="";
    int result=server_run(&g,port,root);graph_free(&g);return result;
}
