# FriendSpace — Social Network Graph

A simple social-network app with a **C backend**. Start with a small sample network, then add people and friendships or explore connections as needed.

## Features

- View a small sample friendship graph.
- Add users and two-way friendship connections.
- List a selected user's direct friends.
- Use BFS to find users within a chosen number of friendship hops.
- Use DFS to explore connected groups and check whether two users are connected.

## Run locally

First build the updated web interface (run from the project folder):

```sh
cd frontend-react
npm install
npm run build
```

Then, from **MSYS2 UCRT64**, build and start the C backend:

```sh
cd /c/Users/onepu/Documents/DSA-Projects/lifeline/backend
make
./friendspace.exe
```

Open <http://localhost:8080> and hard-refresh the page. The app shows sample vertices and friendship edges. To use another port, run `./friendspace.exe 9090`.

## Requirements

- C compiler and `make` (MSYS2 UCRT64 on Windows)
- Node.js and npm only when rebuilding the web interface

The frontend build is required because the backend serves the files in `frontend-react/dist`.

## API

The backend offers endpoints to view the graph, create users and friendships, list direct friends, find users within a BFS hop limit, check reachability, and list DFS connected components. See [docs/api_spec.md](docs/api_spec.md).

User and friendship changes are kept in memory and reset when the server restarts.
