#include "server.h"
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define INVALID_SOCKET_VALUE INVALID_SOCKET
#define CLOSESOCK closesocket
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int socket_t;
#define CLOSESOCK close
#define INVALID_SOCKET_VALUE (-1)
#endif

#define REQUEST_CAP 65536
#define RESPONSE_CAP 1048576
static char response[RESPONSE_CAP];
static size_t used;
static void append(const char *s){if(!s)return;size_t n=strlen(s);if(used+n<sizeof(response)){memcpy(response+used,s,n);used+=n;response[used]=0;}}
static void fmt(const char *f,...){char b[4096];va_list a;va_start(a,f);vsnprintf(b,sizeof(b),f,a);va_end(a);append(b);}
static void quoted(const char*s){append("\"");for(;s&&*s;s++){unsigned char c=(unsigned char)*s;if(c=='"'||c=='\\'){char b[3]={'\\',(char)c,0};append(b);}else if(c<32)append(" ");else{char b[2]={(char)c,0};append(b);}}append("\"");}
static void user_json(const Graph*g,int id){fmt("{\"id\":%d,\"name\":",id);quoted(g->users[id].name);append("}");}
static int int_field(const char*body,const char*key,int*value){char pattern[64];snprintf(pattern,sizeof(pattern),"\"%s\"",key);const char*p=strstr(body,pattern);if(!p)return 0;p=strchr(p,':');if(!p)return 0;p++;while(isspace((unsigned char)*p))p++;char*end;long n=strtol(p,&end,10);if(end==p)return 0;*value=(int)n;return 1;}
static int string_field(const char*body,const char*key,char*out,size_t cap){char pattern[64];snprintf(pattern,sizeof(pattern),"\"%s\"",key);const char*p=strstr(body,pattern);if(!p)return 0;p=strchr(p,':');if(!p)return 0;p++;while(isspace((unsigned char)*p))p++;if(*p!='\"')return 0;p++;size_t n=0;while(*p&&*p!='\"'&&n+1<cap){if(*p=='\\'&&p[1])p++;out[n++]=*p++;}out[n]=0;return *p=='\"';}
static void edge(int u,int v){fmt("{\"from\":%d,\"to\":%d}",u,v);}
static const char* cors_origin(void){const char*e=getenv("CORS_ORIGIN");return (e&&*e)?e:"https://dsa-clau.vercel.app";}
static void json_response(socket_t client,int status,const char*body){char h[512];int n=(int)strlen(body);snprintf(h,sizeof(h),"HTTP/1.1 %d %s\r\nContent-Type: application/json; charset=utf-8\r\nAccess-Control-Allow-Origin: %s\r\nVary: Origin\r\nAccess-Control-Allow-Methods: GET, POST, DELETE, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",status,status==200?"OK":status==201?"Created":status==400?"Bad Request":status==404?"Not Found":"Conflict",cors_origin(),n);send(client,h,(int)strlen(h),0);send(client,body,n,0);}
static void error_response(socket_t c,int code,const char*message){used=0;append("{\"error\":");quoted(message);append("}");json_response(c,code,response);}
static int route_id(const char*path,const char*marker,int*first,int*second){const char*p=strstr(path,marker);if(!p)return 0;p+=strlen(marker);char*end;long a=strtol(p,&end,10);if(end==p)return 0;*first=(int)a;if(second){const char*q=strstr(end,"/within/");if(!q)q=strstr(end,"/connected/");if(!q)return 0;q=strchr(q,'/');q++;if(*q=='w'){q+=7;}else q+=10;long b=strtol(q,&end,10);if(end==q)return 0;*second=(int)b;}return 1;}
static const char*content_type(const char*path){const char*dot=strrchr(path,'.');if(!dot)return "application/octet-stream";if(!strcmp(dot,".html"))return "text/html; charset=utf-8";if(!strcmp(dot,".js"))return "application/javascript";if(!strcmp(dot,".css"))return "text/css";return "application/octet-stream";}
static void serve_file(socket_t c,const char*root,const char*path){char full[1024];snprintf(full,sizeof(full),"%s/%s",root,path);FILE*f=fopen(full,"rb");if(!f){json_response(c,404,"{\"error\":\"not found\"}");return;}fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);char*data=malloc((size_t)n+1);if(!data){fclose(f);json_response(c,500,"{}");return;}size_t got=fread(data,1,(size_t)n,f);fclose(f);char h[256];snprintf(h,sizeof(h),"HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n",content_type(path),got);send(c,h,(int)strlen(h),0);send(c,data,(int)got,0);free(data);}
static void handle(socket_t c,Graph*g,const char*root,char*request){char*line=strstr(request,"\r\n");if(!line)return;*line=0;char method[8],path[512];if(sscanf(request,"%7s %511s",method,path)!=2)return;char*body=strstr(line+2,"\r\n\r\n");body=body?body+4:"";char*query=strchr(path,'?');if(query)*query=0;
    if(!strcmp(method,"OPTIONS")){json_response(c,200,"{}");return;}
    if(strcmp(method,"GET")&&strcmp(method,"POST")&&strcmp(method,"DELETE")){error_response(c,400,"unsupported method");return;}
    used=0;
    if(!strcmp(method,"GET")&&!strcmp(path,"/api/social")){append("{\"name\":\"FriendSpace\",\"users\":[");for(int i=0;i<g->user_count;i++){if(i)append(",");user_json(g,i);}append("],\"friendships\":[");int first=1;for(int u=0;u<g->user_count;u++)for(int j=0;j<g->degree[u];j++){int v=g->adj[u][j].to;if(u<v){if(!first)append(",");edge(u,v);first=0;}}append("]}");json_response(c,200,response);return;}
    if(!strcmp(method,"GET")&&!strcmp(path,"/api/health")){fmt("{\"status\":\"ok\",\"users\":%d,\"friendships\":%d}",g->user_count,graph_edge_count(g));json_response(c,200,response);return;}
    if(!strcmp(method,"POST")&&!strcmp(path,"/api/social/users")){char name[256];if(!string_field(body,"name",name,sizeof(name))){error_response(c,400,"provide a JSON body with a name");return;}if(!*name||strlen(name)>80){error_response(c,400,"name must be 1 to 80 characters");return;}if(graph_find_user(g,name)>=0){error_response(c,409,"a user with that name already exists");return;}int id=graph_add_user(g,name);if(id<0){error_response(c,500,"could not create user");return;}user_json(g,id);json_response(c,201,response);return;}
    if(!strcmp(method,"POST")&&!strcmp(path,"/api/social/friendships")){int a,b;if(!int_field(body,"user1",&a)||!int_field(body,"user2",&b)){error_response(c,400,"provide integer user1 and user2 ids");return;}if(a<0||b<0||a>=g->user_count||b>=g->user_count||a==b){error_response(c,400,"choose two different valid users");return;}for(int i=0;i<g->degree[a];i++)if(g->adj[a][i].to==b){error_response(c,409,"friendship already exists");return;}if(!graph_add_friendship(g,a,b)){error_response(c,500,"could not add friendship");return;}fmt("{\"from\":%d,\"to\":%d}",a,b);json_response(c,201,response);return;}
    if(!strcmp(method,"DELETE")&&!strcmp(path,"/api/social/friendships")){int a,b;if(!int_field(body,"user1",&a)||!int_field(body,"user2",&b)){error_response(c,400,"provide integer user1 and user2 ids");return;}if(!graph_remove_friendship(g,a,b)){error_response(c,404,"friendship not found");return;}fmt("{\"from\":%d,\"to\":%d,\"removed\":true}",a,b);json_response(c,200,response);return;}
    const char*friend_prefix="/api/social/friendships/";
    if(!strcmp(method,"DELETE")&&!strncmp(path,friend_prefix,strlen(friend_prefix))){
        char*end1;long a=strtol(path+strlen(friend_prefix),&end1,10);
        if(end1==path+strlen(friend_prefix)||*end1!='/'||a<0||a>=g->user_count){error_response(c,400,"invalid user id");return;}
        char*end2;long b=strtol(end1+1,&end2,10);
        if(end2==end1+1||*end2||b<0||b>=g->user_count||a==b){error_response(c,400,"choose two different valid users");return;}
        if(!graph_remove_friendship(g,(int)a,(int)b)){error_response(c,404,"friendship not found");return;}
        fmt("{\"from\":%ld,\"to\":%ld,\"removed\":true}",a,b);json_response(c,200,response);return;
    }
    const char*user_prefix="/api/social/users/";
    if(!strcmp(method,"DELETE")&&!strncmp(path,user_prefix,strlen(user_prefix))){const char*rest=path+strlen(user_prefix);char*end;long uid=strtol(rest,&end,10);if(end==rest||*end){error_response(c,400,"invalid user id");return;}if(!graph_remove_user(g,(int)uid)){error_response(c,404,"user not found");return;}fmt("{\"removed\":%ld}",uid);json_response(c,200,response);return;}
    int id=-1;
    if(!strcmp(method,"GET")&&route_id(path,"/api/social/users/",&id,NULL)){
        const char*prefix="/api/social/users/";const char*rest=path+strlen(prefix);char*end;strtol(rest,&end,10);if(!strcmp(end,"/friends")){if(id<0||id>=g->user_count){error_response(c,404,"user not found");return;}fmt("{\"user\":%d,\"friends\":[",id);for(int i=0;i<g->degree[id];i++){if(i)append(",");user_json(g,g->adj[id][i].to);}append("]}");json_response(c,200,response);return;}
        int hops;if(sscanf(end,"/within/%d",&hops)==1){if(id<0||id>=g->user_count||hops<0||hops>1000){error_response(c,400,"invalid user or hop distance");return;}Reach*r=NULL;int n=graph_bfs(g,id,hops,&r);fmt("{\"user\":%d,\"max_distance\":%d,\"reachable\":[",id,hops);for(int i=0;i<n;i++){if(i)append(",");fmt("{\"id\":%d,\"name\":",r[i].user_id);quoted(g->users[r[i].user_id].name);fmt(",\"distance\":%d}",r[i].distance);}append("]}");free(r);json_response(c,200,response);return;}
        int target;if(sscanf(end,"/connected/%d",&target)==1){if(id<0||id>=g->user_count||target<0||target>=g->user_count){error_response(c,404,"user not found");return;}fmt("{\"user1\":%d,\"user2\":%d,\"connected\":%s}",id,target,graph_connected(g,id,target)?"true":"false");json_response(c,200,response);return;}
    }
    if(!strcmp(method,"GET")&&!strcmp(path,"/api/social/groups")){Groups groups=graph_dfs_groups(g);append("{\"groups\":[");for(int i=0;i<groups.count;i++){if(i)append(",");append("[");for(int j=0;j<groups.sizes[i];j++){if(j)append(",");fmt("%d",groups.members[i][j]);}append("]");}append("]}");groups_free(&groups);json_response(c,200,response);return;}
    if(!strcmp(method,"GET")&&root&&*root){if(!strcmp(path,"/")){serve_file(c,root,"index.html");return;}if(strstr(path,"..")){error_response(c,404,"not found");return;}serve_file(c,root,path+1);return;}
    error_response(c,404,"not found");
}
int server_run(Graph*g,int port,const char*root){
#ifdef _WIN32
    WSADATA data;if(WSAStartup(MAKEWORD(2,2),&data)!=0)return 1;
#endif
    socket_t s=socket(AF_INET,SOCK_STREAM,0);if(s==INVALID_SOCKET_VALUE)return 1;int yes=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(const char*)&yes,sizeof(yes));struct sockaddr_in a;memset(&a,0,sizeof(a));a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_ANY);a.sin_port=htons((unsigned short)port);if(bind(s,(struct sockaddr*)&a,sizeof(a))<0||listen(s,16)<0){CLOSESOCK(s);return 1;}printf("FriendSpace | %d users, %d friendships\nOpen -> http://localhost:%d/\nPress Ctrl+C to stop.\n",g->user_count,graph_edge_count(g),port);
    for(;;){socket_t c=accept(s,NULL,NULL);if(c==INVALID_SOCKET_VALUE)continue;char req[REQUEST_CAP];int n=recv(c,req,sizeof(req)-1,0);if(n>0){req[n]=0;handle(c,g,root,req);}CLOSESOCK(c);}
}
