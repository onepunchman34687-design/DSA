// src/api.js — every backend call in one place (docs/api_spec.md is
// the contract). Same-origin in production (the C++ server serves this
// build); the Vite dev server proxies /api to :8080.

async function request(path, options = {}) {
  const ctrl = new AbortController();
  const t = setTimeout(() => ctrl.abort(), 5000);
  try {
    const res = await fetch(path, { ...options, signal: ctrl.signal });
    if (!res.ok) {
      const body = await res.json().catch(() => ({}));
      throw new Error(body.error || `HTTP ${res.status}`);
    }
    return await res.json();
  } finally {
    clearTimeout(t);
  }
}

export const apiGet = (path) => request(path);

export const apiPost = (path, body) =>
  request(path, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body ?? {}),
  });

export const api = {
  health: () => apiGet('/api/health'),
  social: () => apiGet('/api/social'),
  addUser: (name) => apiPost('/api/social/users', { name }),
  addFriendship: (user1, user2) => apiPost('/api/social/friendships', { user1, user2 }),
  friends: (id) => apiGet(`/api/social/users/${id}/friends`),
  within: (id, hops) => apiGet(`/api/social/users/${id}/within/${hops}`),
  connected: (a, b) => apiGet(`/api/social/users/${a}/connected/${b}`),
  groups: () => apiGet('/api/social/groups'),
};
