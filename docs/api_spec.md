# FriendSpace API

Base URL: `http://localhost:8080`. Responses use JSON.

| Method | Path | Purpose |
|---|---|---|
| `GET` | `/api/social` | List users and undirected friendship edges. |
| `GET` | `/api/health` | Return user and friendship counts. |
| `POST` | `/api/social/users` | Create a user: `{"name":"Sam Lee"}`. |
| `POST` | `/api/social/friendships` | Connect two users: `{"user1":0,"user2":1}`. |
| `GET` | `/api/social/users/{id}/friends` | List direct friends. |
| `GET` | `/api/social/users/{id}/within/{hops}` | BFS users within the specified number of hops, with shortest distances. |
| `GET` | `/api/social/users/{id}/connected/{otherId}` | DFS reachability check for two users. |
| `GET` | `/api/social/groups` | DFS connected components. |

The app starts with sample users and connections. New users and connections last for the current server session. The backend is written in C; it uses a hand-built HTTP/JSON layer and the graph is an adjacency list.
